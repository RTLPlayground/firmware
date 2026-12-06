#include "cmd_parse_2_feature.h"

#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata bool stp_enabled;
extern __xdata bool lldp_enabled;

void cmd_parse_feature_lldp(void) {
    if (cmd_words_len < 3)
        return;

    if (cmd_compare(2, "on")) {
        lldp_enabled = 1;
        trap_rma_set(RTL837X_RMA0E_CONF, RTL837X_RMA_ACT_TRAP);
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "off")) {
        if (lldp_enabled)
            lldp_shutdown(lldp_logical_port_status);
        lldp_enabled = 0;
        trap_rma_set(RTL837X_RMA0E_CONF, RTL837X_RMA_ACT_FORWARD);
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "show")) {
        if (lldp_enabled) {
            print_string("LLDP: enabled\n");
        } else {
            print_string("LLDP: disabled\n");
        }
        cmd_status = CMD_OK;
    }
}
void cmd_parse_feature_igmp(void) {
    if (cmd_words_len < 3)
        return;

    if (cmd_compare(2, "on")) {
        igmp_enable();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "off")) {
        igmp_setup();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "show")) {
        igmp_show();
        cmd_status = CMD_OK;
    }
}

void cmd_parse_feature_stp(void) {
    if (cmd_words_len < 3)
        return;

    if (cmd_compare(2, "on")) {
        stp_enabled = 1;
        stp_setup();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "off")) {
        stp_off();
        stp_enabled = 0;
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "show")) {
        stp_status();
        cmd_status = CMD_OK;
    }
}
