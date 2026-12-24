#ifndef _CMD_PARSE_2_STP_H
#define _CMD_PARSE_2_STP_H
#include "cmd_parse_util.h"

void parse_and_set_stp_state(uint8_t port);
void parse_and_set_stp_port_cost(uint8_t port);
void parse_and_set_stp_edge(uint8_t port);
void parse_and_set_stp_p2p(uint8_t port);
void parse_and_set_stp_priority(uint8_t port);
void parse_and_set_stp_guard(uint8_t port);
void parse_and_set_stp_filter(uint8_t port);

#endif