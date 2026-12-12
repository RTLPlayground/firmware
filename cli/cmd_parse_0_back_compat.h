#ifndef _CMD_PARSE_0_BACK_COMPAT_H
#define _CMD_PARSE_0_BACK_COMPAT_H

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

void back_compat_handlers(void);

void cmd_parse_hostname__(void);
void cmd_parse_eee__(void);
void cmd_parse_gw__(void);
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
void cmd_parse_session__(void);
void cmd_parse_sfp__(void);
void cmd_parse_vlan__(void);
void cmd_parse_port__(void);
void cmd_parse_pvid__(void);

#endif