#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"

/*
 * MokerLink POE-2G040210GSM: 4 x 2.5G RJ45 with PoE, 2 x 10G SFP+.
 * PoE (an RTL8238B on a daughterboard) isn't driven yet: the switch works
 * and PoE stays off. See doc/devices/2M-PCB49-V1.1.md.
 */
__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.mac_flash_offset = 0x1FC000,
	// MAC 3 is the right SFP cage (port 6), MAC 8 the left one (port 5)
	.log_to_phys_port = {NOP, NOP, NOP, 6, 1, 2, 3, 4, 5},
	// Right SFP (port 6). No GPIO followed LOS.
	.sds_settings[0].usage = SDS_SFP,
	.sds_settings[0].sds_settings_t.sfp.pin_detect = GPIO37,
	.sds_settings[0].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.i2c = I2CBUS( GPIO41_I2C_SDA3_MDIO1, GPIO40_I2C_SCL3_MDC1 ),
	// Left SFP (port 5)
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO38,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.i2c = I2CBUS( GPIO39_I2C_SDA4, GPIO40_I2C_SCL3_MDC1 ),
	.reset_pin = GPIO48_I2C_SCL1,
	// LED 28 is the "S" LED; it lights steadily
	.high_leds = { .mux = LED_27 | LED_28_SYS | LED_29, .enable = LED_28_SYS | LED_29 },
	// RJ45 ports use set 0, the SFP ports set 1
	.port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1},
	.led_sets = {
		{   /* RJ45: LED 0 amber (2.5G), LED 1 green (any link, blinks with traffic) */
			LEDS_2G5 | LEDS_LINK,
			LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			0,
			0,
		}, { /* SFP: single green LED */
			LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT | LEDS_10G,
			0,
			0,
			0,
		}},
	// LED pads: 9/10 port 1 amber/green, 12/15 port 2, 18/21 port 3, 24/25 port 4,
	// 26 port 5 (left SFP), 6 port 6 (right SFP)
	.led_mux_custom = 1,
	.led_mux = { 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, // 65e0
		     0x3f, 0x0c, 0x3f, 0x3f, 0x10, // 65e4
		     0x11, 0x3f, 0x14, 0x3f, 0x3f, // 65e8
		     0x15, 0x3f, 0x3f, 0x18, 0x3f, // 65ec
		     0x3f, 0x19, 0x3f, 0x3f, 0x1c, // 65f0
		     0x1d, 0x20, 0x3f },
};

// LED pads 0-7 are off at reset; pad 6 is the right SFP's LED
MACHINE_CUSTOM_INIT(
	reg_bit_set(RTL837X_REG_LED_GLB_IO_EN, 6);
)
