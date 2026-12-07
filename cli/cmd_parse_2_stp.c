#include "cmd_parse_2_stp.h"
#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata uint32_t stp_cli_cost;

// [port|lag] 1 stp-cost [auto|99999]
void parse_and_set_stp_port_cost(uint8_t port) {
    //raw 802.1D value, 0..200000000; auto = auto (speed-based)
    stp_cli_cost = 0;
    {
        if (cmd_compare(3, "auto") == 0) {
            __xdata uint8_t *cp = &cmd_buffer[cmd_words_b[3]];
            uint8_t digits = 0;
            if (*cp < '0' || *cp > '9')
                return;
            while (*cp >= '0' && *cp <= '9') {
                if (++digits > 9)
                    return;
                stp_cli_cost = stp_cli_cost * 10 + (*cp - '0');
                cp++;
            }
            if (*cp != ' ' && *cp != NUL)   // Junk on the end of a number
                return;
            if (stp_cli_cost == 0)
                return;
        }
    }
    if (stp_cli_cost > 200000000UL)
        return;

    stp_pcost[port] = stp_cli_cost;
    cmd_status = CMD_OK;
}

// [port|lag] 1 stp [on|off|mcheck]
void parse_and_set_stp_state(uint8_t port) {
    if (cmd_compare(3, "on")) {
        stp_pflags[port] |= STP_PF_ENABLED;
        stp_pflags[port] &= ~STP_PF_TRIPPED;
        if (stp_enabled) {	/* (re)join: listen first */
            stp_port_admin(port);
        }
    } else if (cmd_compare(3, "off")) {
        stp_pflags[port] &= ~STP_PF_ENABLED;
        if (stp_enabled)
            stp_port_admin(port);	/* plain forwarding */
    } else if (cmd_compare(3, "mcheck")) {
        if (stp_enabled)
            stp_port_mcheck(port);
    } else {
        return;
    }
    cmd_status = CMD_OK;
}

// [port|lag] 1 stp-edge [on|auto|off]
void parse_and_set_stp_edge(uint8_t port) {
    if (!cmd_compare(3, "on") && !cmd_compare(3, "auto") && !cmd_compare(3, "off"))
        return;

    /* Also drop the *operational* edge flag: it is what exempts the
     * port from topology changes and lets it skip the listen period,
     * so leaving it set would keep the old behaviour until the next
     * "stp off"/"stp on". An admin edge is operational immediately. */
    stp_pflags[port] &= ~(STP_PF_ADMEDGE | STP_PF_AUTOEDGE | STP_PF_OPEREDGE);

    if (cmd_compare(3, "on"))
        stp_pflags[port] |= STP_PF_ADMEDGE | STP_PF_OPEREDGE;
    else if (cmd_compare(3, "auto"))
        stp_pflags[port] |= STP_PF_AUTOEDGE;
    cmd_status = CMD_OK;
}

// [port|lag] 1 stp-p2p [on|auto|off]
void parse_and_set_stp_p2p(uint8_t port) {
    if (cmd_compare(3, "auto"))
        stp_pp2p[port] = 0;
    else if (cmd_compare(3, "on"))
        stp_pp2p[port] = 1;
    else if (cmd_compare(3, "off"))
        stp_pp2p[port] = 2;
    else
        return;
    cmd_status = CMD_OK;
}

// [port|lag] 1 stp-priority 240
void parse_and_set_stp_priority(uint8_t port) {
    if (!atoi_byte_word(cmd_words_b[3]))
        return;
    if (atoi_results_u8 > 240 || (atoi_results_u8 & 0x0f))
        return;
    stp_pprio[port] = atoi_results_u8;
    cmd_status = CMD_OK;
}

// [port|lag] 1 stp-guard [none|bpdu|root]
void parse_and_set_stp_guard(uint8_t port) {
    if (!cmd_compare(3, "bpdu") && !cmd_compare(3, "root") && !cmd_compare(3, "none"))
        return;

    stp_pflags[port] &= ~(STP_PF_BPDUGUARD | STP_PF_ROOTGUARD);

    if (cmd_compare(3, "bpdu"))
        stp_pflags[port] |= STP_PF_BPDUGUARD;
    else if (cmd_compare(3, "root"))
        stp_pflags[port] |= STP_PF_ROOTGUARD;

    if (stp_pflags[port] & STP_PF_TRIPPED) {
        stp_pflags[port] &= ~STP_PF_TRIPPED;
        stp_port_admin(port);
    }
    cmd_status = CMD_OK;
}

// [port|lag] 1 stp-filter [on|off]
void parse_and_set_stp_filter(uint8_t port) {
    if (cmd_compare(3, "on"))
        stp_pflags[port] |= STP_PF_FILTER;
    else if (cmd_compare(3, "off"))
        stp_pflags[port] &= ~STP_PF_FILTER;
    else
        return;
    cmd_status = CMD_OK;
}