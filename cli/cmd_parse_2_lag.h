#ifndef _CMD_PARSE_2_LAG_H
#define _CMD_PARSE_2_LAG_H
#include "cmd_parse_util.h"

void cmd_parse_lag_NUMBER(void);
void cmd_parse_lag_NUMBER_show(void);
void cmd_parse_lag_NUMBER_remove(void);
void cmd_parse_lag_NUMBER_ports(uint8_t);
void cmd_parse_lag_NUMBER_laghash(void);
void cmd_parse_lag_NUMBER_stp(void);
void cmd_parse_lag_NUMBER_stp_cost(void);
void cmd_parse_lag_NUMBER_stp_edge(void);
void cmd_parse_lag_NUMBER_stp_p2p(void);
void cmd_parse_lag_NUMBER_stp_priority(void);
void cmd_parse_lag_NUMBER_stp_guard(void);
void cmd_parse_lag_NUMBER_stp_filter(void);

#endif