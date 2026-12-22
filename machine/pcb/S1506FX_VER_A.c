#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"

extern __xdata uint8_t sfr_data[4];

/*
 * H3C S1506FX (PCB "S1506FX VER.A"), RTL8372N, 4x 2.5GBASE-T + 2x SFP+.
 *
 * The stock firmware writes CFG_PHY_TX_POLARITY_SWAP (0x0A94) = 0x596A
 * unconditionally.  rtl837x_init() only does that when the chip is detected
 * as an N version; repeat the stock write here on both variants.
 *
 * Both SFP+ cages are SDS_SFP with no module-detect, LOS, TX-disable or
 * EEPROM wiring.  With pin_detect = GPIO_NA and i2c = GPIO_NA, sfp.c assumes
 * a module is fitted and, in AUTO mode, probes 10GBASE-R, 2500BASE-X and
 * 1000BASE-X until the Serdes links.
 *
 * The Reset button is hard-wired to the SoC reset; reset_pin is GPIO_NA.
 *
 * Copper LEDs are active low: green = 1G/100M/10M, blue = 2.5G.
 * SFP+ cages each have one green LED.  Pin map:
 *   copper 1: blue GPIO1, green GPIO5     copper 2: blue GPIO4, green GPIO8
 *   copper 3: blue GPIO6, green GPIO10    copper 4: blue GPIO9, green GPIO24
 *   SFP 5: green GPIO2                    SFP 6: green GPIO25
 * LED set 0 is used by logical ports 4..7, set 1 by logical ports 3 and 8.
 */
__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.log_to_phys_port = {NOP, NOP, NOP, 6, 1, 2, 3, 4, 5},
	.sds_settings[0].usage = SDS_SFP,
	.sds_settings[0].sds_settings_t.sfp.pin_detect = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.i2c = GPIO_NA,
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.i2c = GPIO_NA,
	.reset_pin = GPIO_NA,
	.high_leds = { .mux = LED_28_SYS | LED_29,
		       .enable = LED_27 | LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1 },
	.led_sets = {
		{
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			LEDS_2G5 | LEDS_LINK | LEDS_ACT,
			0,
			0
		},
		{
			LEDS_10G | LEDS_2G5 | LEDS_1G | LEDS_100M |
				LEDS_LINK | LEDS_ACT,
			0,
			0,
			0
		},
		{ 0, 0, 0, 0 },
		{ 0, 0, 0, 0 },
	},
	.led_mux_custom = 1,
	.led_mux = {
		0x3f, 0x11, 0x20, 0x3f, 0x15, 0x10, 0x19, 0x3f,
		0x14, 0x1d, 0x18, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f,
		0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f,
		0x1c, 0x0c, 0x3f, 0x3f,
	},
	.mac_flash_offset = 0x1FC000,
	.flash_sio = 0,
	/* 0x0A90[3:0] = 0x0C: ports 1/2 straight, 3/4 swapped. */
	.mdi_cfg = MDI_CFG(MDI_STRAIGHT, MDI_STRAIGHT, MDI_SWAPPED, MDI_SWAPPED),
};

MACHINE_CUSTOM_INIT(
	/* Enable all LED outputs and the solid-LINK mode. */
	REG_SET(RTL837X_REG_LED_GLB_ACTIVE, 0x3fffffffUL);
	REG_SET(RTL837X_REG_LED_GLB_IO_EN, 0xffffffffUL);
	/* Keep the unused pads 7/11/13/14/16/17/19/20/22/23 as GPIO. */
	REG_SET(RTL837X_PIN_MUX_0, 0x30db6880UL);

	/* Stock writes 0x0A94=0x596A regardless of the detected chip variant. */
	reg_read_m(RTL837X_CFG_PHY_TX_POLARITY_SWAP);
	sfr_data[2] = 0x59;
	sfr_data[3] = 0x6a;
	reg_write_m(RTL837X_CFG_PHY_TX_POLARITY_SWAP);
)
