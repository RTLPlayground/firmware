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
    __xdata uint8_t phy_id, dev_id, hex_size;
    __xdata uint16_t reg;

    if (cmd_words_len != 5)
        return;

    if (!atoi_byte_word(cmd_words_b[2]))
        return;
    phy_id = atoi_results_u8;


    if (!atoi_byte_word(cmd_words_b[3]))
        return;
    dev_id = atoi_results_u8;

    hex_size = atoi_hex(cmd_words_b[4]);
    if (hex_size == 0 || hex_size > 2)
        return;

    reg = hexvalue[0];
    if (hex_size == 2) {
        reg <<= 8;
        reg |= hexvalue[1];
    }

    print_string("PHYGET: ");
    itoa(phy_id);
    print_string(":");
    itoa(dev_id);
    print_string(".");
    print_short(reg);
    print_string(": VAL: ");

    phy_read(phy_id, dev_id, reg);
    print_phy_data();
    write_char('\n');
    cmd_status = CMD_OK;
}

void cmd_parse_debug_physet(void) {
    __xdata uint8_t phy_id, dev_id, hex_size;
    __xdata uint16_t reg, val;

    if (cmd_words_len != 6)
        return;

    if (!atoi_byte_word(cmd_words_b[2]))
        return;

    phy_id = atoi_results_u8;

    if (!atoi_byte_word(cmd_words_b[3]))
        return;

    dev_id = atoi_results_u8;

    hex_size = atoi_hex(cmd_words_b[4]);
    if (hex_size == 0 || hex_size > 2)
        return;

    reg = hexvalue[0];
    if (hex_size == 2) {
        reg <<= 8;
        reg |= hexvalue[1];
    }

    hex_size = atoi_hex(cmd_words_b[5]);
    if (hex_size == 0 || hex_size > 2)
        return;

    val = hexvalue[0];
    if (hex_size == 2) {
        val <<= 8;
        val |= hexvalue[1];
    }

    print_string("PHYSET: ");
    itoa(phy_id);
    print_string(":");
    itoa(dev_id);
    print_string(".");
    print_short(reg);
    print_string(": VAL: ");

    phy_write(phy_id, dev_id, reg, val);

    print_short(val);
    write_char('\n');
    cmd_status = CMD_OK;
}

void cmd_parse_debug_regget(void) {
    if (cmd_words_len != 3)
        return;

    uint8_t hex_size = atoi_hex(cmd_words_b[2]);

    if (hex_size == 0 || hex_size > 2)
        return;

    uint16_t reg = hexvalue[0];
    if (hex_size == 2) {
        reg <<= 8;
        reg |= hexvalue[1];
    }

    print_string("REGGET: ");
    print_short(reg);
    print_string(": VAL: ");

    reg_read_m(reg);
    print_sfr_data();
    write_char('\n');
    cmd_status = CMD_OK;
}

void cmd_parse_debug_regset(void) {
    if (cmd_words_len != 4)
        return;

    uint8_t hex_size = atoi_hex(cmd_words_b[2]);
    if (hex_size == 0 || hex_size > 2)
        return;

    uint16_t reg = hexvalue[0];
    if (hex_size == 2) {
        reg <<= 8;
        reg |= hexvalue[1];
    }

    hex_size = atoi_hex(cmd_words_b[3]);
    if (hex_size == 0 || hex_size > 4)
        return;

    // zero sfr memory data
    sfr_set_zero();

    // copy data over sfr memory
    uint8_t offset = 4 - hex_size;
    while(hex_size) {
        hex_size -= 1;
        sfr_data[offset + hex_size] = hexvalue[hex_size];
    }
    print_string("REGSET: ");
    print_short(reg);

    reg_write_m(reg);

    print_string(": VAL: ");
    print_sfr_data();
    write_char('\n');
    cmd_status = CMD_OK;
}

void cmd_parse_debug_rnd(void) {
    // In order to get a new random numner, this bit has to be set each time!
    reg_bit_set(RTL837X_RLDP_RLPP, RLDP_RND_EN);
    reg_read_m(RTL837X_RAND_NUM1);
    print_byte(sfr_data[2]);
    print_byte(sfr_data[3]);
    reg_read_m(RTL837X_RAND_NUM0);
    print_byte(sfr_data[0]);
    print_byte(sfr_data[1]);
    print_byte(sfr_data[2]);
    print_byte(sfr_data[3]);
    write_char('\n');
    cmd_status = CMD_OK;
}

void cmd_parse_debug_sds(void) {
    print_reg(RTL837X_REG_SDS_MODES);
    write_char('\n');
    cmd_status = CMD_OK;
}

void cmd_parse_debug_sdsget(void) {
    __xdata uint8_t sds_id, page, reg, hex_size;

	if (cmd_words_len != 5)
		return;

	if (!atoi_byte_word(cmd_words_b[2]))
		return;

	sds_id = atoi_results_u8;

	hex_size = atoi_hex(cmd_words_b[3]);
	if (hex_size != 1)
		return;
	page = hexvalue[0];

	hex_size = atoi_hex(cmd_words_b[4]);
	if (hex_size != 1)
		return;
	reg = hexvalue[0];

	print_string("SDSGET: ");
	itoa(sds_id);
	print_string(":0x");
	print_byte(page);
	print_string(":0x");
	print_byte(reg);
	print_string(": VAL: ");

	sds_read(sds_id, page, reg);
	print_phy_data();
	write_char('\n');
	cmd_status = CMD_OK;
}

void cmd_parse_debug_sdsset(void) {
    __xdata uint8_t sds_id, page, reg, hex_size;
    __xdata uint16_t val;

    if (cmd_words_len != 6)
        return;

    if (!atoi_byte_word(cmd_words_b[2]))
        return;

    sds_id = atoi_results_u8;

    hex_size = atoi_hex(cmd_words_b[3]);
    if (hex_size != 1)
        return;

    page = hexvalue[0];

    hex_size = atoi_hex(cmd_words_b[4]);
    if (hex_size != 1)
        return;
    reg = hexvalue[0];

    hex_size = atoi_hex(cmd_words_b[5]);
    if (hex_size == 0 || hex_size > 2)
        return;

    val = hexvalue[0];
    if (hex_size == 2) {
        val <<= 8;
        val |= hexvalue[1];
    }

    print_string("SDSSET: ");
    itoa(sds_id);
    print_string(":0x");
    print_byte(page);
    print_string(":0x");
    print_byte(reg);
    print_string(": VAL: ");

    sds_write_v(sds_id, page, reg, val);

    print_short(val);
    write_char('\n');
    cmd_status = CMD_OK;
}
