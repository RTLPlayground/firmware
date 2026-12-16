#define MACHINE_CHIPSET RTL8367
#include "machine_defs.h"

__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.mac_flash_offset = 0x1FC000,
	.flash_sio = 1,
	.log_to_phys_port = {1, 2, 3, 4, 5, NOP, NOP, NOP, NOP},
	.sds_settings[0].usage = SDS_UNUSED,
	.sds_settings[1].usage = SDS_UNUSED,
	.reset_pin = GPIO_NA,
	.high_leds = { .mux = 0, .enable = 0 },
	.port_led_set = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	.led_sets = {
		{ 0, 0, 0, 0 },
	},
};
