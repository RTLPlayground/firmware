/*
 * PCB S1100W-8GT-1SX_73N V1.03, RTL8373N.
 *
 * LED wiring, power LED polarity, SFP pins and reset button are the same as on
 * V1.04. The LED conditions differ: here they follow the front panel labels of
 * the Hasivo S1100WP-8GT-1SX-SE.
 */
#define MACHINE_CHIPSET RTL8373
#include "machine_defs.h"

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.mac_flash_offset = 0x1FC000,
	.log_to_phys_port = {1, 2, 3, 4, 5, 6, 7, 8, 9},
	.sds_settings[0] = EPHY_RTL8224(GPIO_NA),
	// SFP-PORT
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO38,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO37,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.i2c = I2CBUS( GPIO39_I2C_SDA4, GPIO40_I2C_SCL3_MDC1 ),
	.reset_pin = GPIO48_I2C_SCL1,
	.high_leds = { .mux = LED_27 | LED_28_SYS | LED_29, .enable = LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 0, 0, 0, 0, 0, 1 },
	.led_sets = {
		{ /* RJ45, as labelled on the front panel. Left, amber: 2.5G/1G */
			LEDS_2G5 | LEDS_1G | LEDS_LINK | LEDS_ACT,
			/* Right, green: 100M/10M */
			LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			0,
			0
		}, { /* SFP PORT: SINGLE GREEN LED */
			LEDS_10G | LEDS_5G | LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_LINK | LEDS_ACT,
			0,
			0,
			0
		},
	},
	.led_mux_custom = 1,
	.led_mux = {
		0x00, 0x01,             /* Pad 0-1:    Port 1 (left, right) */
		0x04, 0x05,             /* Pad 2-3:    Port 2 */
		0x08, 0x09,             /* Pad 4-5:    Port 3 */
		0x0c, 0x3f, 0x0d,       /* Pad 6, 8:   Port 4 (7 unused) */
		0x10, 0x11, 0x3f,       /* Pad 9-10:   Port 5 (11 unused) */
		0x14, 0x3f, 0x3f, 0x15, /* Pad 12, 15: Port 6 (13-14 unused) */
		0x3f, 0x3f,             /* Pad 16-17:  unused */
		0x18, 0x3f, 0x3f, 0x19, /* Pad 18, 21: Port 7 (19-20 unused) */
		0x3f, 0x3f,             /* Pad 22-23:  unused */
		0x1c, 0x1d,             /* Pad 24-25:  Port 8 */
		0x20, 0x3f              /* Pad 26:     Port 9 SFP (27 unused) */
	},
};

MACHINE_CUSTOM_INIT(
	/* PWR LED (pad 28) is active-high, otherwise it is dark once booted */
	reg_read_m(RTL837X_REG_LED_GLB_ACTIVE);
	sfr_mask_data(3, 0x10, 0);
	reg_write_m(RTL837X_REG_LED_GLB_ACTIVE);
)
