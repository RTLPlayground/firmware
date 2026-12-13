#ifndef _CMD_PARSE_2_SYSTEM_H
#define _CMD_PARSE_2_SYSTEM_H
#include "cmd_parse_util.h"
#include "../rtl837x_common.h"

void cmd_parse_system_dns(void);
void cmd_parse_system_dns_server(void);
void cmd_parse_system_dst(void);
void cmd_parse_system_factory_reset(void);
void cmd_parse_system_hostname(void);
void cmd_parse_system_hostname_show(void);
void cmd_parse_system_hostname_set(void);
void cmd_parse_system_ip(void);
void cmd_parse_system_ip_show(void);
void cmd_parse_system_ip_static(void);
void cmd_parse_system_ip_gateway(void);
void cmd_parse_system_mac(void);
void cmd_parse_system_mac_set(void);
void cmd_parse_system_mac_show(void);
void cmd_parse_system_mac_table(void);
void cmd_parse_system_mgmt_vlan(void);
void cmd_parse_system_ntp(void);
void cmd_parse_system_ntp_interval(void);
void cmd_parse_system_ntp_timezone(void);
void cmd_parse_system_ntp_server(void);
void cmd_parse_system_password(void);
void cmd_parse_system_reboot(void);
void cmd_parse_system_session_timeout(void);
void cmd_parse_system_syslog(void);
void cmd_parse_system_syslog_port(void);
void cmd_parse_system_syslog_show(void);
void cmd_parse_system_syslog_server(void);
void cmd_parse_system_version(void);

#endif