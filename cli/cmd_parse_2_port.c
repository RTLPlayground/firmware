#include "cmd_parse_2_port.h"

#include "cmd_parse_stp.h"
#include "cmd_parse_2_stp.h"
#include "../rtl837x_common.h"
#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata bool lldp_enabled;
extern __code const struct machine machine;

static __code const char * __code const storm_types[STORM_TYPES] = { "bcast", "mcast", "ucast", "umcast" };

// port <port> <keyword> ...
#define PORT_CMDS(X) \
    X("show",            cmd_parse_port_NUMBER_show) \
    X("name",            cmd_parse_port_NUMBER_name) \
    X("cabletest",       cmd_parse_port_NUMBER_cabletest) \
    X("speed",           cmd_parse_port_NUMBER_speed) \
    X("down",            cmd_parse_port_NUMBER_down) \
    X("up",              cmd_parse_port_NUMBER_up) \
    X("mtu",             cmd_parse_port_NUMBER_mtu) \
    X("lldp",            cmd_parse_port_NUMBER_lldp) \
    X("stp",             cmd_parse_port_NUMBER_stp) \
    X("stp-edge",        cmd_parse_port_NUMBER_stp_edge) \
    X("stp-cost",        cmd_parse_port_NUMBER_stp_cost) \
    X("stp-p2p",         cmd_parse_port_NUMBER_stp_p2p) \
    X("stp-priority",    cmd_parse_port_NUMBER_stp_priority) \
    X("stp-guard",       cmd_parse_port_NUMBER_stp_guard) \
    X("stp-filter",      cmd_parse_port_NUMBER_stp_filter) \
    X("pvid",            cmd_parse_port_NUMBER_pvid) \
    X("untagged",        cmd_parse_port_NUMBER_untagged) \
    X("tagged",          cmd_parse_port_NUMBER_tagged) \
    X("remove-untagged", cmd_parse_port_NUMBER_remove_untagged) \
    X("remove-tagged",   cmd_parse_port_NUMBER_remove_tagged) \
    X("isolation",       cmd_parse_port_NUMBER_isolation) \
    X("mirror-from",     cmd_parse_port_NUMBER_mirror_from) \
    X("eee",             cmd_parse_port_NUMBER_eee) \
    X("bw",              cmd_parse_port_NUMBER_bw) \
    X("storm",           cmd_parse_port_NUMBER_storm) \
    X("ingress-filter",  cmd_parse_port_NUMBER_ingress_filter) \
    X("pause",           cmd_parse_port_NUMBER_pause)
CMD_PARSER_TABLE(port_cmds, PORT_CMDS);

void cmd_parse_port_NUMBER(void) {
    if (cmd_words_len < 3)
        return;

    phy_settings.port = atoi_results_u8;

    // ROB TODO add protection into the port command itself for
    // when the port is in a LAG

    cmd_execute(2, port_cmds);
}

// port 1 show
void cmd_parse_port_NUMBER_show(void) {
    cmd_expect_words(3);

    print_string("Name: ");
    print_string_x(port_names[phy_settings.port]);
    if (port_to_sds_usage(phy_settings.port) != SDS_SFP) {
        phy_show(phy_settings.port);
    } else {
        write_char('\n');
    }
    port_media_show(phy_settings.port);

    reg_read_m(RTL8373_REG_MAC_L2_PORT_MAX_LEN + ((uint16_t)phy_settings.port << 8));
    uint16_t mtu = SFR_DATA_U16 & 0x3fff;
    print_string("MTU: ");
    print_short(mtu);
    write_char('\n');

    uint8_t slot = 0xFF;

    if (phy_settings.port == MAC_SDS0)
        slot = 0;
    else if (phy_settings.port == MAC_SDS1)
        slot = 1;

    int8_t sds = port_to_sds(phy_settings.port);
    if (slot < 0xFF && sds > 0 && machine.sds_settings[sds].usage == SDS_SFP) {
        print_string("\nPort ");
        print_phys_port(phy_settings.port);
        if (gpio_pin_test(machine.sds_settings[slot].sds_settings_t.sfp.pin_detect)) {
            print_string(" - empty\n");
        } else if (!sfp_read_block(slot, 11, 2)) {
            print_string(" - I2C read failed on this slot\n");
        } else {
            print_string(" - Rate: "); print_byte(sfp_buf[1]);
            print_string("  Encoding: "); print_byte(sfp_buf[0]);
            write_char('\n');
            if (!sfp_print_info(slot) || !sfp_print_measurements(slot))
                print_string("Warning: I2C read failed on this slot\n");
        }
    }
    cmd_status = CMD_OK;
}

// port 1 name hello
void cmd_parse_port_NUMBER_name(void) {
    cmd_at_least_words(3);

    uint8_t i = 0;
    if (cmd_words_len > 3) {
        while ( (i < PORT_NAME_SIZE-1) && (cmd_buffer[cmd_words_b[3] + i] != NUL) ) {
            port_names[phy_settings.port][i] = name_char(cmd_buffer[cmd_words_b[3] + i]);
            i++;
        }
    }

    port_names[phy_settings.port][i] = NUL;
    print_string("\nName set to: \"");
    print_string_x(port_names[phy_settings.port]);
    print_string("\"\n");
    cmd_status = CMD_OK;
}

// port 1 cabletest [run|show]
void cmd_parse_port_NUMBER_cabletest(void) {
    cmd_expect_words(4);

    if (cmd_compare(3, "run")) {
        cmd_parse_port_NUMBER_cabletest_run();
    } else if (cmd_compare(3, "show")) {
        cmd_parse_port_NUMBER_cabletest_show();
    }
}

void cmd_parse_port_NUMBER_cabletest_show(void) {
    cabletest_show();
    cmd_status = CMD_OK;
}
void cmd_parse_port_NUMBER_cabletest_run(void) {
    cabletest_run(phy_settings.port);
    cmd_status = CMD_OK;
}

void set_phy_speed(void) {
    if (cmd_compare(3, "10m")) {
        phy_settings.speed = PHY_SPEED_10M;
        if (cmd_words_len == 5 && cmd_compare(4, "half"))
            phy_settings.duplex = PHY_DUPLEX_HALF;
        else if (cmd_words_len == 5 && cmd_compare(4, "full"))
            phy_settings.duplex = PHY_DUPLEX_FULL;
        else return;
    } else if (cmd_compare(3, "100m")) {
        phy_settings.speed = PHY_SPEED_100M;
        if (cmd_words_len == 5 && cmd_compare(4, "half"))
            phy_settings.duplex = PHY_DUPLEX_HALF;
        else if (cmd_words_len == 5 && cmd_compare(4, "full"))
            phy_settings.duplex = PHY_DUPLEX_FULL;
        else return;
    } else {
        cmd_expect_words(4);

        if (cmd_compare(3, "10g")) {
            phy_settings.speed = PHY_SPEED_10G;
        } else if (cmd_compare(3, "5g")) {
            phy_settings.speed = PHY_SPEED_5G;
        } else if (cmd_compare(3, "2g5")) {
            phy_settings.speed = PHY_SPEED_2G5;
        } else if (cmd_compare(3, "1g")) {
            phy_settings.speed = PHY_SPEED_1G;
        } else if (cmd_compare(3, "auto")) {
            phy_settings.speed = PHY_SPEED_AUTO;
        } else {
            return;
        }
    }

    phy_set_speed();
    cmd_status = CMD_OK;
}

void set_sfp_speed(int8_t slot) {
    cmd_expect_words(4);
    if (cmd_compare(3, "10g")) {
        sfp_speed[slot] = SFP_SPEED_10G;
    } else if (cmd_compare(3, "2g5")) {
        sfp_speed[slot] = SFP_SPEED_2G5;
    } else if (cmd_compare(3, "1g")) {
        sfp_speed[slot] = SFP_SPEED_1G;
    } else if (cmd_compare(3, "100m")) {
        sfp_speed[slot] = SFP_SPEED_100M;
    } else if (cmd_compare(3, "auto")) {
        sfp_speed[slot] = SFP_SPEED_AUTO;
    } else {
        return;
    }

    sfp_pins_last |= 0x1 << (slot << 2);
    handle_sfp();
    cmd_status = CMD_OK;
}

//port 1 speed <x> <duplex>
void cmd_parse_port_NUMBER_speed(void) {
    cmd_expect_words_range(4,5);

    int8_t sds = port_to_sds(phy_settings.port);
    if (sds < 0 || machine.sds_settings[sds].usage != SDS_SFP) {
        set_phy_speed();
    } else {
        set_sfp_speed(sds);
    }
}

//port 1 down
void cmd_parse_port_NUMBER_down(void) {
    cmd_expect_words(3);
    phy_settings.speed = PHY_OFF;
    phy_set_speed();
    cmd_status = CMD_OK;
}

//port 1 up
void cmd_parse_port_NUMBER_up(void) {
    cmd_expect_words(3);
    phy_settings.speed = PHY_SPEED_AUTO;
    phy_set_speed();
    cmd_status = CMD_OK;
}

//port 1 mtu 1500
void cmd_parse_port_NUMBER_mtu(void) {
    cmd_expect_words(4);

    if (atoi_short_word(cmd_words_b[3]) == 0 || atoi_results_short < 64 || atoi_results_short > 0x3fff)
        return;

    REG_WRITE(RTL8373_REG_MAC_L2_PORT_MAX_LEN + ((uint16_t) phy_settings.port << 8),
        (atoi_results_short >> 10) & 0xf, (atoi_results_short >> 2) & 0xff,
        ((atoi_results_short & 0x3) << 6) | ((atoi_results_short >> 8) & 0x3f),
        atoi_results_short & 0xff
    );
    cmd_status = CMD_OK;
}

//port 1 lldp [permit|block]
void cmd_parse_port_NUMBER_lldp(void) {
    cmd_expect_words(4);

    if (cmd_compare(3, "block")) {
        if (lldp_enabled)
            lldp_shutdown((uint16_t)1 << phy_settings.port);
        lldp_logical_port_status &= ~((uint16_t)1 << phy_settings.port);
        cmd_status = CMD_OK;
    } else if (cmd_compare(3, "permit")) {
        lldp_logical_port_status |= (uint16_t)1 << phy_settings.port;
        cmd_status = CMD_OK;
    }
}

//port 1 stp [on|off|mcheck]
void cmd_parse_port_NUMBER_stp(void) {
    cmd_expect_words(4);

    parse_and_set_stp_state(phy_settings.port);
}

// port 1 stp-edge [on|auto|off]
void cmd_parse_port_NUMBER_stp_edge(void) {
    cmd_expect_words(4);
    parse_and_set_stp_edge(phy_settings.port);
}

// port 1 stp-cost [auto|1234]
void cmd_parse_port_NUMBER_stp_cost(void) {
    cmd_expect_words(4);
    parse_and_set_stp_port_cost(phy_settings.port);
}

// port 1 stp-p2p [on|auto|off]
void cmd_parse_port_NUMBER_stp_p2p(void) {
    cmd_expect_words(4);
    parse_and_set_stp_p2p(phy_settings.port);
}

// port 1 stp-priority 1234
void cmd_parse_port_NUMBER_stp_priority(void) {
    cmd_expect_words(4);
    parse_and_set_stp_priority(phy_settings.port);
}

// port 1 stp-guard [bpdu|root|none]
void cmd_parse_port_NUMBER_stp_guard(void) {
    cmd_expect_words(4);
    parse_and_set_stp_guard(phy_settings.port);
}

// port 1 stp-filter [on|off]
void cmd_parse_port_NUMBER_stp_filter(void) {
    cmd_expect_words(4);
    parse_and_set_stp_filter(phy_settings.port);
}

// port 1 pvid 4
// this permits setting to pvid 0 to drop all untagged
void cmd_parse_port_NUMBER_pvid(void) {
    cmd_expect_words(4);
    if (atoi_short_word(cmd_words_b[3]) == 0 || atoi_results_short > 4094)
        return;

    port_pvid_set(phy_settings.port, atoi_results_short);
    cmd_status = CMD_OK;
}

// port 1 untagged 3
void cmd_parse_port_NUMBER_untagged(void) {
    cmd_expect_words(4);

    if (atoi_short_word(cmd_words_b[3]) == 0)
        return;

    if (atoi_results_short > 4094 || atoi_results_short == 0)
        return;

    vlan_port_change(atoi_results_short, phy_settings.port, 1, 0);
    cmd_status = CMD_OK;
}

// port 1 remove-tagged 4
void cmd_parse_port_NUMBER_tagged(void) {
    cmd_expect_words(4);

    if (atoi_short_word(cmd_words_b[3]) == 0)
        return;

    if (atoi_results_short > 4094 || atoi_results_short == 0)
        return;

    vlan_port_change(atoi_results_short, phy_settings.port, 1, 1);
    cmd_status = CMD_OK;
}

// port 1 untagged 3
void cmd_parse_port_NUMBER_remove_untagged(void) {
    cmd_expect_words(4);

    if (atoi_short_word(cmd_words_b[3]) == 0)
        return;

    if (atoi_results_short > 4094 || atoi_results_short == 0)
        return;

    vlan_port_change(atoi_results_short, phy_settings.port, 0, 0);
    cmd_status = CMD_OK;
}

// port 1 remove-tagged 4
void cmd_parse_port_NUMBER_remove_tagged(void) {
    cmd_expect_words(4);

    if (atoi_short_word(cmd_words_b[3]) == 0)
        return;

    if (atoi_results_short > 4094 || atoi_results_short == 0)
        return;

    vlan_port_change(atoi_results_short, phy_settings.port, 0, 1);
    cmd_status = CMD_OK;
}

// port 9 isolation limit-to
void cmd_parse_port_NUMBER_isolation(void) {
    cmd_at_least_words(4);

    if (cmd_compare(3, "show")) {
        cmd_parse_port_NUMBER_isolation_show();
    } else if (cmd_compare(3, "off")) {
        cmd_parse_port_NUMBER_isolation_off();
    } else if (cmd_compare(3, "limit-to")) {
        cmd_parse_port_NUMBER_isolation_limit_to();
    }
}

// port 1 isolation show
void cmd_parse_port_NUMBER_isolation_show(void) {
    cmd_expect_words(4);
    print_string("\nIsolation: ");
    uint16_t members = port_isolation_get(phy_settings.port);
    for (uint8_t i = 0; i < 10; i++) {
        if (members & 1) {
            print_phys_port(i);
            write_char(' ');
        }
        members >>= 1;
    }
    cmd_status = CMD_OK;
}
// port 1 isolation off
void cmd_parse_port_NUMBER_isolation_off(void) {
    cmd_expect_words(4);
    uint16_t members = 0;
    for (uint8_t i = MACHINE_MIN_PORT; i <= MACHINE_MAX_PORT; i++)
        members |= ((uint16_t)1) << i;
    members |= PMASK_CPU;
    port_isolate(phy_settings.port, members);
    cmd_status = CMD_OK;
}

// port 1 isolation limit-to 2 3 4
void cmd_parse_port_NUMBER_isolation_limit_to(void) {
    cmd_at_least_words(5);

    uint16_t members = 0;
    uint8_t w = 4;
    while (w < cmd_words_len) {
        if (cmd_arg_port_cpu_separator(cmd_words_b[w++]) == 0)
            return;
        members |= ((uint16_t)1) << atoi_results_u8;
    }

    port_isolate(phy_settings.port, members);
    cmd_status = CMD_OK;
}

// port x mirror-from [none|show]
// port x mirror-from ports 2 3 4 5]
void cmd_parse_port_NUMBER_mirror_from(void) {
    cmd_at_least_words(4);

    if (cmd_compare(3, "show")) {
        cmd_parse_port_NUMBER_mirror_from_show();
    } else if (cmd_compare(3, "ports")) {
        cmd_parse_port_NUMBER_mirror_from_ports();
    } else if (cmd_compare(3, "none")) {
        cmd_parse_port_NUMBER_mirror_from_none();
    }
}

// port 1 mirror-from none
void cmd_parse_port_NUMBER_mirror_from_none(void) {
    cmd_expect_words(4);
    port_mirror_del();
    cmd_status = CMD_OK;
}

// port 1 mirror-from show
void cmd_parse_port_NUMBER_mirror_from_show(void) {
    cmd_expect_words(4);
    reg_read_m(RTL837x_MIRROR_CTRL);
    uint8_t mPort = sfr_data[3];
    if (mPort & 1) {
        print_string("Enabled: ");
    } else {
        print_string("NOT Enabled: ");
    }
    print_string("Mirroring port: ");
    print_phys_port(mPort >> 1);
    reg_read_m(RTL837x_MIRROR_CONF);
    uint16_t m = sfr_data[0];
    m = (m << 8) | sfr_data[1];
    print_string(", Port mask RX: ");
    print_short(m);
    m = sfr_data[2];
    m = (m << 8) | sfr_data[3];
    print_string(", Port mask TX: ");
    print_short(m);
    write_char('\n');
    cmd_status = CMD_OK;
}

// port x mirror-from ports 3 4 5
void cmd_parse_port_NUMBER_mirror_from_ports(void) {
    cmd_at_least_words(5);

    uint8_t w = 4;
    __xdata uint16_t rx_pmask = 0;
    __xdata uint16_t tx_pmask = 0;

    while (w < cmd_words_len) {
        uint8_t idx = cmd_words_b[w++];
        uint8_t ret = cmd_arg_port(idx);
        if (ret == 0)
            return;

        idx += ret;

        ret = cmd_buffer[idx];
        if (ret == 't' || ret == 'r')
            idx++;
        if (!cmd_is_space_or_nul(idx))
            return;
        uint16_t pmask = ((uint16_t)1) << atoi_results_u8;
        if (ret != 't')
            rx_pmask |= pmask;
        if (ret != 'r')
            tx_pmask |= pmask;
    }
    port_mirror_set(phy_settings.port, rx_pmask, tx_pmask);
    cmd_status = CMD_OK;
}

// port 1 eee [show|disable|speed]
void cmd_parse_port_NUMBER_eee(void) {
    cmd_at_least_words(4);

    if (cmd_compare(3, "show")) {
        cmd_expect_words(4);
        port_eee_status(phy_settings.port);
    } else if (cmd_compare(3, "disable")) {
        cmd_expect_words(4);
        port_eee_disable(phy_settings.port);
    } else if (cmd_compare(3, "speed")) {
        cmd_parse_port_NUMBER_eee_speed();
    }
}

void cmd_parse_port_NUMBER_eee_speed(void) {
    cmd_expect_words(5);

    __xdata uint8_t speed;

    if (cmd_compare(4, "100m"))
        speed = EEE_100;
    else if (cmd_compare(4, "1g"))
        speed = EEE_1000;
    else if (cmd_compare(4, "2g5"))
        speed = EEE_2G5;
    else
        return;

    /*
     // ROBTODO check on the necessity of this, can be just refuse to eee if it's SDS_EPHY?

    if (port_to_sds_usage(port) == SDS_EPHY) {
		uint8_t sds = port_to_sds(port);
		uint8_t phy_type = machine.sds_settings[sds].sds_settings_t.ephy.type;
		switch (get_phy_max_speed(phy_type)) {
			case PHY_SPEED_10G:
				speed = EEE_10G;
				break;
			default:
				break;
		}
	}*/

    port_eee_enable(phy_settings.port, speed);
}

// port 1 bw [in|out|show]
void cmd_parse_port_NUMBER_bw(void) {
    cmd_at_least_words(4);

    if (cmd_compare(3, "in")) {
        cmd_parse_port_NUMBER_bw_in();
    } else if (cmd_compare(3, "out")) {
        cmd_parse_port_NUMBER_bw_out();
    }
}

uint8_t cmd_parse_port_NUMBER_bw_in_fc_HEX(__xdata uint32_t *bw) {
    uint8_t hex_size = atoi_hex(cmd_words_b[5]);
    if (hex_size == 0 || hex_size > 4)
        return 0;

    *bw = 0;

    uint8_t i = 0;
    do {
        hex_size--;
        *(((uint8_t *)bw) + hex_size) = hexvalue[i++];
    } while (hex_size);

    if (*bw < 16)
        return 0;

    return 1;
}

// port 1 bw in fc ffff
void cmd_parse_port_NUMBER_bw_in_drop(void) {
    cmd_expect_words(6);

    __xdata uint32_t bw = 0;

    if (!cmd_parse_port_NUMBER_bw_in_fc_HEX(&bw))
        return;

    bandwidth_ingress_drop(phy_settings.port);
    bandwidth_ingress_set(phy_settings.port, bw);
    cmd_status = CMD_OK;
}

// port 1 bw in fc ffff
void cmd_parse_port_NUMBER_bw_in_fc(void) {
    cmd_expect_words(6);

    __xdata uint32_t bw = 0;

    if (!cmd_parse_port_NUMBER_bw_in_fc_HEX(&bw))
        return;

    bandwidth_ingress_fc(phy_settings.port);
    bandwidth_ingress_set(phy_settings.port, bw);
    cmd_status = CMD_OK;
}

// port 1 bw in [drop|fc|off] <hex>
void cmd_parse_port_NUMBER_bw_in(void) {
    cmd_at_least_words(5);

    if (cmd_compare(4, "off")) {
        cmd_expect_words(5);
        bandwidth_ingress_disable(phy_settings.port);
        cmd_status = CMD_OK;
    } else if (cmd_compare(4, "fc")) {
        cmd_parse_port_NUMBER_bw_in_fc();
    } else if (cmd_compare(4, "drop")) {
        cmd_parse_port_NUMBER_bw_in_drop();
    }
}

//port 1 bw out [off|limit] <hex>
void cmd_parse_port_NUMBER_bw_out(void) {
    cmd_at_least_words(5);

    if (cmd_compare(4, "off")) {
        cmd_expect_words(5);
        bandwidth_egress_disable(phy_settings.port);
        cmd_status = CMD_OK;
    } else if (cmd_compare(4, "limit")) {
        cmd_parse_port_NUMBER_bw_out_limit();
    }
}

// port 1 bw out limit ffff
void cmd_parse_port_NUMBER_bw_out_limit(void) {
    cmd_expect_words(6);

    __xdata uint32_t bw = 0;
    uint8_t hex_size = atoi_hex(cmd_words_b[5]);
    if (hex_size == 0 || hex_size > 4)
        return;

    uint8_t i = 0;
    do {
        hex_size--;
        *(((uint8_t *) &bw) + hex_size) = hexvalue[i++];
    } while (hex_size);

    if (bw < 16)
        return;

    bandwidth_egress_set(phy_settings.port, bw);
    cmd_status = CMD_OK;
}

// port 1 bw-storm [bcast|mcast|ucast|umcast] <val> [pps|kbps]
void cmd_parse_port_NUMBER_storm(void) {
    cmd_expect_words(6);

    uint8_t type = 0, d;
    __xdata uint32_t rate;
    __xdata uint8_t *p;

    while (!cmd_compare(3, storm_types[type])) {
        if (++type == STORM_TYPES)
            return;
    }

    rate = 0;
    p = &cmd_buffer[cmd_words_b[4]];
    do {
        d = *p++ - '0';
        if (d > 9 || rate > 99999999)
            return;
        rate = (rate << 3) + (rate << 1) + d;
    } while (*p != ' ' && *p != NUL);

    if (cmd_compare(5, "pps")) {
        if (!rate || rate > 0xfffff)
            return;
        storm_set(phy_settings.port, type, rate, 1);
    } else if (cmd_compare(5, "kbps")) {
        if (!rate || rate > 10000000)
            return;
        storm_set(phy_settings.port, type, rate, 0);
    } else
        return;
    cmd_status = CMD_OK;
}

// port 1 ingress-filter x
void cmd_parse_port_NUMBER_ingress_filter(void) {
    cmd_expect_words(4);

    __xdata vlan_ingress_mode_t mode = VLAN_INVALID;

    if (cmd_compare(3, "untagged")) {
        mode = VLAN_UNTAGGED;
    } else if (cmd_compare(3, "tagged")) {
        mode = VLAN_TAGGED;
    } else if (cmd_compare(3, "none")) {
        mode = VLAN_ALL;
    } else
        return;

    if (!port_ingress_filter(phy_settings.port, mode))
        return;

    cmd_status = CMD_OK;
}

// port 1 pause [tx-only|tx-only|auto|off]
void cmd_parse_port_NUMBER_pause(void) {
    cmd_expect_words(4);
    // NOT IMPLEMENTED YET
    return;
}

bool sfp_print_measurements(uint8_t sfp) {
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
