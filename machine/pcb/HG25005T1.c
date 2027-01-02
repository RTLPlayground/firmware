#define MACHINE_CHIPSET RTL8372
#include "machine_defs.h"

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.log_to_phys_port = { NOP, NOP, NOP, 5, 1, 2, 3, 4, 6 },

	// Port 5, the single RJ45 jack next to the SFP+ cage
	.sds_settings[0] = EPHY_RTL8221B(PHY_ADDR_RTL8221B_DEFAULT, GPIO_NA),
	// Port 6, SFP+ (J2)
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO38,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.i2c = I2CBUS( GPIO39_I2C_SDA4, GPIO40_I2C_SCL3_MDC1 ),
	.reset_pin = GPIO_NA,
	.mdi_cfg = MDI_CFG(MDI_SWAPPED, MDI_SWAPPED, MDI_SWAPPED, MDI_SWAPPED),

	.high_leds = { .mux = LED_27 | LED_28_SYS | LED_29, .enable = LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 0, 0, 0, 0, 0, 1 },
	.led_sets = {
		{ /* RJ45 ports 1-5 */
			/* Green */
			LEDS_2G5 | LEDS_LINK | LEDS_ACT,
			/* Amber */
			LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
		}, { /* SFP+ port 6 */
			/* Green */
			LEDS_10G | LEDS_LINK | LEDS_ACT,
			/* Yellow */
			LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
		},
	},
	.led_mux_custom = 1,
	.led_mux = {
		0x0c, 0x0d, 0x00, 0x10, 0x11,
		0x00, 0x14, 0x00, 0x15, 0x00,
		0x18, 0x00, 0x19, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x1c, 0x00,
		0x00, 0x1d, 0x00, 0x00, 0x00,
		0x20, 0x21, 0x00,
	},
};

MACHINE_CUSTOM_INIT(
	// Stock LED output pairs in logical port order (3-8)
	// 0/1, 3/4, 6/8, 10/12, 18/21 and 25/26.
	// Only change bits 0-26. leds_setup() handles LEDs 27-29.
	reg_read_m(RTL837X_REG_LED_GLB_IO_EN);
	sfr_mask_data(3, 0x07, 0x06);
	sfr_mask_data(2, 0xff, 0x24);
	sfr_mask_data(1, 0xff, 0x15);
	sfr_mask_data(0, 0xff, 0x5b);
	reg_write_m(RTL837X_REG_LED_GLB_IO_EN);

	reg_read_m(RTL837X_PIN_MUX_0);
	sfr_mask_data(3, 0x07, 0x01);
	sfr_mask_data(2, 0xff, 0xdb);
	sfr_mask_data(1, 0xff, 0xea);
	sfr_mask_data(0, 0xff, 0xa4);
	reg_write_m(RTL837X_PIN_MUX_0);

	// Stock LED_MODE fields [12:9], [8:5] and [4:3] are 3, 3 and 1.
	reg_read_m(RTL837X_REG_LED_MODE);
	sfr_mask_data(1, 0x1f, 0x06);
	sfr_mask_data(0, 0xf8, 0x68);
	reg_write_m(RTL837X_REG_LED_MODE);
)
