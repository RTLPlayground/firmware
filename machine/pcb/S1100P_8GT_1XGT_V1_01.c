#define MACHINE_CHIPSET RTL8373
#include "machine_defs.h"
#include "rtl837x_phy.h"

__code const struct phy_settings_rtl8261be rtl8261be_settings = {
	.serdes_hso_inv = true,
	.serdes_hsi_inv = false,
};

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.mac_flash_offset = 0x1FC000,
	.log_to_phys_port = {1, 2, 3, 4, 5, 6, 7, 8, 9},
	.sds_settings[0] = EPHY_RTL8224(GPIO_NA),
	// 10GBASE-T port. The stock firmware also uses PHY address 16.
	.sds_settings[1] = EPHY_RTL8261BE(PHY_ADDR_RTL8261BE_MAC8_DEFAULT, GPIO_NA, rtl8261be_settings),
	.reset_pin = GPIO54_ACL_BIT2_EN,
	.high_leds = { .mux = LED_27 | LED_29, .enable = LED_28_SYS | LED_29 },
	.port_led_set = { 0, 0, 0, 0, 0, 0, 0, 0, 1 },
	/* Conditions as set by the stock firmware. The left LED is a yellow/green
	 * pair between functions 1 and 2. The default LED mux fits. */
	.led_sets = {
		{ /* RJ45 2.5G: Right, green */
			LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			/* Left, yellow */
			LEDS_2G5 | LEDS_LINK,
			/* Left, green */
			LEDS_1G | LEDS_LINK,
			0,
		}, { /* RJ45 10G: Right, green */
			LEDS_10G | LEDS_5G | LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT,
			/* Left, yellow */
			LEDS_10G | LEDS_LINK,
			/* Left, green */
			LEDS_5G | LEDS_2G5 | LEDS_LINK,
			0,
		},
	},
};
