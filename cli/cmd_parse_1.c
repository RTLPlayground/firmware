#include "cmd_parse_1.h"
#include "cmd_parse_util.h"
#include "cmd_parse_2_debug.h"
#include "cmd_parse_2_feature.h"
#include "cmd_parse_2_system.h"
#include "cmd_parse_2_lag.h"
#include "cmd_parse_2_port.h"
#include "cmd_parse_2_stp.h"
#include "cmd_parse_2_vlan.h"
#include "cmd_parse_stp.h"

#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata struct dhcp_state dhcp_state;
extern __code const struct machine machine;
extern __xdata struct flash_region_t flash_region;
extern __xdata bool lldp_enabled;
extern __xdata uint16_t management_vlan;
extern __xdata char passwd[21];
extern __xdata uint8_t sfr_data[4];
extern __xdata uint16_t session_timeout;
extern __code const uint8_t * __code const hex;

__xdata uint8_t vlan_names[VLAN_NAMES_SIZE];
__xdata char port_names[9][PORT_NAME_SIZE];
__xdata uint16_t vlan_ptr;
__xdata uint8_t gpio_last_value[8] = { 0 };
__xdata uint8_t cmd_history[CMD_HISTORY_SIZE];
__xdata uint16_t cmd_history_ptr;

void cmd_parse_history(void) {
	cmd_expect_words(1);
	__xdata uint16_t p = (cmd_history_ptr + 1) & CMD_HISTORY_MASK;
	__xdata uint8_t found_begin = 0;

	while (p != cmd_history_ptr) {
		if (!cmd_history[p] || cmd_history[p] == '\n')
			found_begin = 1;
		if (found_begin && cmd_history[p])
			write_char(cmd_history[p]);
		p = (p + 1) & CMD_HISTORY_MASK;
	}
	cmd_status = CMD_OK;
}

void clear_command_history(void) __banked {
	for (cmd_history_ptr = 0; cmd_history_ptr < CMD_HISTORY_SIZE; cmd_history_ptr++)
		cmd_history[cmd_history_ptr] = 0;
	cmd_history_ptr = 0;
	return;
}

/* Append the command line just executed to the history. The caller checks save_cmd and cmd_status. */
void cmd_history_save(void) {
	// Find end of the cmd-buffer, looking for the NUL-byte.
	uint8_t i = cmd_words_b[cmd_words_len - 1];
	do {
		i++;
	} while(cmd_buffer[i] != NUL);

	// Copy last cmd-buffer to history.
	cmd_history_ptr = (cmd_history_ptr + i) & CMD_HISTORY_MASK;
	__xdata uint16_t p = cmd_history_ptr;
	cmd_history[cmd_history_ptr] = '\n';
	cmd_history_ptr = (cmd_history_ptr + 1) & CMD_HISTORY_MASK;
	do {
		i--;
		cmd_history[--p & CMD_HISTORY_MASK] = cmd_buffer[i];
	} while (i);
}

bool sfp_print_measurements(uint8_t sfp)
{
	if (!sfp_read_block(sfp, 92, 1))
		return false;

	print_string("Options: "); print_byte(sfp_buf[0]); write_char('\n');
	if (!(sfp_options[sfp] & 0x40))
		return true;
	if (!sfp_read_block(sfp, 224, 16))
		return false;
	print_string("Temp: "); print_byte(sfp_buf[0]); print_byte(sfp_buf[1]); write_char('\n');
	print_string("Vcc: "); print_byte(sfp_buf[2]); print_byte(sfp_buf[3]); write_char('\n');
	print_string("TX Bias: "); print_byte(sfp_buf[4]); print_byte(sfp_buf[5]); write_char('\n');
	print_string("TX Power: "); print_byte(sfp_buf[6]); print_byte(sfp_buf[7]); write_char('\n');
	print_string("RX Power: "); print_byte(sfp_buf[8]); print_byte(sfp_buf[9]); write_char('\n');
	print_string("Laser: "); print_byte(sfp_buf[10]); print_byte(sfp_buf[11]); write_char('\n');
	print_string("State: "); print_byte(sfp_buf[14]); write_char('\n');

	return true;
}

static void print_temperature(uint16_t reg)
{
	int16_t v;

	reg_read(reg);
	v = SFR_DATA_U16;
	if (v < 0) {
		write_char('-');
		v = -v;
	}
	itoa(v >> 7);
	write_char('.');
	itoa(((v & 0x7f) * 10) >> 7);
	print_string(" C\n");
}

void print_temps(void) {
	print_string("\nChip temperature: ");
	print_temperature(RTL837X_TM_RESULT);
	print_string("At power-on:      ");
	print_temperature(RTL837X_TM_RESULT_POWERON);
}

void print_sw_version(void) __banked {
	print_string("Software version: " VERSION_SW);
	print_string("\nBuild date: " BUILD_DATE);
	print_string("\nCompiler: SDCC " STR(__SDCC_VERSION_MAJOR) "." STR(__SDCC_VERSION_MINOR) "." STR(__SDCC_VERSION_PATCH) " #" STR(__SDCC_REVISION));
	print_string("\nToolchain: " SDCC_TOOLCHAIN);
	print_string("\nHardware: ");
	print_string(machine.machine_name);
	write_char('\n');
	cmd_status = CMD_OK;
}

void cmd_parse_debug(void) {
	if (cmd_words_len < 2)
		return;

	if (cmd_compare(1, "dns")) {
		cmd_parse_debug_dns();
	} else if (cmd_compare(1, "leds")) {
		cmd_parse_debug_leds();
	} else if (cmd_compare(1, "flash")) {
		cmd_parse_debug_flash();
	} else if (cmd_compare(1, "gpio")) {
		cmd_parse_debug_gpio();
	} else if (cmd_compare(1, "phyget")) {
		cmd_parse_debug_phyget();
	} else if (cmd_compare(1, "physet")) {
		cmd_parse_debug_physet();
	} else if (cmd_compare(1, "regget")) {
		cmd_parse_debug_regget();
	} else if (cmd_compare(1, "regset")) {
		cmd_parse_debug_regset();
	} else if (cmd_compare(1, "rnd")) {
		cmd_parse_debug_rnd();
	} else if (cmd_compare(1, "sds")) {
		cmd_parse_debug_sds();
	} else if (cmd_compare(1, "sdsget")) {
		cmd_parse_debug_sdsget();
	} else if (cmd_compare(1, "sdsset")) {
		cmd_parse_debug_sdsset();
	}
}

void cmd_parse_feature(void) {
	if (cmd_words_len < 2)
		return;
	if (cmd_compare(1, "igmp")) {
		cmd_parse_feature_igmp();
	} else if (cmd_compare(1, "lldp")) {
		cmd_parse_feature_lldp();
	} else if (cmd_compare(1, "stp")) {
		cmd_parse_feature_stp();
	}
}

void cmd_parse_lag(void) {
	if (cmd_words_len < 3)
		return;

	if (atoi_byte_word(cmd_words_b[1]) != 1 || atoi_results_u8 > 4 || atoi_results_u8 < 1)
		return;

	cmd_parse_lag_NUMBER();
}

void cmd_parse_help(void) {
	print_string("Sorry, there is no help at the moment.\n");
	cmd_status = CMD_OK;
}

void cmd_parse_status(void) {
	cmd_expect_words(1);
	port_stats_print();
	print_temps();
	cmd_status = CMD_OK;
}

void cmd_parse_port(void) {
	if (cmd_words_len < 2)
		return;

	if (cmd_arg_port_separator(cmd_words_b[1]) == 0)
		return;

	//ROB TODO : port validation here, within the valid range of ports etc
	cmd_parse_port_NUMBER();
}

void cmd_parse_stp(void) {
	cmd_parse_stp__();
}

void cmd_parse_system(void) {
	cmd_at_least_words(2);

	if (cmd_compare(1, "dns")) {
		cmd_parse_system_dns();
	} else if (cmd_compare(1, "dst")) {
		cmd_parse_system_dst();
	} else if (cmd_compare(1, "factory-reset")) {
		cmd_parse_system_factory_reset();
	} else if (cmd_compare(1, "hostname")) {
		cmd_parse_system_hostname();
	} else if (cmd_compare(1, "ip")) {
		cmd_parse_system_ip();
	} else if (cmd_compare(1, "mac")) {
		cmd_parse_system_mac();
	} else if (cmd_compare(1, "mac-table")) {
		cmd_parse_system_mac_table();
	} else if (cmd_compare(1, "mgmt-vlan")) {
		cmd_parse_system_mgmt_vlan();
	} else if (cmd_compare(1, "ntp")) {
		cmd_parse_system_ntp();
	} else if (cmd_compare(1, "password")) {
		cmd_parse_system_password();
	} else if (cmd_compare(1, "reboot")) {
		cmd_parse_system_reboot();
	} else if (cmd_compare(1, "session-timeout")) {
		cmd_parse_system_session_timeout();
	} else if (cmd_compare(1, "syslog")) {
		cmd_parse_system_syslog();
	} else if (cmd_compare(1, "version")) {
		cmd_expect_words(2);
		print_sw_version();
	}
}

// vlan 1 <xxxx>
void cmd_parse_vlan(void) {
	cmd_at_least_words(2);

	vlan_settings.vlan = 0;
	vlan_settings.members = 0;
	vlan_settings.tagged = 0;

	if (atoi_short_word(cmd_words_b[1]) == 0)
		return;

	if (atoi_results_short > 4094 || atoi_results_short == 0)
		return;

	vlan_settings.vlan = atoi_results_short;

	cmd_parse_vlan_NUMBER();
}
