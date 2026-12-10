#include "cmd_parse_2_system.h"

#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata struct syslog_state syslog_state;
extern __xdata struct dhcp_state dhcp_state;
extern __code const struct machine machine;
extern __xdata struct ntp_state ntp_state;
extern __xdata uint16_t session_timeout;
extern __xdata uint16_t management_vlan;
extern __xdata char passwd[21];

// system dns server 10.10.10.10 20.20.20.20
void cmd_parse_system_dns(void) {
    cmd_expect_words_range(4,5);

    if (cmd_compare(2, "server")) {
        __xdata uint8_t ip1[4] = {0,0,0,0};
        __xdata uint8_t ip2[4] = {0,0,0,0};

        if (parse_ip(cmd_words_b[3]) == 0)
            return;
        memcpy(ip1, ip, 4);
        if (cmd_words_len == 5) {
            if (parse_ip(cmd_words_b[4]) == 0)
                return;
            memcpy(ip2, ip, 4);
        }
        memcpy(dns_state.server[0], ip1, 4);
        memcpy(dns_state.server[1], ip2, 4);
        cmd_status = CMD_OK;
    }
}
// system dst [off|eu|us]
void cmd_parse_system_dst(void) {
    cmd_expect_words(3);

    if (cmd_compare(2, "off")) {
        ntp_state.dst = NTP_DST_OFF;
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "eu")) {
        ntp_state.dst = NTP_DST_EU;
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "us")) {
        ntp_state.dst = NTP_DST_US;
        cmd_status = CMD_OK;
    }
}

// system factory-reset
void cmd_parse_system_factory_reset(void) {
    cmd_expect_words(2);
    print_string("\nFACTORY RESET\n\n");
    flash_default_config();
    cmd_status = CMD_OK;
}

// system hostname set <name>
// system hostname show
void cmd_parse_system_hostname(void) {
    cmd_at_least_words(3);

    if (cmd_compare(2,"show")) {
        cmd_parse_system_hostname_show();
    } else if (cmd_compare(2, "set")) {
        cmd_parse_system_hostname_set();
    }
}

// system hostname set blah
void cmd_parse_system_hostname_set(void) {
    cmd_expect_words(4);

    __xdata uint8_t *src = &cmd_buffer[cmd_words_b[3]];
    uint8_t len = 0;

    while (src[len] != NUL && src[len] != ' ') {
        if (len == sizeof(hostname) - 1)
            return;
        if (src[len] != name_char(src[len]))
            return;
        len++;
    }

    memcpy(hostname, src, len);
    hostname[len] = NUL;
    cmd_status = CMD_OK;
}

void cmd_parse_system_hostname_show(void) {
    cmd_expect_words(3);
    print_string_x(hostname);
    write_char('\n');
    cmd_status = CMD_OK;
}

// system ip show
void cmd_parse_system_ip_show(void) {
    cmd_expect_words(3);
    print_string("Current IP: ");
    print_ip(uip_hostaddr);
    print_string("Current netmask: ");
    print_ip(uip_netmask); write_char('\n');
    print_string("Current gw: ");
    print_ip(uip_draddr); write_char('\n');
    if (dhcp_state.state == DHCP_LEASING) {
        print_string(" (dhcp, renewal in sec: ");
        print_short(dhcp_state.dhcp_timer);
        write_char(')');
    } else {
        print_string(" (static)");
    }
    write_char('\n');
    cmd_status = CMD_OK;
}

// system ip
void cmd_parse_system_ip(void) {
    cmd_at_least_words(3);

    if (cmd_compare(2, "dhcp")) {
        cmd_expect_words(3);
        dhcp_start();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "static")) {
        cmd_parse_system_ip_static();
    } else if (cmd_compare(2, "show")) {
        cmd_expect_words(3);
        cmd_parse_system_ip_show();
    }
}

// system ip static 10.10.10.10/24
void cmd_parse_system_ip_static(void) {
    cmd_expect_words(4);

    if (parse_ip_with_cidr(cmd_words_b[3]) == 0) {
        return;
    }

    if (dhcp_state.state)
        dhcp_stop();

    uint8_t mask[4];
    uint8_t bits = ip_prefix;

    uip_ipaddr(&uip_hostaddr, ip[0], ip[1], ip[2], ip[3]);

    for (uint8_t i = 0; i < 4; i++) {
        mask[i] = bits >= 8 ? 255 : bits ? (uint8_t)(255u << (8 - bits)) : 0;
        bits = bits > 8 ? bits - 8 : 0;
    }
    uip_ipaddr(&uip_netmask, mask[0], mask[1], mask[2], mask[3]);
    cmd_status = CMD_OK;
}

// system mac set xxx
// system mac show
void cmd_parse_system_mac(void) {
    cmd_at_least_words(3);

    if (cmd_compare(2, "show")) {
        cmd_parse_system_mac_show();
    } else if (cmd_compare(2, "set")) {
        cmd_parse_system_mac_set();
    }
}

void cmd_parse_system_mac_show(void) {
    cmd_expect_words(3);
    print_string("Current MAC: ");
    print_mac(uip_ethaddr.addr);
    write_char('\n');
    cmd_status = CMD_OK;
}
void cmd_parse_system_mac_set(void) {
    cmd_expect_words(4);

    if (parse_mac(cmd_words_b[3]) == 0)
        return;

    if ((mac_parse_result[0] & 0x01) || ((mac_parse_result[0] | mac_parse_result[1] | mac_parse_result[2]) == 0)) {
        return;
    }
    memcmp(mac_parse_result, uip_ethaddr.addr, 6);

    // Swap the static management entry over to the new address: remove the
    // old one (still in uip_ethaddr) before overwriting it.
    port_l2_static_mgmt(uip_ethaddr.addr, management_vlan, true);
    memcpy(uip_ethaddr.addr, mac_parse_result, 6);
    port_l2_static_mgmt(uip_ethaddr.addr, management_vlan, false);

    print_string("MAC set to: ");
    print_mac(uip_ethaddr.addr);
    cmd_status = CMD_OK;
}


// system mac-table [show|clear]
void cmd_parse_system_mac_table(void) {
    cmd_expect_words(3);

    if (cmd_compare(2, "show")) {
        port_l2_learned();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "clear")) {
        port_l2_forget();
        cmd_status = CMD_OK;
    }
}

// system mgmt-vlan show
void cmd_parse_system_mgmt_vlan_show(void) {
    cmd_expect_words(3);
    print_string("Management VLAN: ");
    print_short(management_vlan);
    write_char('\n');
    cmd_status = CMD_OK;
}

// system mgmt-vlan set x
void cmd_parse_system_mgmt_vlan_set(void) {
    cmd_expect_words(4);

    if (atoi_short_word(cmd_words_b[3]) == 0 || atoi_results_short > 4094 || atoi_results_short == 0)
        return;

    uint16_t new_mgmt_vlan = atoi_results_short;

    port_l2_static_mgmt(uip_ethaddr.addr, management_vlan, true);
    management_vlan = new_mgmt_vlan;
    port_l2_static_mgmt(uip_ethaddr.addr, new_mgmt_vlan, false);

    if (dhcp_state.state != DHCP_OFF)
        dhcp_start();

    print_string("Management VLAN set to ");
    print_short(new_mgmt_vlan);
    write_char('\n');
    cmd_status = CMD_OK;
}

// system mgmt-vlan [set|show]
void cmd_parse_system_mgmt_vlan(void) {
    cmd_at_least_words(3);

    if (cmd_compare(2, "show")) {
        cmd_parse_system_mgmt_vlan_show();
    } else if (cmd_compare(2,"set")) {
        cmd_parse_system_mgmt_vlan_set();
    }
}

// system ntp show
void cmd_parse_system_ntp_show(void) {
    cmd_expect_words(3);
    ntp_show();
    ntp_show_time();
    cmd_status = CMD_OK;
}
// system ntp
void cmd_parse_system_ntp(void) {
    cmd_at_least_words(2);

    if (cmd_compare(2, "server")) {
        cmd_parse_system_ntp_server();
    } else if (cmd_compare(2, "interval")) {
        cmd_parse_system_ntp_interval();
    } else if (cmd_compare(2, "timezone")) {
        cmd_parse_system_ntp_timezone();
    } else if (cmd_compare(2, "show")) {
        cmd_parse_system_ntp_show();
    } else if (cmd_compare(2, "on")) {
        cmd_expect_words(3);
        ntp_start();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "off")) {
        cmd_expect_words(3);
        ntp_stop();
        cmd_status = CMD_OK;
    }
}

void cmd_parse_system_ntp_interval(void) {
    cmd_expect_words(4);

    if (!atoi_short_word(cmd_words_b[3]) || !atoi_results_short || atoi_results_short > 1440)
        return;

    ntp_state.interval = atoi_results_short;
    cmd_status = CMD_OK;
}

void cmd_parse_system_ntp_timezone(void) {
    cmd_expect_words(4);

    __xdata uint8_t *s = &cmd_buffer[cmd_words_b[3]];
    uint8_t neg = 0, h = 0, m = 0, n = 0;
    uint16_t v;

    if (*s == '+' || *s == '-')
        neg = *s++ == '-';
    while (*s >= '0' && *s <= '9') {
        h = h * 10 + (*s++ - '0');
        if (++n > 2)
            return;
    }
    if (!n)
        return;
    if (*s == ':') {
        s++;
        if (s[0] < '0' || s[0] > '9' || s[1] < '0' || s[1] > '9')
            return;
        m = (s[0] - '0') * 10 + s[1] - '0';
        s += 2;
    }
    if ((*s && *s != ' ') || (m && m != 30 && m != 45))
        return;
    v = (uint16_t)h * 60 + m;
    if (v > (neg ? 720 : 840))
        return;

    ntp_state.offset = neg ? -(int16_t)v : (int16_t)v;
    cmd_status = CMD_OK;
}
// system ntp server blah
void cmd_parse_system_ntp_server(void) {
    cmd_expect_words(4);

    __xdata uint8_t *s = &cmd_buffer[cmd_words_b[3]];
    uint8_t n;

    for (n = 0; s[n] && s[n] != ' '; n++)
        if (n == DNS_NAME_LEN - 1)
            return;
    memcpy(ntp_state.server, s, n);
    ntp_state.server[n] = 0;

    if (ntp_state.enabled)
        ntp_start();
    cmd_status = CMD_OK;
}


// system password
void cmd_parse_system_password(void) {
    cmd_at_least_words(3);

    // cmd_words_len can be more if a SPACE in the password
    uint8_t i = cmd_words_b[2];
    uint8_t j = 0;
    while (cmd_buffer[i + j] != NUL) {
        if (j == sizeof(passwd) - 1)
            return;
        ++j;
    }
    memcpy(passwd, &cmd_buffer[i], j + 1);
    /* Logins made with the old password end here. With one session the next
     * login pushed a leftover one out; with several it would stay valid. */
    session_init();
    cmd_status = CMD_OK;
}

// system reboot
void cmd_parse_system_reboot(void) {
    cmd_expect_words(2);
    print_string("\nREBOOT\n\n");
    reset_chip();
    cmd_status = CMD_OK;
}

// system session-timeout blah
void cmd_parse_system_session_timeout(void) {
    cmd_expect_words(3);

    if (!atoi_short_word(cmd_words_b[2]) || !atoi_results_short)
        return;

    session_timeout = atoi_results_short;
    cmd_status = CMD_OK;
}

// system syslog [server|port|on|off|show]
void cmd_parse_system_syslog(void) {
    cmd_at_least_words(3);

    if (cmd_compare(2, "server")) {
        cmd_parse_system_syslog_server();
    } else if (cmd_compare(2, "port")) {
        cmd_parse_system_syslog_port();
    }else if (cmd_compare(2, "on")) {
        cmd_expect_words(3);
        syslog_start();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "off")) {
        cmd_expect_words(3);
        syslog_stop();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "show")) {
        cmd_parse_system_syslog_show();
    }
}

void cmd_parse_system_syslog_server(void) {
    cmd_expect_words(4);

    if (parse_ip(cmd_words_b[3]) == 0)
        return;

    // The port is frozen into the connection by uip_udp_new(), so
    // changing it has to tear the connection down and build a new one
    uint8_t was_enabled = syslog_state.enabled;
    if (was_enabled)
        syslog_stop();

    memcpy(syslog_state.server_ip, ip, 4);

    if (was_enabled)
        syslog_start();
    cmd_status = CMD_OK;
}

// system syslog port blah
void cmd_parse_system_syslog_port(void) {
    cmd_expect_words(4);

    if (!atoi_short_word(cmd_words_b[3]) || !atoi_results_short)
        return;

    // The port is frozen into the connection by uip_udp_new(), so
    // changing it has to tear the connection down and build a new one
    uint8_t syslog_port_was_on = syslog_state.enabled;
    if (syslog_port_was_on)
        syslog_stop();

    syslog_state.server_port = atoi_results_short;
    if (syslog_port_was_on)
        syslog_start();
    cmd_status = CMD_OK;
}

// system syslog show
void cmd_parse_system_syslog_show(void) {
    cmd_expect_words(3);
    print_string("Current syslog status: ");
    if (syslog_state.enabled) {
        print_string("enabled, sending to ");
        print_ip(syslog_state.server_ip);
        write_char(':'); itoa_short(syslog_state.server_port);
        write_char('\n');
    } else {
        print_string("disabled\n");
    }
    cmd_status = CMD_OK;
}

// system version
void cmd_parse_system_version(void) {
    cmd_expect_words(2);
    print_sw_version();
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