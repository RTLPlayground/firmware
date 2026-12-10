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
	cmd_at_least_words(2);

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
	cmd_at_least_words(2);

	if (cmd_compare(1, "igmp")) {
		cmd_parse_feature_igmp();
	} else if (cmd_compare(1, "lldp")) {
		cmd_parse_feature_lldp();
	} else if (cmd_compare(1, "stp")) {
		cmd_parse_feature_stp();
	}
}

void cmd_parse_lag(void) {
	cmd_at_least_words(3);

	if (atoi_byte_word(cmd_words_b[1]) != 1 || atoi_results_u8 > 4 || atoi_results_u8 < 1)
		return;

	cmd_parse_lag_NUMBER();
}

void cmd_parse_help(void) {
	if (cmd_words_len < 2) {
		print_string("Usage:\nhelp [debug|feature|lag|system|port|stp|vlan]");
		return;
	}
	print_string("Usage: \n");
	if (cmd_compare(1, "debug")) {
		print_string(
			"debug dns lookup <hostname>\n"
			"debug leds\n"
			"debug flash [s|u|j]\n"
			"debug gpio\n"
			"debug phyget <phy-id> <dev-id> <reg>\n"
			"debug physet <phy-id> <dev-id> <reg> <value>\n"
			"debug regget <reg>\n"
			"debug regset <reg> <value>\n"
			"debug rnd\n"
			"debug sds\n"
			"debug sdsget <sds-id> <page> <reg>\n"
			"debug sdsset <sds-id> <page> <reg> <value>\n"
		);
	}
	else if (cmd_compare(1, "feature")) {
		print_string(
			"feature igmp [on|off|show]\n"
			"feature lldp [on|off|show]\n"
			"feature stp [on|off|show]\n"
		);
	}
	else if (cmd_compare(1, "lag")) {
		print_string(
				"lag <1-4> show\n"
				"lag <1-4> static <port> [<port>...]\n"
				"lag <1-4> lacp <port> [<port>...]\n"
				"lag <1-4> hash [spa|smac|dmac|sip|dip|sport|dport] [...]\n"
				"lag <1-4> stp [on|off|mcheck]\n"
				"lag <1-4> stp-cost [auto|<1-200000000>]\n"
				"lag <1-4> stp-edge [on|auto|off]\n"
				"lag <1-4> stp-p2p [on|auto|off]\n"
				"lag <1-4> stp-priority <0-240, multiple of 16>\n"
				"lag <1-4> stp-guard [none|bpdu|root]\n"
				"lag <1-4> stp-filter [on|off]\n"
				"lag <1-4> remove\n"
			);
	}
	else if (cmd_compare(1, "system")) {
		print_string(
			"system dns server <ip> [<ip>]\n"
			"system dst [off|eu|us]\n"
			"system factory-reset\n"
			"system hostname show\n"
			"system hostname set <name, max 23 chars>\n"
			"system ip dhcp\n"
			"system ip static <a.b.c.d/0-32>\n"
			"system ip show\n"
			"system mac show\n"
			"system mac set <aa:bb:cc:dd:ee:ff>\n"
			"system mac-table [show|clear]\n"
			"system mgmt-vlan show\n"
			"system mgmt-vlan set <1-4094>\n"
			"system ntp server <hostname, max 47 chars>\n"
			"system ntp interval <1-1440>\n"
			"system ntp timezone <[+|-]hh[:mm]>\n"
			"system ntp show\n"
			"system ntp [on|off]\n"
			"system password <password, max 20 chars>\n"
			"system reboot\n"
			"system session-timeout <1-65535>\n"
			"system syslog server <ip>\n"
			"system syslog port <1-65535>\n"
			"system syslog [on|off|show]\n"
			"system version\n"
		);
	}
	else if (cmd_compare(1, "port")) {
		print_string(
			"port <port> show\n"
			"port <port> name [<name, max 31 chars>]\n"
			"port <port> cabletest [run|show]\n"
			"port <port> speed [10g|5g|2g5|1g|auto]\n"
			"port <port> speed [10m|100m] [full|half]\n"
			"port <port> speed [10g|2g5|1g|100m|auto]\n"
			"port <port> down\n"
			"port <port> up\n"
			"port <port> mtu <64-16383>\n"
			"port <port> lldp [permit|block]\n"
			"port <port> stp [on|off|mcheck]\n"
			"port <port> stp-cost [auto|<1-200000000>]\n"
			"port <port> stp-edge [on|auto|off]\n"
			"port <port> stp-p2p [on|auto|off]\n"
			"port <port> stp-priority <0-240, multiple of 16>\n"
			"port <port> stp-guard [none|bpdu|root]\n"
			"port <port> stp-filter [on|off]\n"
			"port <port> pvid <0-4094>\n"
			"port <port> untagged <1-4094>\n"
			"port <port> tagged <1-4094>\n"
			"port <port> remove-untagged <1-4094>\n"
			"port <port> remove-tagged <1-4094>\n"
			"port <port> isolation show\n"
			"port <port> isolation off\n"
			"port <port> isolation limit-to <port> [<port>...]\n"
			"port <port> mirror-from show\n"
			"port <port> mirror-from none\n"
			"port <port> mirror-from ports <port>[r|t] [<port>[r|t]...]\n"
			"port <port> eee show\n"
			"port <port> eee disable\n"
			"port <port> eee speed [100m|1g|2g5]\n"
			"port <port> bw in off\n"
			"port <port> bw in fc <rate hex 1-8, min 10>\n"
			"port <port> bw in drop <rate hex 1-8, min 10>\n"
			"port <port> bw out off\n"
			"port <port> bw out limit <rate hex 1-8, min 10>\n"
			"port <port> storm [bcast|mcast|ucast|umcast] <1-limit> [kbps|pps]\n"
			"port <port> ingress-filter [untagged|tagged|none]\n"
		);
	}
	else if (cmd_compare(1, "stp")) {
		print_string(
			"stp [on|off|status|clear]\n"
			"stp prio <0-15>\n"
			"stp hello <1-10>\n"
			"stp maxage <6-40>\n"
			"stp fwd <4-30>\n"
			"stp txhold <1-10>\n"
			"stp version [rstp|stp]\n"
			"stp pathcost [long|short]\n"
			"stp bpdu [filter|flood]\n"
		);
	}
	else if (cmd_compare(1, "vlan")) {
		print_string(
			"vlan <1-4094> show\n"
			"vlan <1-4094> create\n"
			"vlan <1-4094> name [<name>]\n"
			"vlan <1-4094> remove\n"
		);
	}
	cmd_status = CMD_OK;
}

void cmd_parse_status(void) {
	cmd_expect_words(1);

	port_stats_print();
	print_temps();
	cmd_status = CMD_OK;
}

void cmd_parse_port(void) {
	cmd_at_least_words(2);

	if (cmd_arg_port_separator(cmd_words_b[1]) == 0)
		return;

	//ROB TODO : port validation here, within the valid range of ports etc
	cmd_parse_port_NUMBER();
}

void cmd_parse_stp(void) {
	cmd_parse_stp__();
}

void cmd_parse_show(void) {
	cmd_at_least_words(1);
	print_string(
		"show xxx is now how to see settings\n"
		"Common uses:\n"
		"Management IP: system ip show\n"
		"Individual port status: port 1 show\n"
		"Individual lag status: lag 1 show\n"
	);
	cmd_status = CMD_OK;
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
