#include "cmd_parse_2_debug.h"

#pragma codeseg BANK2
#pragma constseg BANK2

// debug dns lookup blah.com
void cmd_parse_debug_dns(void) {
    if (cmd_words_len < 4)
        return;

    if (cmd_compare(2, "lookup")) {
        __xdata uint8_t *s;
        uint8_t n;

        if (dns_state.status == DNS_PENDING) {
            print_string("DNS: a lookup is already running\n");
            return;
        }
        s = &cmd_buffer[cmd_words_b[3]];
        for (n = 0; s[n] && s[n] != ' '; n++) {
            if (n == DNS_NAME_LEN - 1)
                return;
            dns_state.name[n] = s[n];
        }
        dns_state.name[n] = 0;
        dns_state.verbose = 1;
        dns_lookup();

        //ROB TODO decide if this should be moved to `show debug dns lookup` or something
        if (dns_state.status == DNS_DONE) {
            print_ip(dns_state.addr);
            write_char('\n');
        }
        cmd_status = CMD_OK;
    }
}

void cmd_parse_debug_leds(void) {
    leds_dump();
    cmd_status = CMD_OK;
}

void cmd_parse_debug_flash(void) {
    if (cmd_words_len < 3)
        return;
    if (cmd_compare(2, "s")) {
        print_string("\nSECURITY REGISTERS\n");
        // The following will only show something else than 0xff if it was programmed for a managed switch
        print_string("Region 1: ");
        flash_region.addr = 0x0001000;
        flash_region.len = 40;
        flash_read_security();
        print_string("\nRegion 2: ");
        flash_region.addr = 0x0002000;
        flash_region.len = 40;
        flash_read_security();
        print_string("\nRegion 3: ");
        flash_region.addr = 0x0003000;
        flash_region.len = 40;
        flash_read_security();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "u")) {
        print_string("\nJEDEC ID\n");
        flash_read_jedecid();
        cmd_status = CMD_OK;
    } else if (cmd_compare(2, "j")) {
        print_string("\nUNIQUE ID (note: only 4 bytes are likely correct here!)\n");
        flash_read_uid();
        cmd_status = CMD_OK;
    }
}

void cmd_parse_debug_gpio(void) {
    for (uint8_t idx = 0; idx < 2; idx++) {
        reg_read(RTL837X_REG_GPIO_00_31_INPUT + (idx * 4));
        print_string("GPIO ");
        write_char(idx + '0');
        write_char(':');
        write_char(' ');

        print_byte(SFR_DATA_24);
        print_byte(SFR_DATA_16);
        print_byte(SFR_DATA_8);
        print_byte(SFR_DATA_0);

        write_char(' ');
        print_byte( gpio_last_value[(idx *4)] ^ SFR_DATA_24);
        gpio_last_value[(idx *4)] = SFR_DATA_24;
        print_byte( gpio_last_value[(idx *4) + 1] ^ SFR_DATA_16);
        gpio_last_value[(idx *4) + 1] = SFR_DATA_16;
        print_byte( gpio_last_value[(idx *4) + 2] ^ SFR_DATA_8);
        gpio_last_value[(idx *4) + 2] = SFR_DATA_8;
        print_byte( gpio_last_value[(idx *4) + 3] ^ SFR_DATA_0);
        gpio_last_value[(idx *4) + 3] = SFR_DATA_0;
        write_char('\n');
    }
    cmd_status = CMD_OK;
}

void cmd_parse_debug_phyget(void) {
    cmd_parse_phyget();
}

void cmd_parse_debug_physet(void) {
    cmd_parse_physet();
}

void cmd_parse_debug_regget(void) {
    cmd_parse_regget();
}

void cmd_parse_debug_regset(void) {
    cmd_parse_regset();
}

void cmd_parse_debug_rnd(void) {
    cmd_parse_rnd();
}

void cmd_parse_debug_sds(void) {
    print_reg(RTL837X_REG_SDS_MODES);
    write_char('\n');
    cmd_status = CMD_OK;
}

void cmd_parse_debug_sdsget(void) {
    cmd_parse_sdsget();
}

void cmd_parse_debug_sdsset(void) {
    cmd_parse_sdsset();
}
