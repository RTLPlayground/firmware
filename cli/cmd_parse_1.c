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

void cmd_parse_flash(void)
{
	/* "flash" takes exactly one option; any other form is not a command. */
	if (cmd_words_len != 2) {
		cmd_error("Unknown command\n");
		return;
	}
	uint8_t c = cmd_buffer[cmd_words_b[1]];
	if (c == 's') {
		print_string("\nSECURITY REGISTERS\n");
		// The following will only show something else than 0xff if it was programmed for a managed switch
		print_string("Region 1: ");
		flash_region.addr = 0x0001000;
		flash_region.len = 40;
		flash_read_security();
		print_string("\nRegion 2: ");
		flash_region.addr = 0x0002000;
		flash_region.len = 40;
		flash_read_security();
		print_string("\nRegion 3: ");
		flash_region.addr = 0x0003000;
		flash_region.len = 40;
		flash_read_security();
	} else if (c == 'j') {
		print_string("\nJEDEC ID\n");
		flash_read_jedecid();
	} else if (c == 'u') {
		print_string("\nUNIQUE ID (note: only 4 bytes are likely correct here!)\n");
		flash_read_uid();
	}
}

__xdata uint8_t gpio_last_value[8] = { 0 };

// Print GPIO status
void cmd_parse_gpio(void) {
	for (uint8_t idx = 0; idx < 2; idx++) {
		reg_read(RTL837X_REG_GPIO_00_31_INPUT + (idx * 4));
		print_string("GPIO ");
		write_char(idx + '0');
		write_char(':');
		write_char(' ');

		print_byte(SFR_DATA_24);
		print_byte(SFR_DATA_16);
		print_byte(SFR_DATA_8);
		print_byte(SFR_DATA_0);

		write_char(' ');
		print_byte( gpio_last_value[(idx *4)] ^ SFR_DATA_24);
		gpio_last_value[(idx *4)] = SFR_DATA_24;
		print_byte( gpio_last_value[(idx *4) + 1] ^ SFR_DATA_16);
		gpio_last_value[(idx *4) + 1] = SFR_DATA_16;
		print_byte( gpio_last_value[(idx *4) + 2] ^ SFR_DATA_8);
		gpio_last_value[(idx *4) + 2] = SFR_DATA_8;
		print_byte( gpio_last_value[(idx *4) + 3] ^ SFR_DATA_0);
		gpio_last_value[(idx *4) + 3] = SFR_DATA_0;
		write_char('\n');
	}
}



__xdata uint8_t cmd_history[CMD_HISTORY_SIZE];
__xdata uint16_t cmd_history_ptr;

void cmd_parse_history(void)
{
	__xdata uint16_t p = (cmd_history_ptr + 1) & CMD_HISTORY_MASK;
	__xdata uint8_t found_begin = 0;
//			print_string("History ptr: ");
//			print_short(cmd_history_ptr); write_char('\n');
	while (p != cmd_history_ptr) {
//				print_short(p); write_char(' ');
		if (!cmd_history[p] || cmd_history[p] == '\n')
			found_begin = 1;
		if (found_begin && cmd_history[p])
			write_char(cmd_history[p]);
		p = (p + 1) & CMD_HISTORY_MASK;
	}
}

void clear_command_history(void) __banked
{
	for (cmd_history_ptr = 0; cmd_history_ptr < CMD_HISTORY_SIZE; cmd_history_ptr++)
		cmd_history[cmd_history_ptr] = 0;
	cmd_history_ptr = 0;
	return;
}

/* Append the command line just executed to the history. The caller checks save_cmd and cmd_status. */
void cmd_history_save(void)
{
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

void cmd_parse_leds(void)
{
	leds_dump();
}

void cmd_parse_phyget(void) {
	__xdata uint8_t phy_id, dev_id, hex_size;
	__xdata uint16_t reg;

	if (cmd_words_len != 4)
		return;

	if (!atoi_byte(cmd_words_b[2]))
		return;
	phy_id = atoi_results_u8;


	if (!atoi_byte(cmd_words_b[3]))
		return;
	dev_id = atoi_results_u8;

	hex_size = atoi_hex(cmd_words_b[4]);
	if (hex_size == 0 || hex_size > 2)
		return;

	reg = hexvalue[0];
	if (hex_size == 2) {
		reg <<= 8;
		reg |= hexvalue[1];
	}

	print_string("PHYGET: ");
	itoa(phy_id);
	print_string(":");
	itoa(dev_id);
	print_string(".");
	print_short(reg);
	print_string(": VAL: ");

	phy_read(phy_id, dev_id, reg);
	print_phy_data();
	write_char('\n');
}
void cmd_parse_physet(void) {
	__xdata uint8_t phy_id, dev_id, hex_size;
	__xdata uint16_t reg, val;

	if (cmd_words_len != 6)
		return;

	if (!atoi_byte(cmd_words_b[2]))
		return;

	phy_id = atoi_results_u8;

	if (!atoi_byte(cmd_words_b[3]))
		return;

	dev_id = atoi_results_u8;

	hex_size = atoi_hex(cmd_words_b[4]);
	if (hex_size == 0 || hex_size > 2)
		return;

	reg = hexvalue[0];
	if (hex_size == 2) {
		reg <<= 8;
		reg |= hexvalue[1];
	}

	hex_size = atoi_hex(cmd_words_b[5]);
	if (hex_size == 0 || hex_size > 2)
		return;

	val = hexvalue[0];
	if (hex_size == 2) {
		val <<= 8;
		val |= hexvalue[1];
	}

	print_string("PHYSET: ");
	itoa(phy_id);
	print_string(":");
	itoa(dev_id);
	print_string(".");
	print_short(reg);
	print_string(": VAL: ");

	phy_write(phy_id, dev_id, reg, val);

	print_short(val);
	write_char('\n');
}

void cmd_parse_regget(void) {
	if (cmd_words_len != 3)
		return;

	uint8_t hex_size = atoi_hex(cmd_words_b[2]);

	if (hex_size == 0 || hex_size > 2)
		return;

	uint16_t reg = hexvalue[0];
	if (hex_size == 2) {
		reg <<= 8;
		reg |= hexvalue[1];
	}

	print_string("REGGET: ");
	print_short(reg);
	print_string(": VAL: ");

	reg_read_m(reg);
	print_sfr_data();
	write_char('\n');
}

void cmd_parse_regset(void)
{
	if (cmd_words_len != 4)
		return;

	uint8_t hex_size = atoi_hex(cmd_words_b[2]);
	if (hex_size == 0 || hex_size > 2)
		return;

	uint16_t reg = hexvalue[0];
	if (hex_size == 2) {
		reg <<= 8;
		reg |= hexvalue[1];
	}

	hex_size = atoi_hex(cmd_words_b[3]);
	if (hex_size == 0 || hex_size > 4)
		return;

	// zero sfr memory data
	sfr_set_zero();

	// copy data over sfr memory
	uint8_t offset = 4 - hex_size;
	while(hex_size) {
		hex_size -= 1;
		sfr_data[offset + hex_size] = hexvalue[hex_size];
	}
	print_string("REGSET: ");
	print_short(reg);

	reg_write_m(reg);

	print_string(": VAL: ");
	print_sfr_data();
	write_char('\n');
}

void cmd_parse_rnd(void)
{
	// In order to get a new random numner, this bit has to be set each time!
	reg_bit_set(RTL837X_RLDP_RLPP, RLDP_RND_EN);
	reg_read_m(RTL837X_RAND_NUM1);
	print_byte(sfr_data[2]);
	print_byte(sfr_data[3]);
	reg_read_m(RTL837X_RAND_NUM0);
	print_byte(sfr_data[0]);
	print_byte(sfr_data[1]);
	print_byte(sfr_data[2]);
	print_byte(sfr_data[3]);
	write_char('\n');
}

void cmd_parse_sds(void)
{
	print_reg(RTL837X_REG_SDS_MODES);
	write_char('\n');
}

void cmd_parse_sdsget(void)
{
	__xdata uint8_t sds_id, page, reg, hex_size;

	if (cmd_words_len != 5)
		return;

	if (!atoi_byte(cmd_words_b[2]))
		return;

	sds_id = atoi_results_u8;

	hex_size = atoi_hex(cmd_words_b[3]);
	if (hex_size != 1)
		return;
	page = hexvalue[0];

	hex_size = atoi_hex(cmd_words_b[4]);
	if (hex_size != 1)
		return;
	reg = hexvalue[0];

	print_string("SDSGET: ");
	itoa(sds_id);
	print_string(":0x");
	print_byte(page);
	print_string(":0x");
	print_byte(reg);
	print_string(": VAL: ");

	sds_read(sds_id, page, reg);
	print_phy_data();
	write_char('\n');
}

void cmd_parse_sdsset(void)
{
	__xdata uint8_t sds_id, page, reg, hex_size;
	__xdata uint16_t val;

	if (cmd_words_len != 6)
		return;

	if (!atoi_byte(cmd_words_b[2]))
		return;

	sds_id = atoi_results_u8;

	hex_size = atoi_hex(cmd_words_b[3]);
	if (hex_size != 1)
		return;

	page = hexvalue[0];

	hex_size = atoi_hex(cmd_words_b[4]);
	if (hex_size != 1)
		return;
	reg = hexvalue[0];

	hex_size = atoi_hex(cmd_words_b[5]);
	if (hex_size == 0 || hex_size > 2)
		return;

	val = hexvalue[0];
	if (hex_size == 2) {
		val <<= 8;
		val |= hexvalue[1];
	}

	print_string("SDSSET: ");
	itoa(sds_id);
	print_string(":0x");
	print_byte(page);
	print_string(":0x");
	print_byte(reg);
	print_string(": VAL: ");

	sds_write_v(sds_id, page, reg, val);

	print_short(val);
	write_char('\n');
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

void cmd_parse_stat(void)
{
	port_stats_print();
}

static __code const char * __code const storm_types[STORM_TYPES] = { "bcast", "mcast", "ucast", "umcast" };

void cmd_parse_storm(void)
{
	uint8_t port, type, d;
	__xdata uint32_t rate;
	__xdata uint8_t *p;

	if (cmd_words_len == 1)
		return storm_show();
	if (cmd_words_len < 4 || !cmd_arg_port_separator(cmd_words_b[1]))
		goto err;
	port = atoi_results_u8;

	type = 0;
	while (!cmd_compare(2, storm_types[type])) {
		if (++type == STORM_TYPES)
			goto err;
	}

	if (cmd_words_len == 4 && cmd_compare(3, "off"))
		return storm_off(port, type);
	if (cmd_words_len != 5)
		goto err;

	rate = 0;
	p = &cmd_buffer[cmd_words_b[3]];
	do {
		d = *p++ - '0';
		if (d > 9 || rate > 99999999)
			goto err;
		rate = (rate << 3) + (rate << 1) + d;
	} while (*p != ' ' && *p != NUL);

	if (cmd_compare(4, "pps")) {
		if (!rate || rate > 0xfffff)
			goto err;
		storm_set(port, type, rate, 1);
	} else if (cmd_compare(4, "kbps")) {
		if (!rate || rate > 10000000)
			goto err;
		storm_set(port, type, rate, 0);
	} else {
		goto err;
	}
	return;

err:
	cmd_error("usage: storm [<port> bcast|mcast|ucast|umcast <rate> pps|kbps|off]\n");
}

/* Scratch for cmd_parse_syslog(), in xdata: a local here would take internal RAM
 * the linker has none of. */
__xdata uint8_t  syslog_port_was_on;

void cmd_parse_syslog(void)
{
	if (cmd_words_len < 2) // no argument -> print status
	{
		print_string("Current syslog status: ");
		if (syslog_state.enabled) {
			print_string("enabled, sending to ");
			print_ip(syslog_state.server_ip);
			write_char(':'); itoa_short(syslog_state.server_port);
			write_char('\n');
		} else {
			print_string("disabled\n");
		}
		return;
	}

	if (cmd_compare(1, "on")) {
		syslog_start();
	} else if (cmd_compare(1, "off")){
		syslog_stop();
	} else if (cmd_compare(1, "ip")) {
		if (cmd_words_len < 3) { // no additional arguemnt -> print current ip
			print_string("Current syslog IP: ");
			print_ip(syslog_state.server_ip);
			return;
		} else if (parse_ip(cmd_words_b[2]) != 0) {
			uint8_t was_enabled = syslog_state.enabled;
			if (was_enabled)
				syslog_stop();
			print_string("Setting new syslog IP.\n");
			syslog_state.server_ip[0] = ip[0]; syslog_state.server_ip[1] = ip[1];
			syslog_state.server_ip[2] = ip[2]; syslog_state.server_ip[3] = ip[3];
			if (was_enabled)
				syslog_start();
		} else {
			cmd_error("Invalid IP address\n");
		}
	} else if (cmd_compare(1, "port")) {
		if (cmd_words_len < 3) { // no additional argument -> print current port
			print_string("Current syslog port: ");
			itoa_short(syslog_state.server_port); write_char('\n');
			return;
		}
		/* atoi_short() returns zero for no digits and for a value past
		 * 65535; port zero is not a port either, so both tests are needed. */
		if (!atoi_short(cmd_words_b[2]) || !atoi_results_short) {
			cmd_error("Invalid port\n");
			return;
		}
		/* The port is frozen into the connection by uip_udp_new(), so
		 * changing it has to tear the connection down and build a new one -
		 * same dance as setting the address above. */
		syslog_port_was_on = syslog_state.enabled;
		if (syslog_port_was_on)
			syslog_stop();
		print_string("Setting new syslog port.\n");
		syslog_state.server_port = atoi_results_short;
		if (syslog_port_was_on)
			syslog_start();
	}
	else
	{
		cmd_error("syslog [on|off|ip [ip-address]|port [number]]\n"
			  "  on/off enables or disables syslog, ip sets the syslog server IP address,\n"
			  "  port sets the destination UDP port (default 514)\n");
	}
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

void cmd_parse_temp(void)
{
	print_string("\nChip temperature: ");
	print_temperature(RTL837X_TM_RESULT);
	print_string("At power-on:      ");
	print_temperature(RTL837X_TM_RESULT_POWERON);
}

// Show software version
void print_sw_version(void) __banked {
	print_string("Software version: " VERSION_SW);
	print_string("\nBuild date: " BUILD_DATE);
	print_string("\nCompiler: SDCC " STR(__SDCC_VERSION_MAJOR) "." STR(__SDCC_VERSION_MINOR) "." STR(__SDCC_VERSION_PATCH) " #" STR(__SDCC_REVISION));
	print_string("\nToolchain: " SDCC_TOOLCHAIN);
	print_string("\nHardware: ");
	print_string(machine.machine_name);
	write_char('\n');
}

void cmd_parse_version(void)
{
	print_sw_version();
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

	if (atoi_byte(cmd_words_b[1]) != 1 || atoi_results_u8 > 4 || atoi_results_u8 < 1)
		return;

	cmd_parse_lag_NUMBER();
}
void cmd_parse_help(void) {
	cmd_error("Sorry, there is no help at the moment.\n");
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
	if (cmd_words_len < 2)
		return;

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
	} else if (cmd_compare(1, "passwd")) {
		cmd_parse_system_passwd();
	} else if (cmd_compare(1, "reboot")) {
		cmd_parse_system_reboot();
	} else if (cmd_compare(1, "session-timeout")) {
		cmd_parse_system_session_timeout();
	} else if (cmd_compare(1, "syslog")) {
		cmd_parse_system_syslog();
	}
}
// vlan 1 <xxxx>
void cmd_parse_vlan(void) {
	if (cmd_words_len < 2)
		return;

	vlan_settings.vlan = 0;
	vlan_settings.members = 0;
	vlan_settings.tagged = 0;

	if (atoi_short(cmd_words_b[1]) == 0)
		return;

	if (atoi_results_short > 4094 || atoi_results_short == 0)
		return;

	vlan_settings.vlan = atoi_results_short;

	cmd_parse_vlan_NUMBER();
}
