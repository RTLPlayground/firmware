#include "cmd_parse_2_lag.h"
#include "cmd_parse_2_stp.h"
#pragma codeseg BANK2
#pragma constseg BANK2

static void cmd_parse_lag_NUMBER_static(void) { cmd_parse_lag_NUMBER_ports(0); }
static void cmd_parse_lag_NUMBER_lacp(void)   { cmd_parse_lag_NUMBER_ports(1); }

// lag <n> <keyword> ...
#define LAG_CMDS(X) \
    X("show",         cmd_parse_lag_NUMBER_show) \
    X("static",       cmd_parse_lag_NUMBER_static) \
    X("lacp",         cmd_parse_lag_NUMBER_lacp) \
    X("hash",         cmd_parse_lag_NUMBER_laghash) \
    X("stp",          cmd_parse_lag_NUMBER_stp) \
    X("stp-cost",     cmd_parse_lag_NUMBER_stp_cost) \
    X("stp-edge",     cmd_parse_lag_NUMBER_stp_edge) \
    X("stp-p2p",      cmd_parse_lag_NUMBER_stp_p2p) \
    X("stp-priority", cmd_parse_lag_NUMBER_stp_priority) \
    X("stp-guard",    cmd_parse_lag_NUMBER_stp_guard) \
    X("stp-filter",   cmd_parse_lag_NUMBER_stp_filter) \
    X("remove",       cmd_parse_lag_NUMBER_remove)
CMD_PARSER_TABLE(lag_cmds, LAG_CMDS);

void cmd_parse_lag_NUMBER(void) {
    cmd_execute(2, lag_cmds);
}

// lag 1 show
void cmd_parse_lag_NUMBER_show(void) {
    cmd_expect_words(3);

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

// lag 1 static 1 2 4
// lag 1 lacp 1 2
void cmd_parse_lag_NUMBER_ports(uint8_t useLACP) {
    cmd_at_least_words(4);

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
    cmd_at_least_words(4);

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
    cmd_expect_words(4);
    parse_and_set_stp_state(STP_LAG_BASE - 1 + atoi_results_u8);
}

void cmd_parse_lag_NUMBER_stp_edge(void) {
    cmd_expect_words(4);
    parse_and_set_stp_edge(STP_LAG_BASE - 1 + atoi_results_u8);
}

void cmd_parse_lag_NUMBER_stp_cost(void) {
    cmd_expect_words(4);
    parse_and_set_stp_port_cost(STP_LAG_BASE - 1 + atoi_results_u8);
}

void cmd_parse_lag_NUMBER_stp_p2p(void) {
    cmd_expect_words(4);
    parse_and_set_stp_p2p(STP_LAG_BASE - 1 + atoi_results_u8);
}

void cmd_parse_lag_NUMBER_stp_priority(void) {
    cmd_expect_words(4);
    parse_and_set_stp_priority(STP_LAG_BASE - 1 + atoi_results_u8);
}

void cmd_parse_lag_NUMBER_stp_guard(void) {
    cmd_expect_words(4);
    parse_and_set_stp_guard(STP_LAG_BASE - 1 + atoi_results_u8);
}

void cmd_parse_lag_NUMBER_stp_filter(void) {
    cmd_expect_words(4);
    parse_and_set_stp_filter(STP_LAG_BASE - 1 + atoi_results_u8);
}

// lag 1 remove
void cmd_parse_lag_NUMBER_remove(void) {
    cmd_expect_words(3);
    uint8_t lagnum = atoi_results_u8 - 1;

    lacp_lag_set(lagnum, 0);
    port_lag_members_set(lagnum, 0);
    cmd_status = CMD_OK;
}