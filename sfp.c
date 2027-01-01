#pragma codeseg BANK3
#pragma constseg BANK3

#include <8051.h>
#include <stdint.h>
#include <stdbool.h>

#include "rtl837x_sfr.h"
#include "rtl837x_regs.h"
#include "rtl837x_common.h"
#include "rtl837x_pins.h"
#include "rtl837x_phy.h"
#include "rtl837x_port.h"
#include "rtl837x_serdes.h"
#include "machine.h"
#include "phy.h"
#include "boot.h"
#include "sfp.h"
#include "timer.h"

extern __code const struct machine machine;
extern __xdata uint8_t sfr_data[4];

// SFP1 b0 = 1 => module missing, b1 = 1 => LOS;
// SFP2 b4 = 1 => module missing, b5 = 1 => LOS;

__xdata uint8_t sfp_pins_last;
__xdata char sfp_module_vendor[2][17];
__xdata char sfp_module_model[2][17];
__xdata char sfp_module_serial[2][17];
__xdata uint8_t sfp_options[2];
__xdata uint8_t sfp_buf[16];	/* scratch for one I2C transaction, the controller reads at most 16 bytes */
__xdata uint8_t sfp_speed[2];
__xdata uint8_t sfp_quirks[2];
__xdata struct timer sfp_wake[2];
__xdata uint8_t sfp_wake_pending[2];

#define SFP_AUTO_MODE_COUNT 3
#define SFP_AUTO_PROBE_TICKS (SYS_TICK_HZ * 5)
#define SFP_AUTO_PROBE_MAX_TICKS (SYS_TICK_HZ * 60)

/*
 * An SFP cage without a module-detect pin is assumed populated. Without an
 * EEPROM there is no rate to read from it, so follow sfp_speed (AUTO probes
 * the SerDes rates in order) until a link comes up. An empty cage is normal,
 * so after a full pass without a link the interval doubles up to a minute;
 * a link or a manual rate change returns it to the fast probe.
 * There is no 5GBASE-R SerDes mode on this MAC: 5GBASE-T modules negotiate
 * 5G inside the module while their host side remains 10GBASE-R.
 */
static __code const enum sds_modes sfp_auto_modes[SFP_AUTO_MODE_COUNT] = {
	SDS_10GBASER, SDS_2500BASEX, SDS_1000BASEX
};
static __xdata uint8_t sfp_auto_mode[2];
static __xdata struct timer sfp_auto_timer[2];
static __xdata uint16_t sfp_auto_delay[2];

static void sfp_probe_auto(uint8_t sds) __banked;


__code enum sfp_quirk {
	SFP_QUIRK_DDM = (1 << 0),
};

struct sfp_quirk_entry {
	__code const char *vendor; // Set vendor or model to 0 to act as wildcard
	__code const char *model;
	uint8_t quirks;
};

static __code const struct sfp_quirk_entry sfp_quirk_table[] = {
	{ "QSFPTEK", "QT-SFP+-T", SFP_QUIRK_DDM },
};




static inline uint8_t sfp_rate_to_sds_config(uint8_t rate)
{
	if (rate == 0x1 || rate == 0x2)
		return SDS_100FX;
	if (rate == 0xc || rate == 0xd)
		return SDS_1000BASEX;
	if (rate >= 0x19 && rate <= 0x20)  // Ethernet 2.5 GBit
		return SDS_2500BASEX;
	if (rate >= 0x62 /* && rate < 0x70 */) // Force higher rates to 10G (e.g., 25G, 50G)
		return SDS_10GBASER;

	return 0xff;
}




bool sfp_print_info(uint8_t sfp) __banked
{
	// This loops over the Vendor-name, Vendor OUI, Vendor PN and Vendor rev ASCII fields
	for (uint8_t i = 16; i < 64; i++) {
		if (!(i & 0xf) && !sfp_read_block(sfp, i, 16))
			return false;
		if (i < 20 || i >= 60 || (i >= 36 && i < 40)) // Skip Non-ASCII codes
			continue;
		uint8_t c = sfp_buf[i & 0xf];
		if (c)
			write_char(c);
	}
	print_string("\n");

	return true;
}


// Normalize strings from EEPROM by removing any trailing spaces; this allows simpler comparisons
bool sfp_read_field(__xdata char *dst, uint8_t sfp, uint8_t start, uint8_t length) __banked __reentrant
{
	if (!sfp_read_block(sfp, start, length))
		return false;

	dst[length] = NUL;
	for (uint8_t i = 0; i < length; i++) {
		uint8_t c = sfp_buf[i];
		if (c && (c < 0x20 || c > 0x7e || c == '"' || c == '\\'))
			c = '.';
		dst[i] = c;
	}

	while (length-- > 0 && (dst[length] == ' ' || dst[length] == NUL))
		dst[length] = NUL;

	return true;
}



bool sfp_get_info(uint8_t sfp) __banked
{
	if (!sfp_read_field(sfp_module_vendor[sfp], sfp, 20, 16))
		return false;
	if (!sfp_read_field(sfp_module_model[sfp], sfp, 40, 16))
		return false;

	return sfp_read_field(sfp_module_serial[sfp], sfp, 68, 16);
}



void sfp_apply_quirks(uint8_t sfp) __banked __reentrant
{
	sfp_quirks[sfp] = 0;

	for (uint8_t i = 0; i < sizeof(sfp_quirk_table) / sizeof(*sfp_quirk_table); i++) {
		if (!sfp_quirk_table[i].vendor || !strcmp(sfp_module_vendor[sfp], sfp_quirk_table[i].vendor)) {
			if (!sfp_quirk_table[i].model || !strcmp(sfp_module_model[sfp], sfp_quirk_table[i].model)) {
				sfp_quirks[sfp] |= sfp_quirk_table[i].quirks;
			}
		}
	}

	if (sfp_quirks[sfp] & SFP_QUIRK_DDM) {
		if (!(sfp_options[sfp] & 0x40)) {
			// The module reports that DDM is not implemented, but try a dummy read to confirm
			// 0xff would mean a failed I2C read or an impossible (per spec) voltage greater than 6.5V
			if (sfp_read_block(sfp, 226, 1) && sfp_buf[0] != 0xff) {
				sfp_options[sfp] |= 0x40;
			}
		}
	}
}


/* Initialize SFP GPIOs and start auto-rate ports that have no detect pin. */
void setup_sfp_gpio(void) __banked
{
	for (uint8_t sfp = 0; sfp < 2; sfp++) {
		if (machine.sds_settings[sfp].usage != SDS_SFP)
			continue;
		gpio_input_setup(machine.sds_settings[sfp].sds_settings_t.sfp.pin_detect);
		gpio_input_setup(machine.sds_settings[sfp].sds_settings_t.sfp.pin_los);
		gpio_output_setup(machine.sds_settings[sfp].sds_settings_t.sfp.pin_tx_disable, 0);
		if (machine.sds_settings[sfp].sds_settings_t.sfp.pin_detect == GPIO_NA) {
			sfp_auto_mode[sfp] = SDS_10GBASER;
			sfp_auto_delay[sfp] = SFP_AUTO_PROBE_TICKS;
			/* No detect pin: assume a module is present. */
			sfp_pins_last &= ~(0x1 << (sfp << 2));
			/* No LOS pin: treat the receiver as OK. */
			if (machine.sds_settings[sfp].sds_settings_t.sfp.pin_los == GPIO_NA)
				sfp_pins_last &= ~(0x2 << (sfp << 2));
			sds_pcs_config(sfp, sfp_auto_mode[sfp], true);
			timer_set(&sfp_auto_timer[sfp], sfp_auto_delay[sfp]);
		}
	}
}



static bool sfp_module_read(uint8_t sfp)
{
	uint8_t rate;

	// Read Reg 11: Encoding, see SFF-8472 and SFF-8024
	// Read Reg 12: Signalling rate (including overhead) in 100Mbit: 0xd: 1Gbit, 0x67:10Gbit
	if (!sfp_read_block(sfp, 11, 2))
		return false;

	rate = sfp_buf[1];
	if (sfp_speed[sfp] == SFP_SPEED_100M)
		rate = 0x1;
	else if (sfp_speed[sfp] == SFP_SPEED_1G)
		rate = 0xc;
	else if (sfp_speed[sfp] == SFP_SPEED_2G5)
		rate = 0x19;
	else if (sfp_speed[sfp] == SFP_SPEED_10G)
		rate = 0x69;
	print_string("  Rate: "); print_byte(rate);  // Normally 1, but 0 for DAC, can be ignored?
	print_string("  Encoding: "); print_byte(sfp_buf[0]);
	print_string("  Module: ");
	if (!sfp_print_info(sfp))
		return false;
	print_string("\n");

	if (!sfp_read_block(sfp, 92, 1))
		return false;
	sfp_options[sfp] = sfp_buf[0];
	if (!sfp_get_info(sfp))
		return false;

	sfp_apply_quirks(sfp);
	sds_pcs_config(sfp, sfp_rate_to_sds_config(rate), true);

	return true;
}


void handle_sfp(void) __banked
{
	for (__xdata uint8_t sds = 0; sds < 2; sds++) {
		if (machine.sds_settings[sds].usage != SDS_SFP)
			continue;

		__xdata uint8_t port = sds == 1 ? MAC_SDS1 : MAC_SDS0;

		if (machine.sds_settings[sds].sds_settings_t.sfp.pin_detect == GPIO_NA) {
			sfp_probe_auto(sds);
		} else if (!gpio_pin_test(machine.sds_settings[sds].sds_settings_t.sfp.pin_detect)) {
			if (sfp_pins_last & (0x1 << (sds << 2))) {
				sfp_pins_last &= ~(0x01 << (sds << 2));
				print_string("\n<MODULE INSERTED>  port: "); print_phys_port(port); write_char('\n');
				timer_set(&sfp_wake[sds], SFP_WAKE_TICKS);
				sfp_wake_pending[sds] = 1;
			} else if (sfp_wake_pending[sds] && timer_expired(&sfp_wake[sds])) {
				sfp_wake_pending[sds] = 0;
				if (!sfp_module_read(sds)) {
					print_string("SFP: an I2C read failed, retrying on the next poll\n");
					sfp_pins_last |= 0x01 << (sds << 2);
				}
			}
		} else {
			if (!(sfp_pins_last & (0x1 << (sds << 2)))) {
				sfp_pins_last |= 0x01 << (sds << 2);
				sfp_wake_pending[sds] = 0;
				print_string("\n<MODULE REMOVED>  port: "); print_phys_port(port); write_char('\n');
				sds_pcs_config(sds, SDS_OFF, false);
			}
		}

		if (machine.sds_settings[sds].sds_settings_t.sfp.pin_los == GPIO_NA)
			continue;
		if (!gpio_pin_test(machine.sds_settings[sds].sds_settings_t.sfp.pin_los)) {
			if (sfp_pins_last & (0x2 << (sds << 2))) { // 0x2 0x08
				sfp_pins_last &= ~(0x02 << (sds << 2));
				print_string("\n<SFP-RX OK>  port: "); print_phys_port(port); write_char('\n');
			}
		} else {
			if (!(sfp_pins_last & 0x2 << (sds << 2))) {
				sfp_pins_last |= 0x02 << (sds << 2);
				print_string("\n<SFP-RX LOS>  port: "); print_phys_port(port); write_char('\n');
			}
		}
	}
}

static uint8_t sfp_speed_to_mode(uint8_t speed)
{
	switch (speed) {
		case SFP_SPEED_100M:
			return SDS_100FX;
		case SFP_SPEED_1G:
			return SDS_1000BASEX;
		case SFP_SPEED_2G5:
			return SDS_2500BASEX;
		case SFP_SPEED_10G:
			return SDS_10GBASER;
		default:
			return 0xff;
	}
}

static bool sfp_mac_link_up(uint8_t sds) __banked
{
	uint8_t port = sds ? MAC_SDS1 : MAC_SDS0;

	/*
	 * These are SDS_SFP ports, so init_smi() sets their MAC type to non-PHY.
	 * The MAC link bit is therefore the link state seen by the rest of the
	 * firmware, for every SerDes mode.
	 */
	reg_read_m(RTL837X_REG_LINKS_STS);
	return (sfr_data[1 + (port >> 3)] & (1 << (port & 7))) != 0;
}

static uint8_t sfp_auto_next_mode(uint8_t mode)
{
	for (uint8_t i = 0; i < SFP_AUTO_MODE_COUNT; i++)
		if (sfp_auto_modes[i] == mode)
			return sfp_auto_modes[(i + 1) % SFP_AUTO_MODE_COUNT];
	return sfp_auto_modes[0];
}

static void sfp_probe_auto(uint8_t sds) __banked
{
	if (sfp_speed[sds] != SFP_SPEED_AUTO) {
		uint8_t mode = sfp_speed_to_mode(sfp_speed[sds]);
		if (mode != 0xff && mode != sfp_auto_mode[sds]) {
			sfp_auto_mode[sds] = mode;
			sfp_auto_delay[sds] = SFP_AUTO_PROBE_TICKS;
			sds_pcs_config(sds, mode, true);
			timer_set(&sfp_auto_timer[sds], SFP_AUTO_PROBE_TICKS);
		}
		return;
	}

	if (sfp_mac_link_up(sds)) {
		if (sfp_auto_delay[sds] != SFP_AUTO_PROBE_TICKS) {
			sfp_auto_delay[sds] = SFP_AUTO_PROBE_TICKS;
			timer_set(&sfp_auto_timer[sds], SFP_AUTO_PROBE_TICKS);
		} else {
			timer_restart(&sfp_auto_timer[sds]);
		}
		return;
	}
	if (!timer_expired(&sfp_auto_timer[sds]))
		return;

	sfp_auto_mode[sds] = sfp_auto_next_mode(sfp_auto_mode[sds]);
	if (sfp_auto_mode[sds] == sfp_auto_modes[0]) {
		uint16_t delay = sfp_auto_delay[sds] << 1;
		if (delay > SFP_AUTO_PROBE_MAX_TICKS)
			delay = SFP_AUTO_PROBE_MAX_TICKS;
		sfp_auto_delay[sds] = delay;
	}
	sds_pcs_config(sds, sfp_auto_mode[sds], true);
	timer_set(&sfp_auto_timer[sds], sfp_auto_delay[sds]);
}

/* Restart the AUTO probe at the top of the rate list. */
void sfp_auto_restart(uint8_t sds) __banked
{
	sfp_auto_delay[sds] = SFP_AUTO_PROBE_TICKS;
	sfp_auto_mode[sds] = SDS_10GBASER;
	sds_pcs_config(sds, sfp_auto_mode[sds], true);
	timer_set(&sfp_auto_timer[sds], SFP_AUTO_PROBE_TICKS);
}
