#include "cmd_parse_0_back_compat.h"

#include "cmd_parse_stp.h"
#include "cmd_parse_util.h"

#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata struct dhcp_state dhcp_state;
extern __code const struct machine machine;
extern __xdata struct flash_region_t flash_region;
extern __xdata bool lldp_enabled;
extern __xdata uint16_t management_vlan;
extern __xdata char passwd[21];
extern __xdata uint8_t sfr_data[4];
extern __xdata uint16_t session_timeout;
extern __code const uint8_t * __code const hex;

extern __xdata uint8_t vlan_names[VLAN_NAMES_SIZE];
extern __xdata char port_names[9][PORT_NAME_SIZE];

extern __xdata uint16_t vlan_ptr;

static inline uint8_t isnumber(uint8_t l)
{
	// return (l >= '0' && l <= '9');
	l -= '0';
	return (l <= ('9'-'0'));
}

static inline uint8_t isletter(uint8_t l)
{
	// return (l >= 'a' && l <= 'z') || (l >= 'A' && l <= 'Z');

	// Make it lowercase
	l |= 0x20;
	l -= 'a';
	return (l <= ('z'-'a'));
}

void cmd_parse_netmask__(void)
{
    if (cmd_words_len == 1) {
        print_string("Current netmask: ");
        print_ip(uip_netmask); write_char('\n');
    } else {
        if (parse_ip(cmd_words_b[1]) != 0) {
            uip_ipaddr(&uip_netmask, ip[0], ip[1], ip[2], ip[3]);
            print_string("Setting netmask: ");
            print_ip(ip); write_char('\n');
        } else {
            cmd_error("Invalid IP address\n");
        }
    }
    write_char('\n');
}

void cmd_parse_passwd__(void)
{
    // cmd_words_len can be more then 2 if a SPACE in the password.
    if (cmd_words_len >= 2) {
        uint8_t i = cmd_words_b[1];
        uint8_t c = 0;
        uint8_t j = 0;
        do {
            c = cmd_buffer[i++];
            passwd[j++] = c;
        } while (c != NUL && j < 20);
        passwd[j] = NUL;
        /* Logins made with the old password end here. With one session the next
         * login pushed a leftover one out; with several it would stay valid. */
        session_init();
        return;
    }
    cmd_error("Missing password\n");
}


void cmd_parse_eee__(void)
{
    __xdata int8_t port = -1;
    __xdata uint8_t speed = EEE_2G5;
    __xdata uint8_t speed_word = 0;

    // Check if word 2 is a speed (contains 'g' or 'm') or a port number
    if (cmd_words_len >= 3) {
        uint8_t idx = cmd_words_b[2];
        // Skip digits to check if there's a letter after
        while (isnumber(cmd_buffer[idx]))
            idx++;
        if (cmd_buffer[idx] == 'g' || cmd_buffer[idx] == 'm') {
            // Word 2 is a speed (e.g., "2g5", "100m", "1g")
            speed_word = 2;
        } else if (cmd_is_space_or_nul(idx)) {
            // Word 2 is a port number
            if (cmd_arg_port_separator(cmd_words_b[2]) == 0) {
                cmd_error("Speed word invalid, use: [100m|1g|2g5]\n");
                return;
            }
            port = atoi_results_u8;
            // Check if word 3 is a speed
            if (cmd_words_len >= 4)
                speed_word = 3;
        }
    }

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
    }

    // Parse speed if found
    if (speed_word > 0) {
        if (cmd_compare(speed_word, "100m"))
            speed = EEE_100;
        else if (cmd_compare(speed_word, "1g"))
            speed = EEE_1000;
        else if (cmd_compare(speed_word, "2g5"))
            speed = EEE_2G5;
        else
        {
            cmd_error("Speed word invalid, use: [100m|1g|2g5]\n");
            return;
        }
    }
    if (cmd_compare(1, "on")) {
        if (port >= 0)
            port_eee_enable(port, speed);
        else
            port_eee_enable_all(speed);
    } else if (cmd_compare(1, "off")) {
        if (port >= 0)
            port_eee_disable(port);
        else
            port_eee_disable_all();
    } else if (cmd_compare(1, "status")) {
        if (port >= 0)
            port_eee_status(port);
        else
            port_eee_status_all();
    } else {
        cmd_error("eee [on|off|status] [port] [100m|1g|2g5]\n");
    }
}

void cmd_parse_gw__(void)
{
    if (cmd_words_len == 1) {
        print_string("Current gw: ");
        print_ip(uip_draddr); write_char('\n');
    } else {
        if (parse_ip(cmd_words_b[1]) != 0) {
            uip_ipaddr(&uip_draddr, ip[0], ip[1], ip[2], ip[3]);
            print_string("Setting gw: ");
            print_ip(ip); write_char('\n');
        } else {
            cmd_error("Invalid IP address\n" \
                         "Error: gw <ip-address>\n");
        }
    }
}

void cmd_parse_hostname__(void)
{
    /* "hostname" alone reports the current name; "hostname <text>"
     * sets it, sanitized to JSON-safe printable ASCII. A name with
     * spaces would tokenize into several words - reject it instead
     * of silently keeping the first one. */
    if (cmd_words_len == 1) {
        print_string_x(hostname);
        write_char('\n');
    } else if (cmd_words_len == 2) {
        __xdata uint8_t *hp = &cmd_buffer[cmd_words_b[1]];
        __xdata char *dst = hostname;
        for (uint8_t hn = 0; hn < sizeof(hostname) - 1; hn++) {
            uint8_t c = *hp++;
            if (c == NUL || c == '\r' || c == '\n')
                break;
            *dst++ = name_char(c);
        }
        *dst = NUL;
    } else {
        cmd_error("hostname [name] - the name must not contain spaces\n");
    }
}

void cmd_parse_igmp__(void)
{
    if (cmd_compare(1, "on"))
        igmp_enable();
    else if (cmd_compare(1, "off"))
        igmp_setup();
    else {
        cmd_error("igmp on|off\n");
    }
}

bool vlan_ingress_mode_parse__(char c, __xdata vlan_ingress_mode_t *mode)
{
	switch (c) {
	case 'u':
		*mode = VLAN_UNTAGGED;
		return true;
	case 't':
		*mode = VLAN_TAGGED;
		return true;
	case 'a':
		*mode = VLAN_ALL;
		return true;
	default:
		*mode = VLAN_INVALID;
		return false;
	}
}


void cmd_parse_ingress__(void)
{
	if (cmd_words_len < 2) {
		goto err;
	}
	uint8_t log_port = 0;
	__xdata vlan_ingress_mode_t mode = VLAN_INVALID;
	uint8_t idx = cmd_words_b[1];

	if (vlan_ingress_mode_parse__(cmd_buffer[idx++], &mode)) {
		if (!cmd_is_space_or_nul(idx))
			goto err;
		// Setting mode for all ports at once
		for (log_port = MACHINE_MIN_PORT; log_port <= MACHINE_MAX_PORT; log_port++) {
			if (!port_ingress_filter(log_port, mode)) {
				cmd_error("cannot set the ingress filter for port "); print_phys_port(log_port); write_char('\n');
				return;
			}
		}
		print_string("All ports ingress filter set to: ");
		print_port_ingress_filter_mode(mode); write_char('\n');
	} else {
		for(uint8_t w = 1; w < cmd_words_len; w++) {
			idx = cmd_words_b[w];
			uint8_t ret = cmd_arg_port(idx);
			if (ret != 1) {
				cmd_error("Invalid physical port number\n");
				continue;
			}
			log_port = atoi_results_u8;
			idx += ret;

			if (!vlan_ingress_mode_parse__(cmd_buffer[idx++], &mode) || !cmd_is_space_or_nul(idx)) {
				cmd_error("Invalid ingress mode for port "); print_phys_port(log_port); print_string(" in ingress command\n");
				goto err;
			}
			if (!port_ingress_filter(log_port, mode)) {
				cmd_error("cannot set the ingress filter for port "); print_phys_port(log_port); write_char('\n');
				return;
			}
			print_string("Port "); print_phys_port(log_port);
			print_string(" ingress filter set to: ");
			print_port_ingress_filter_mode(mode); write_char('\n');
		}
	}
	return;
err:
	cmd_error("ingress [p]<u/t/a>...\n");
}

void cmd_parse_ip__(void)
{
	if (cmd_compare(1, "dhcp")) {
		dhcp_start();
	} else if (cmd_words_len == 1) {
		print_string("Current IP: ");
		print_ip(uip_hostaddr);
		if (dhcp_state.state == DHCP_LEASING) {
			print_string(" (dhcp, renewal in sec: ");
			print_short(dhcp_state.dhcp_timer);
			write_char(')');
		} else {
			print_string(" (static)");
		}
		write_char('\n');
	} else {
		if (parse_ip(cmd_words_b[1]) != 0) {
			if (dhcp_state.state)
				dhcp_stop();
			uip_ipaddr(&uip_hostaddr, ip[0], ip[1], ip[2], ip[3]);
			print_string("Setting ip: ");
			print_ip(ip); write_char('\n');
		} else {
			cmd_error("Invalid IP address\n" \
						 "Error: ip [<ip-address>|dhcp]\n" \
						 "  The dhcp option enables the dhcp client, calling ip without options prints the current IP\n" \
						 "  Calling with a valid IP address will stop any ongoing dhcp client and set the IP address\n");
		}
	}
}

void cmd_parse_lacp__(void)
{
	if (cmd_compare(1, "show"))
		lacp_show();
	else if (cmd_compare(1, "off"))
		lacp_off();
	else
		cmd_error("lacp (show | off); a group starts LACP with: lag <1-4> lacp <port>...\n");
}

void cmd_parse_lag__(void)
{
	__xdata uint8_t group;
	__xdata uint16_t members = 0;

	if (cmd_compare(1, "show")) {
		print_string("LAG status:\n");
		for (uint8_t i = 0; i < 4; i++) {
			write_char(' '); write_char('1' + i);
			members = port_lag_members_get(i);
			if (!members) {
				print_string(" disabled\n");
				continue;
			}
			print_string(" member ports: ");
			for (uint8_t j = 0; j < 10; j++) {
				if (members & 1) {
					print_phys_port(j);
					write_char(' ');
				}
				members >>= 1;
			}
			print_string(" (hash: 0x");
			reg_read_m(RTL837X_TRK_HASH_CTRL_BASE + (i << 2));
			print_byte(sfr_data[3]);
			print_string(")\n");
		}
		return;
	}

	if (cmd_words_len < 3)
		goto err;

	// Parse group, expect only one number 0-9;
	if (atoi_byte(cmd_words_b[1]) != 1)
		goto err;

	group = atoi_results_u8 - 1;
	if (group > 3)
		goto err;

	if (cmd_compare(2, "d")) {
		lacp_lag_set(group, 0);
		port_lag_members_set(group, 0);
		return;
	}

	uint8_t w = 2;
	__xdata uint8_t lacp_mode = 0;
	if (cmd_words_len > 2 && cmd_compare(2, "lacp")) {
		lacp_mode = 1;
		w = 3;
		if (cmd_words_len > 3 && cmd_compare(3, "off")) {
			lacp_lag_set(group, 0);
			return;
		}
	}
	while (w < cmd_words_len) {
		// Parse port.
		if (cmd_arg_port_separator(cmd_words_b[w++]) == 0)
			goto err;

		members |= ((uint16_t)1) << atoi_results_u8;
	}
	if (lacp_mode) {
		lacp_lag_set(group, members);
	} else {
		lacp_lag_set(group, 0);
		port_lag_members_set(group, members);
	}
	return;
err:
	cmd_error("lag (show | <1-4> (d | [lacp] <port>...))\n");
}

void cmd_parse_laghash__(void)
{
	// Parse group, expect only one number 0-9.
	if (cmd_words_len < 3 || atoi_byte(cmd_words_b[1]) != 1)
		goto err;

	uint8_t group = atoi_results_u8 - 1;
	if (group > 3)
		goto err;

	uint8_t hash = 0;
	uint8_t w = 2;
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
			print_string("Error: invalid hash type:");
			print_string_x(&cmd_buffer[cmd_words_b[w]]);
			write_char('\n');
			goto err;
		}
		w++;
	}
	port_lag_hash_set(group, hash);
	return;
err:
	cmd_error("laghash <1-4> [smac|dmac|sip|dip|sport|dport]\n");
}

// Sets the management MAC from a "mac <aa:bb:cc:dd:ee:ff>" command (or prints
// the current one with a bare "mac"). Refuses blank/multicast/all-zero-OUI
// addresses so the running MAC stays reachable, and
// re-registers the static L2 management entry so the change applies without a
// reboot. As a regular command a "mac ..." line in the startup config applies
// on every boot (execute_config runs before the final static L2 entry).
void cmd_parse_mac__(void)
{
	if (cmd_words_len == 1) {
		print_string("Current MAC: ");
		print_mac(uip_ethaddr.addr);
		write_char('\n');
		return;
	}
	if (cmd_words_len != 2 || !parse_mac(cmd_words_b[1])) {
		cmd_error("mac [<aa:bb:cc:dd:ee:ff>]\n");
		return;
	}
	if ((mac_parse_result[0] & 0x01) || ((mac_parse_result[0] | mac_parse_result[1] | mac_parse_result[2]) == 0)) {
		cmd_error("the MAC must be unicast with a non-zero first three bytes\n");
		return;
	}
	if (memcmp(mac_parse_result, uip_ethaddr.addr, 6) == 0) {
		print_string("MAC unchanged\n");
		return;
	}

	// Swap the static management entry over to the new address: remove the
	// old one (still in uip_ethaddr) before overwriting it.
	port_l2_static_mgmt(uip_ethaddr.addr, management_vlan, true);
	memcpy(uip_ethaddr.addr, mac_parse_result, 6);
	port_l2_static_mgmt(uip_ethaddr.addr, management_vlan, false);

	print_string("MAC set to: ");
	print_mac(uip_ethaddr.addr);
	write_char('\n');
	print_string("Save the startup config to keep it across reboots\n");
}

void cmd_parse_mtu__(void)
{
	uint8_t p;

	if (cmd_compare(1, "show")) {
		for (p = MACHINE_MIN_PORT; p <= MACHINE_MAX_PORT; p++) {
			reg_read_m(RTL8373_REG_MAC_L2_PORT_MAX_LEN + ((uint16_t) p << 8));
			uint16_t mtu = SFR_DATA_U16 & 0x3fff;
			print_string("Port "); print_phys_port(p);
			write_char(' '); print_short(mtu); write_char('\n');
		}
		return;
	}
	if (cmd_words_len != 3)
		goto err;

	if (cmd_arg_port_separator(cmd_words_b[1]) == 0)
		goto err;

	p = atoi_results_u8;
	print_byte(p);

	if (atoi_short(cmd_words_b[2]) == 0 || atoi_results_short < 64 || atoi_results_short > 0x3fff) {
		cmd_error("MTU must be 64..16383\n");
		return;
	}
	REG_WRITE(RTL8373_REG_MAC_L2_PORT_MAX_LEN + ((uint16_t) p << 8), (atoi_results_short >> 10) & 0xf, (atoi_results_short >> 2) & 0xff,
		  ((atoi_results_short & 0x3) << 6) | ((atoi_results_short >> 8) & 0x3f), atoi_results_short & 0xff);
	write_char('\n');
	return;

err:
	cmd_error("mtu [port] [size]\n");
	return;
}

void cmd_parse_port__(void)
{
	if (cmd_words_len < 3) {
		cmd_error("\nUsage:" \
					 "\nport <port> [show|on|off]" \
					 "\nport <port> [10m|100m|1g|2g5|duplex] [half|full]" \
					 "\nport <port> lldp [block|permit]" \
					 "\nport <port> cabletest [show]" \
					 "\nport <port> name [custom port name]\n");
		return;
	}

	if (cmd_arg_port_separator(cmd_words_b[1]) == 0) {
		cmd_error("Invalid port number\n");
		return;
	}
	phy_settings.port = atoi_results_u8;

	print_string("Logical Port: "); print_byte(phy_settings.port); write_char('\n');
	phy_settings.duplex = PHY_DUPLEX_BOTH;

	if (cmd_compare(2, "show")) {
		print_string("Name: ");
		print_string_x(port_names[phy_settings.port]);
		if (port_to_sds_usage(phy_settings.port) != SDS_SFP) {
			phy_show(phy_settings.port);
		} else {
			write_char('\n');
		}
		port_media_show(phy_settings.port);
	} else if (cmd_compare(2, "name")) {
		uint8_t i = 0;
		while ( cmd_words_len > 3 && (i < PORT_NAME_SIZE-1) && (cmd_buffer[cmd_words_b[3] + i] != NUL) ) {
			port_names[phy_settings.port][i] = name_char(cmd_buffer[cmd_words_b[3] + i]);
			i++;
		}
		port_names[phy_settings.port][i] = NUL;
		print_string("\nName set to: \"");
		print_string_x(port_names[phy_settings.port]);
		print_string("\"\n");
	} else if (cmd_compare(2, "lldp")) {
		if (cmd_compare(3, "block")){
			if (lldp_enabled)
				lldp_shutdown((uint16_t)1 << phy_settings.port);
			lldp_logical_port_status &= ~((uint16_t)1 << phy_settings.port);
		} else if (cmd_compare(3, "permit")) {
			lldp_logical_port_status |= (uint16_t)1 << phy_settings.port;
		} else {
			cmd_error("Unknown port <port> lldp [block|permit] command\n");
		}
	} else if (port_to_sds_usage(phy_settings.port) == SDS_SFP) {
		print_string(" is SFP no PHY information available.\n");
	} else if (cmd_compare(2, "cabletest")) {
		if (cmd_words_len > 3 && cmd_compare(3, "show"))
			cabletest_show();
		else
			cabletest_run(phy_settings.port);
	} else if (cmd_compare(2, "10m")) {
		print_string(" 10M\n");
		phy_settings.speed = PHY_SPEED_10M;
		if (cmd_compare(3, "half"))
			phy_settings.duplex = PHY_DUPLEX_HALF;
		else if (cmd_compare(3, "full"))
			phy_settings.duplex = PHY_DUPLEX_FULL;
		phy_set_speed();
	} else if (cmd_compare(2, "100m")) {
		print_string(" 100M\n");
		phy_settings.speed = PHY_SPEED_100M;
		if (cmd_compare(3, "half"))
			phy_settings.duplex = PHY_DUPLEX_HALF;
		else if (cmd_compare(3, "full"))
			phy_settings.duplex = PHY_DUPLEX_FULL;
		phy_set_speed();
	} else if (cmd_compare(2, "10g")) {
		print_string(" 10G\n");
		phy_settings.speed = PHY_SPEED_10G;
		phy_set_speed();
	} else if (cmd_compare(2, "5g")) {
		print_string(" 5G\n");
		phy_settings.speed = PHY_SPEED_5G;
		phy_set_speed();
	} else if (cmd_compare(2, "2g5")) {
		print_string(" 2.5G\n");
		phy_settings.speed = PHY_SPEED_2G5;
		phy_set_speed();
	} else if (cmd_compare(2, "1g")) {
		print_string(" 1G\n");
		phy_settings.speed = PHY_SPEED_1G;
		phy_set_speed();
	} else if (cmd_compare(2, "auto")) {
		print_string(" AUTO\n");
		phy_settings.speed = PHY_SPEED_AUTO;
		phy_set_speed();
	} else if (cmd_compare(2, "off")) {
		print_string(" OFF\n");
		phy_settings.speed = PHY_OFF;
		phy_set_speed();
	} else if (cmd_compare(2, "on")) {
		print_string(" ON\n");
		phy_settings.speed = PHY_SPEED_AUTO;
		phy_set_speed();
	} else if (cmd_compare(2, "duplex")) {
		print_string(" DUPLEX\n");
		if (cmd_compare(3, "full")) {
			phy_settings.duplex = PHY_DUPLEX_FULL;
		} else if (cmd_compare(3, "half")) {
			phy_settings.duplex = PHY_DUPLEX_HALF;
		} else {
			cmd_error("Usage: port <port> duplex full|half\n");
			return;
		}
		phy_set_duplex();
	} else {
		cmd_error("Unknown port command\n");
	}
}

void cmd_parse_pvid__(void)
{
	if (cmd_words_len == 3 && cmd_arg_port_separator(cmd_words_b[1]) != 0
	    && atoi_short(cmd_words_b[2]) && atoi_results_short <= 4094)
		port_pvid_set(atoi_results_u8, atoi_results_short);
	else {
		cmd_error("pvid <port> <0-4094>\n");
	}
}

void cmd_parse_session__(void)
{
	if (cmd_words_len >= 2) {
		/* atoi_short() returns zero for no digits and for a value past
		 * 65535; a zero-second timeout is not useful either, so both
		 * tests are needed. */
		if (!atoi_short(cmd_words_b[1]) || !atoi_results_short) {
			cmd_error("Must be 1-65535 s\n");
			return;
		}
		session_timeout = atoi_results_short;
	}
	/* Also the confirmation after setting: one message for both. */
	print_string("Session timeout: ");
	itoa_short(session_timeout);
	print_string(" s\n");
}

void cmd_parse_sfp__(void)
{
	uint8_t slot;
	uint8_t port;

	if (cmd_words_len != 1 && cmd_words_len != 3)
		goto err;

	if (cmd_words_len == 1) {
		for (slot = 0; slot < 2; slot++) {
			if (machine.sds_settings[slot].usage != SDS_SFP)
				continue;

			port = slot ? MAC_SDS1 : MAC_SDS0;
			print_string("\nPort "); print_phys_port(port);
			if (gpio_pin_test(machine.sds_settings[slot].sds_settings_t.sfp.pin_detect)) {
				print_string(" - empty\n");
				continue;
			}
			if (!sfp_read_block(slot, 11, 2)) {
				print_string(" - I2C read failed on this slot\n");
				continue;
			}
			print_string(" - Rate: "); print_byte(sfp_buf[1]);
			print_string("  Encoding: "); print_byte(sfp_buf[0]);
			write_char('\n');
			if (!sfp_print_info(slot) || !sfp_print_measurements(slot))
				print_string("I2C read failed on this slot\n");
		}
		return;
	}
	uint8_t ret = cmd_arg_port_separator(cmd_words_b[1]);
	port = atoi_results_u8;
	if (ret == 0) {
		cmd_error("Illegal SFP slot number\n");
		return;
	}

	int8_t sds = port_to_sds(port);
	if (sds < 0 || machine.sds_settings[sds].usage != SDS_SFP) {
		cmd_error("This is not SFP port\n");
		return;
	}

	slot = (uint8_t)sds;
	if (cmd_compare(2, "10g")) {
		print_string(" 10G\n");
		sfp_speed[slot] = SFP_SPEED_10G;
	} else if (cmd_compare(2, "2g5")) {
		print_string(" 2.5G\n");
		sfp_speed[slot] = SFP_SPEED_2G5;
	} else if (cmd_compare(2, "1g")) {
		print_string(" 1G\n");
		sfp_speed[slot] = SFP_SPEED_1G;
	} else if (cmd_compare(2, "100m")) {
		print_string(" 100M\n");
		sfp_speed[slot] = SFP_SPEED_100M;
	} else if (cmd_compare(2, "auto")) {
		print_string(" AUTO\n");
		sfp_speed[slot] = SFP_SPEED_AUTO;
	} else {
		goto err;
	}
	sfp_pins_last |= 0x1 << (slot << 2);
	handle_sfp();
	return;
	err:
		cmd_error("Usage:\n\ttsfp [<PORT> [1g|2g5|10g]]\n");
}

void cmd_parse_vlan__(void)
{
	vlan_settings.vlan = 0;
	vlan_settings.members = 0;
	vlan_settings.tagged = 0;

	if (cmd_words_len < 2)
		goto err;

	// Parse the VLAN number
	if (atoi_short(cmd_words_b[1]) != 0) {
		if (atoi_results_short > 4094)
			goto err;
		vlan_settings.vlan = atoi_results_short;

		if (cmd_compare(2, "mgmt")) {
			if (management_vlan == vlan_settings.vlan) {
				print_string("Management VLAN unchanged\n");
				return;
			}
			port_l2_static_mgmt(uip_ethaddr.addr, management_vlan, true);
			management_vlan = vlan_settings.vlan;
			port_l2_static_mgmt(uip_ethaddr.addr, management_vlan, false);
			if (dhcp_state.state != DHCP_OFF)
				dhcp_start();
			if (!vlan_settings.vlan) {
				print_string("Management VLAN disabled\n");
			} else {
				print_string("Management VLAN set to "); print_short(management_vlan); write_char('\n');
			}
			return;
		}

		// Other commands vlan 0 is invalid
		if (!vlan_settings.vlan)
			goto err;

		if (cmd_words_len == 3 && cmd_compare(2, "d")) {
			vlan_delete(vlan_settings.vlan);
			return;
		}

		uint8_t w = 2;
		uint8_t pos = cmd_words_b[w];
		if (cmd_words_len > w && isletter(cmd_buffer[pos])) {
			uint8_t i = 0;
			while (!cmd_is_space_or_nul(pos + i))
				i++;
			if (vlan_ptr + i > (VLAN_NAMES_SIZE - 5)) {
				print_string("VLAN name table full, name ignored\n");
			} else {
				vlan_name_remove(vlan_settings.vlan);
				__xdata uint8_t *vlan_str = &vlan_names[vlan_ptr];
				*vlan_str++ = hex[(vlan_settings.vlan >> 8) & 0xf];
				*vlan_str++ = hex[(vlan_settings.vlan >> 4) & 0xf] ;
				*vlan_str++ = hex[vlan_settings.vlan & 0xf];
				while(!cmd_is_space_or_nul(pos)) {
					uint8_t c = name_char(cmd_buffer[pos++]);
					write_char(c);
					*vlan_str++ = c;
				}
				*vlan_str++ = ' '; *vlan_str = NUL;
				vlan_ptr = vlan_str - vlan_names;
				print_string("<\n");
			}
			w++;
		}

		uint8_t ret;
		uint8_t idx;
		while (cmd_words_len > w) {
			idx = cmd_words_b[w++];
			ret = cmd_arg_port(idx);
			if (ret == 0)
				goto err;

			idx += ret;
			uint16_t pmask = ((uint16_t)1) << atoi_results_u8;
			vlan_settings.members |= pmask;

			if (cmd_buffer[idx] == 't') {
				vlan_settings.tagged |= pmask;
				idx++;
			}

			if (!cmd_is_space_or_nul(idx))
				goto err;
		}
		vlan_create();
	} else if (cmd_compare(1, "show")) {
		vlan_dump();
	} else {
		goto err;
	}

	if (cmd_words_len >= 3 && isletter(cmd_buffer[cmd_words_b[2]])) {
		print_string("vlan_ptr "); print_short(vlan_ptr); write_char(':');
		write_char('>'); print_string_x(&vlan_names[0]); write_char('<'); write_char('\n');
	}
	return;
err:
	cmd_error("vlan (<vlan-id>|show) [port][t]...\n");
}

//remove these
void back_compat_handlers(void) {
	// OLD HANDLERS HERE:
	if (cmd_words_len >= 1) {
		if (cmd_compare(0, "sfp")) {
			cmd_parse_sfp__();
		} else if (cmd_compare(0, "port")) {
			cmd_parse_port__();
		} else if (cmd_compare(0, "mtu")) {
			cmd_parse_mtu__();
		} else if (cmd_compare(0, "ip")) {
			cmd_parse_ip__();
		} else if (cmd_compare(0, "gw")) {
			cmd_parse_gw__();
		} else if (cmd_compare(0, "netmask")) {
			cmd_parse_netmask__();
		} else if (cmd_compare(0, "igmp")) {
			cmd_parse_igmp__();
		} else if (cmd_compare(0, "mac")) {
			cmd_parse_mac__();
		} else if (cmd_compare(0, "hostname")) {
			cmd_parse_hostname__();
		} else if (cmd_compare(0, "stp")) {
			cmd_parse_stp__();
#ifdef HEALTH
		} else if (cmd_compare(0, "health")) {
			cmd_parse_health();
#endif
		} else if (cmd_compare(0, "lacp")) {
			cmd_parse_lacp__();
		} else if (cmd_compare(0, "pvid")) {
			cmd_parse_pvid__();
		} else if (cmd_compare(0, "vlan")) {
			cmd_parse_vlan__();
		} else if (cmd_compare(0, "lag")) {
			cmd_parse_lag__();
		} else if (cmd_compare(0, "laghash")) {
			cmd_parse_laghash__();
		} else if (cmd_compare(0, "passwd")) {
			cmd_parse_passwd__();
		} else if (cmd_compare(0, "eee")) {
			cmd_parse_eee__();

		} else if (cmd_compare(0, "ingress")) {
			cmd_parse_ingress__();
		} else if (cmd_compare(0, "session")) {
			cmd_parse_session__();
		} else {
			cmd_error("Unknown command\n");
		}
	}
}