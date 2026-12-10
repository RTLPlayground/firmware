#ifndef _CMD_PARSE_UTIL_H_
#define _CMD_PARSE_UTIL_H_

/*
 * Internals shared by the command parser (cmd_parser.c) and the per-verb
 * parsers (cmd_parse_<verb>.c). Nothing outside cli/ needs this header;
 * cmd_parser.h is the public interface.
 */

#include <stdint.h>
#include "rtl837x_regs.h"
#include "rtl837x_common.h"
#include "cmd_parser.h"

/* The command line: cmd_buffer holds the NUL-terminated text, cmd_words_b[n]
 * is the index in cmd_buffer where word n starts and cmd_words_len is the
 * number of words (valid indices are 0 .. cmd_words_len - 1). A fixed-capacity
 * vector of at most N_WORDS words. Filled in by cmd_tokenize(). */
#define N_WORDS 15
extern __xdata uint8_t cmd_words_len;
extern __xdata uint8_t cmd_words_b[N_WORDS];

/* Cleared by execute_config() while the startup configuration is applied, so
 * those commands do not end up in the command history. */
extern __xdata char save_cmd;

/* Results of the argument parsers below */
extern __xdata uint8_t hexvalue[4];
extern __xdata uint8_t ip[4];
extern __xdata uint8_t ip_prefix;
extern __xdata uint8_t mac_parse_result[6];
extern __xdata uint16_t atoi_results_short;
extern __xdata uint8_t atoi_results_u8;

/* Does word `start` equal the NUL-terminated string `cmd`? */
uint8_t cmd_compare(uint8_t start, __code const uint8_t * cmd);

/*
 * Keyword tables: a list macro applies X(name, handler) to each entry, and
 * CMD_PARSER_TABLE turns it into a list of names and a matching list of
 * handlers. cmd_execute(word, t) runs the handler whose name equals that word.
 *
 *   #define PORT_CMDS(X) \
 *       X("show", cmd_parse_port_NUMBER_show) \
 *       X("name", cmd_parse_port_NUMBER_name)
 *   CMD_PARSER_TABLE(port_cmds, PORT_CMDS);
 *   ...
 *   cmd_execute(2, port_cmds);
 *
 * Handlers must be plain void(void) functions in the caller's bank.
 */
typedef void (*cmd_fn)(void);
typedef __code const char *cmd_str;

#define CMD_KEYWORD_NAME_(name, item) name,
#define CMD_KEYWORD_ITEM_(name, item) item,

#define CMD_PARSER_TABLE(t, LIST) \
	static __code const cmd_str t##_names[] = { LIST(CMD_KEYWORD_NAME_) 0 }; \
	static __code const cmd_fn t##_fns[] = { LIST(CMD_KEYWORD_ITEM_) }

#define cmd_execute(word, t) cmd_execute_((word), t##_names, t##_fns)

uint8_t cmd_match(uint8_t start, __code const cmd_str *list);
void cmd_execute_(uint8_t word, __code const cmd_str *names, __code const cmd_fn *fns);

uint8_t atoi_hex(uint8_t idx);
uint8_t atoi_byte(uint8_t idx);
uint8_t atoi_short(uint8_t idx);

// parsers that assert the entire string is a number
uint8_t atoi_byte_word(uint8_t idx);
uint8_t atoi_short_word(uint8_t idx);

/* Port arguments: the front panel number is translated to the logical port,
 * which is returned in atoi_results_u8. */
uint8_t cmd_arg_port(uint8_t idx);
uint8_t cmd_arg_port_separator(uint8_t idx);
uint8_t cmd_arg_port_cpu_separator(uint8_t idx);

__bit cmd_is_space(uint8_t idx);
__bit cmd_is_space_or_nul(uint8_t idx);

uint8_t parse_ip_with_cidr(uint8_t idx);
uint8_t parse_ip(uint8_t idx);
uint8_t parse_mac(uint8_t idx);

/* Reports a usage or argument error and sets cmd_status */
void cmd_error(__code const char *msg);

/* Maps characters that are not safe in a name (control characters, quotes, backslash) to '.' */
uint8_t name_char(uint8_t c);

// cmd must be exactly n words, reject any extra
#define cmd_expect_words(n) \
	do { if (cmd_words_len != (n)) return; } while (0)

// cmd must be between min and max words (inclusive)
#define cmd_expect_words_range(min, max) \
	do { if ((uint8_t)(cmd_words_len - (min)) > (uint8_t)((max) - (min))) return; } while (0)

// cmd must have at least n words
#define cmd_at_least_words(n) \
	do { if (cmd_words_len < (n)) return; } while (0)

#endif
