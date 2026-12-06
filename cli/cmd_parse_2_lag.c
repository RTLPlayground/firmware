#include "cmd_parse_2_lag.h"
#include "cmd_parse_2_stp.h"
#pragma codeseg BANK2
#pragma constseg BANK2

void cmd_parse_lag_NUMBER_show(void) {
    __xdata uint16_t members = 0;
    uint8_t lagnum = atoi_results_u8 - 1;
    print_string("LAG status:\n");
    members = port_lag_members_get(lagnum);
    if (!members) {
        print_string(" disabled\n");
    } else {
        print_string(" member ports: ");
        for (uint8_t j = 0; j < 10; j++) {  //ROB TODO make this machine dependent
            if (members & 1) {
                print_phys_port(j);
                write_char(' ');
            }
            members >>= 1;
        }
        print_string(" (hash: 0x");
        reg_read_m(RTL837X_TRK_HASH_CTRL_BASE + (lagnum << 2));
        print_byte(sfr_data[3]);
        print_string(")\n");
    }
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER(void) {

    if (cmd_compare(2, "show")) {
        cmd_parse_lag_NUMBER_show();
    } else if (cmd_compare(2, "static")) {
        cmd_parse_lag_NUMBER_ports(0);
    } else if (cmd_compare(2, "lacp")) {
        cmd_parse_lag_NUMBER_ports(1);
    } else if (cmd_compare(2, "hash")) {
        cmd_parse_lag_NUMBER_laghash();
    } else if (cmd_compare( 2, "stp")) {
        cmd_parse_lag_NUMBER_stp();
    } else if (cmd_compare( 2, "stp-cost")) {
        cmd_parse_lag_NUMBER_stp_cost();
    } else if (cmd_compare( 2, "stp-edge")) {
        cmd_parse_lag_NUMBER_stp_edge();
    } else if (cmd_compare( 2, "stp-p2p")) {
        cmd_parse_lag_NUMBER_stp_p2p();
    } else if (cmd_compare( 2, "stp-priority")) {
        cmd_parse_lag_NUMBER_stp_priority();
    } else if (cmd_compare( 2, "stp-guard")) {
        cmd_parse_lag_NUMBER_stp_guard();
    } else if (cmd_compare( 2, "stp-filter")) {
        cmd_parse_lag_NUMBER_stp_filter();
    } else if (cmd_compare(2, "remove")) {
        cmd_parse_lag_NUMBER_remove();
    }
}

// lag 1 static 1 2 4
// lag 1 lacp 1 2
void cmd_parse_lag_NUMBER_ports(uint8_t useLACP) {
    if (cmd_words_len < 4)
        return;

    __xdata uint16_t members = 0;
    uint8_t lagnum = atoi_results_u8 - 1;
    uint8_t w = 3;

    while (w < cmd_words_len) {
        if (cmd_arg_port_separator(cmd_words_b[w++]) == 0)
            return;

        members |= ((uint16_t)1) << atoi_results_u8;
    }
    if (useLACP) {
        lacp_lag_set(lagnum, members);
    } else {
        lacp_lag_set(lagnum, 0);
        port_lag_members_set(lagnum, members);
    }
    cmd_status = CMD_OK;
}

// lag 1 hash spa
void cmd_parse_lag_NUMBER_laghash(void) {
    if (cmd_words_len < 4)
        return;

    uint8_t lagnum = atoi_results_u8 - 1;

    uint8_t hash = 0;
    uint8_t w = 3;
    while (w < cmd_words_len) {
        if (cmd_compare(w, "spa"))
            hash |= LAG_HASH_SOURCE_PORT_NUMBER;
        else if (cmd_compare(w, "smac"))
            hash |= LAG_HASH_L2_SMAC;
        else if (cmd_compare(w, "dmac"))
            hash |= LAG_HASH_L2_DMAC;
        else if (cmd_compare(w, "sip"))
            hash |= LAG_HASH_L3_SIP;
        else if (cmd_compare(w, "dip"))
            hash |= LAG_HASH_L3_DIP;
        else if (cmd_compare(w, "sport"))
            hash |= LAG_HASH_L4_SPORT;
        else if (cmd_compare(w, "dport"))
            hash |= LAG_HASH_L4_DPORT;
        else {
            return;
        }
        w++;
    }
    port_lag_hash_set(lagnum, hash);
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER_stp(void) {
    if (cmd_words_len < 4)
        return;
    parse_and_set_stp_state(STP_LAG_BASE - 1 + atoi_results_u8);
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER_stp_edge(void) {
    if (cmd_words_len < 4)
        return;
    parse_and_set_stp_edge(STP_LAG_BASE - 1 + atoi_results_u8);
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER_stp_cost(void) {
    if (cmd_words_len < 4)
        return;
    parse_and_set_stp_port_cost(STP_LAG_BASE - 1 + atoi_results_u8);
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER_stp_p2p(void) {
    if (cmd_words_len < 4)
        return;
    parse_and_set_stp_p2p(STP_LAG_BASE - 1 + atoi_results_u8);
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER_stp_priority(void) {
    if (cmd_words_len < 4)
        return;
    parse_and_set_stp_priority(STP_LAG_BASE - 1 + atoi_results_u8);
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER_stp_guard(void) {
    if (cmd_words_len < 4)
        return;
    parse_and_set_stp_guard(STP_LAG_BASE - 1 + atoi_results_u8);
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER_stp_filter(void) {
    if (cmd_words_len < 4)
        return;
    parse_and_set_stp_filter(STP_LAG_BASE - 1 + atoi_results_u8);
    cmd_status = CMD_OK;
}

void cmd_parse_lag_NUMBER_remove(void) {
    uint8_t lagnum = atoi_results_u8 - 1;

    lacp_lag_set(lagnum, 0);
    port_lag_members_set(lagnum, 0);
    cmd_status = CMD_OK;
}