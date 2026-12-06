// #define DEBUG

#include "cmd_parse_util.h"
#include "cmd_parse_1.h"
#include "cmd_parse_stp.h"
#include "cmd_parse_health.h"
#include "rtl837x_flash.h"
#include "version.h"
#include "../rtl837x_common.h"

#pragma codeseg BANK2
#pragma constseg BANK2

extern volatile __xdata uint32_t ticks;
extern __xdata uint8_t flash_buf[FLASH_BUF_SIZE];
extern __xdata struct flash_region_t flash_region;
extern __xdata char passwd[21];

// Buffer for writing to flash 0x1fd000, copy to 0x1fe000
__xdata uint8_t cmd_buffer[CMD_BUF_SIZE];

__xdata	char save_cmd;

// These variables combined create a Fixed-capacity vector/bounded buffer.
// `N_WORDS`: The total number of command arguments that can be tracked.
// `cmd_words_len` stores the number of arguments found inside `cmd_buffer`
// `cmd_words_b` stores the index into `cmd_buffer`, check `cmd_words_len` is index is valid.
__xdata uint8_t cmd_words_len;
__xdata uint8_t cmd_words_b[N_WORDS];

// Error set by commands
__xdata uint8_t cmd_status;

// Whether to use permit old format as well
// set only for boot
__xdata uint8_t cmd_back_compat;

// Parse command into words
// cmd_words_len contains the number of words found.
// cmd_words_b[] contains only start of a word offset.
// Returns the parsing status via `cmd_status`-variable.
void cmd_tokenize(void) __banked
{
#ifdef DEBUG
	print_string("Tokenizing command\n");
	print_string_x(&cmd_buffer[0]);
	write_char('<'); write_char('\n');
#endif
	cmd_status = CMD_OK;
	uint8_t line_ptr = 0;
	uint8_t is_white = 1;
	uint8_t word = 0;
	uint8_t c = 0;

	while(1) {
		c = cmd_buffer[line_ptr];
		
		if (c == NUL) {
			// Store the word count
			cmd_words_len = word;
			break;
		}

		if (line_ptr == CMD_BUF_SIZE - 1) {
			cmd_status = CMD_ERR_TOO_LONG;
			return;
		}

		if (is_white && c != ' ') {
			is_white = 0;

			cmd_words_b[word++] = line_ptr;
			if (word >= N_WORDS) {
				cmd_words_len = 0;
				print_string("\nSyntax error: too many arguments.");
				cmd_status = CMD_ERR_TOO_MANY_ARGUMENTS;
				return;
			}
		} else if (c == ' ') {
			is_white = 1;
		}

		line_ptr++;
	}
}

//remove these
void back_compat_handlers(void) {
	// OLD HANDLERS HERE:
	if (cmd_words_len >= 1) {
		if (cmd_compare(0, "sfp")) {
			cmd_parse_sfp__();
		} else if (cmd_compare(0, "port")) {
			cmd_parse_port__();
		} else if (cmd_compare(0, "mtu")) {
			cmd_parse_mtu__();
		} else if (cmd_compare(0, "ip")) {
			cmd_parse_ip__();
		} else if (cmd_compare(0, "gw")) {
			cmd_parse_gw__();
		} else if (cmd_compare(0, "netmask")) {
			cmd_parse_netmask__();
		} else if (cmd_compare(0, "igmp")) {
			cmd_parse_igmp__();
		} else if (cmd_compare(0, "mac")) {
			cmd_parse_mac__();
		} else if (cmd_compare(0, "hostname")) {
			cmd_parse_hostname__();
		} else if (cmd_compare(0, "stp")) {
			cmd_parse_stp__();
#ifdef HEALTH
		} else if (cmd_compare(0, "health")) {
			cmd_parse_health();
#endif
		} else if (cmd_compare(0, "lacp")) {
			cmd_parse_lacp__();
		} else if (cmd_compare(0, "pvid")) {
			cmd_parse_pvid__();
		} else if (cmd_compare(0, "vlan")) {
			cmd_parse_vlan__();
		} else if (cmd_compare(0, "lag")) {
			cmd_parse_lag__();
		} else if (cmd_compare(0, "laghash")) {
			cmd_parse_laghash__();
		} else if (cmd_compare(0, "passwd")) {
			cmd_parse_passwd__();
		} else if (cmd_compare(0, "eee")) {
			cmd_parse_eee__();

		} else if (cmd_compare(0, "ingress")) {
			cmd_parse_ingress__();
		} else if (cmd_compare(0, "session")) {
			cmd_parse_session__();
		} else {
			cmd_error("Unknown command\n");
		}
	}
}
// Identify command
void cmd_parser(void) __banked
{
#ifdef DEBUG
	print_long(ticks);
	print_string("Parsing command\n");
	print_string_x(&cmd_buffer[0]);
	write_char('<'); write_char('\n');
	print_string("CMD-words: ");
	print_byte(cmd_words_len); write_char(' ');
	print_byte(cmd_words_b[0]); write_char(' ');
	print_byte(cmd_words_b[1]); write_char(' ');
	print_byte(cmd_words_b[2]); write_char(' ');
	print_byte(cmd_words_b[3]); write_char(' ');
	print_byte(cmd_words_b[4]); write_char(' ');
	print_byte(cmd_words_b[5]); write_char(' ');
	print_byte(cmd_words_b[6]); write_char('\n');
#endif

	if (cmd_words_len < 1)
		return;

	if (cmd_compare(0, "debug")) {
		cmd_parse_debug();
	} else if (cmd_compare(0, "feature")) {
		cmd_parse_feature();
	} else if (cmd_compare(0, "lag")) {
		cmd_parse_lag();
	} else if (cmd_compare(0, "help")) {
		cmd_parse_help();
	} else if (cmd_compare(0, "port")) {
		cmd_parse_port();
	} else if (cmd_compare(0, "status")) {
		port_stats_print();
	} else if (cmd_compare(0, "stp")) {
		cmd_parse_stp();
	} else if (cmd_compare(0, "system")) {
		cmd_parse_system();
	} else if (cmd_compare(0, "vlan")) {
		cmd_parse_vlan();
	}

	if (cmd_back_compat)
		back_compat_handlers();

	if (save_cmd && cmd_words_len && cmd_status == CMD_OK)
		cmd_history_save();
}

#define FLASH_READ_BURST_SIZE 0x100
#define PASSWORD "1234"

#if CONFIG_LEN % FLASH_READ_BURST_SIZE
	#error "CONFIG_LEN not a multiple of FLASH_READ_BURST_SIZE"
#endif
void execute_config(void) __banked
{
	cmd_back_compat = 1;
	__xdata uint32_t pos = CONFIG_START;
	__xdata uint8_t pages_left = CONFIG_LEN / FLASH_READ_BURST_SIZE;

	// Set default password, it can be overwritten in the configuration file
	strtox(passwd, PASSWORD);
	save_cmd = 0;

	uint8_t cmd_idx = 0;
	uint8_t skipping = 0;
	do {
		flash_region.addr = pos;
		flash_region.len = FLASH_READ_BURST_SIZE;
		flash_read_bulk(flash_buf);

		__xdata uint8_t cfg_idx = 0;
		uint8_t c = 0;
		do {
			if (cmd_idx >= (CMD_BUF_SIZE - 1)) {
				cmd_buffer[cmd_idx] = NUL;
				print_string("ERROR: Command too long, skipped: ");
				print_string_x(cmd_buffer);
				write_char('\n');
				cmd_idx = 0;
				skipping = 1;
			}
			c = flash_buf[cfg_idx++];
			if (c == 0 || c == '\n' || c == '\r') {
				if (skipping) {
					skipping = 0;
				} else {
					cmd_buffer[cmd_idx] = NUL;
					if (cmd_idx) {
						cmd_tokenize();
						if (cmd_status == CMD_OK)
							cmd_parser();
					}
				}
				if (c == 0)
					goto config_done;
				cmd_idx = 0;
				continue;
			}

			if (!skipping) {
				cmd_buffer[cmd_idx] = c;
				cmd_idx++;
			}
		} while (cfg_idx);

		pages_left--;
		pos += FLASH_READ_BURST_SIZE;
	} while(pages_left);

config_done:
	// Start saving commands to cmd_history
	clear_command_history();
	save_cmd = 1;
	cmd_back_compat = 0;
}


// Execute multiple commands
// If a command is too long or can't be tokenized, remaining commands are not executed
// Returns the status via `cmd_status`-variable.
void execute_commands(__xdata uint8_t *p) __banked {
	__xdata uint8_t failed = CMD_OK;
	cmd_status = CMD_OK;
	uint8_t cmd_idx = 0;
	while (1) {
		if (*p == 0 || *p == '\n' || *p == '\r') {
			if (cmd_idx) {
				cmd_buffer[cmd_idx] = NUL;
				cmd_tokenize();
				if (cmd_status != CMD_OK)
					return;
				cmd_parser();
				if (failed == CMD_OK)
					failed = cmd_status;
			}
			if (*p == 0) {
				cmd_status = failed;
				return;
			}
			cmd_idx = 0;
		} else {
			if (cmd_idx < (CMD_BUF_SIZE - 1)) {
				cmd_buffer[cmd_idx++] = *p;
			} else {
				cmd_buffer[CMD_BUF_SIZE - 1] = NUL;
				print_string("ERROR: Command too long: ");
				print_string_x(cmd_buffer);
				write_char('\n');
				cmd_status = CMD_ERR_TOO_LONG;
				return;
			}
		}
		p++;
	};
}
