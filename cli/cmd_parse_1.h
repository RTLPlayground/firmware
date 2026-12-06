#ifndef _CMD_PARSE_1_H
#define _CMD_PARSE_1_H

// #define DEBUG
// #define REGDBG 1

#include "dns.h"
#include "machine.h"
#include "ntp.h"
#include "phy.h"
#include "rtl837x_bandwidth.h"
#include "rtl837x_cabletest.h"
#include "rtl837x_common.h"
#include "rtl837x_flash.h"
#include "rtl837x_igmp.h"
#include "rtl837x_lacp.h"
#include "rtl837x_leds.h"
#include "rtl837x_lldp.h"
#include "rtl837x_phy.h"
#include "rtl837x_port.h"
#include "rtl837x_regs.h"
#include "rtl837x_sfr.h"
#include "rtl837x_storm.h"
#include "rtl837x_stp.h"
#include "rtl837x_trap.h"
#include "httpd/sessions.h"
#include "sfp.h"
#include <stdint.h>
#include "uip/uip.h"
#include "version.h"


void cmd_parse_bw(void);
void cmd_parse_dns(void) __banked __reentrant;
void cmd_parse_eee__(void);
void cmd_parse_gw__(void);
void cmd_history_save(void);
void cmd_parse_hostname__(void);
void cmd_parse_igmp__(void);
void cmd_parse_ingress__(void);
void cmd_parse_ip__(void);
void cmd_parse_lacp__(void);
void cmd_parse_lag__(void);
void cmd_parse_laghash__(void);
void cmd_parse_mac__(void);
void cmd_parse_mtu__(void);
void cmd_parse_netmask__(void);
void cmd_parse_passwd__(void);
void cmd_parse_phyget(void);
void cmd_parse_physet(void);
void cmd_parse_port__(void);
void cmd_parse_pvid__(void);
void cmd_parse_regget(void);
void cmd_parse_regset(void);
void cmd_parse_reset(void);
void cmd_parse_rnd(void);
void cmd_parse_sdsget(void);
void cmd_parse_sds(void);
void cmd_parse_sdsset(void);
void cmd_parse_session__(void);
void cmd_parse_sfp(void);
void cmd_parse_storm(void);
void cmd_parse_syslog(void);
void cmd_parse_vlan__(void);

void clear_command_history(void) __banked;
void print_sw_version(void) __banked;


/* New Handlers */

void cmd_parse_debug(void);
void cmd_parse_feature(void);
void cmd_parse_lag(void);
void cmd_parse_help(void);
void cmd_parse_port(void);
void cmd_parse_remove(void);
void cmd_parse_stp(void);
void cmd_parse_system(void);
void cmd_parse_vlan(void);

bool sfp_print_measurements(uint8_t sfp);

#endif