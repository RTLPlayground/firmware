#include "cmd_parse_2_vlan.h"

#include "cmd_parser.h"
#include "cmd_parse_util.h"
#include "../rtl837x_port.h"

#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata uint16_t vlan_ptr;
extern __xdata uint8_t vlan_names[VLAN_NAMES_SIZE];
extern __code const uint8_t * __code const hex;

// vlan 2 remove
void cmd_parse_vlan_NUMBER_remove(void)
{
	cmd_expect_words(3);

	vlan_delete(vlan_settings.vlan);
	cmd_status = CMD_OK;
}

char vlan_exists(void)
{
	return vlan_get(vlan_settings.vlan) == 0 && (sfr_data[0] & 0x02);
}

//vlan 2 name <name>
void cmd_parse_vlan_NUMBER_name(void)
{
	cmd_expect_words_range(3,4);

	if (cmd_words_len > 3) {
		uint8_t pos = cmd_words_b[3];
		uint8_t len = 0;
		while (!cmd_is_space_or_nul(pos + len))
			len++;

		// 3 hex digits + name  + " \0"
		if (vlan_ptr + 5 + len  > VLAN_NAMES_SIZE) {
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
			*vlan_str++ = ' ';
			*vlan_str = NUL;
			vlan_ptr = vlan_str - vlan_names;
			print_string("<\n");
		}
	} else {
		vlan_name_remove(vlan_settings.vlan);
	}

	if (!vlan_exists())
		vlan_create();

	cmd_status = CMD_OK;
}

// vlan 2 show
void cmd_parse_vlan_NUMBER_show(void)
{
	cmd_expect_words(3);

	print_string("Name: ");
	__xdata uint16_t name_index = vlan_name(vlan_settings.vlan);
	if (name_index == 0xffff) {
		print_string("(no name)");
	} else {
		while (vlan_names[name_index] && vlan_names[name_index] != ' ')
			write_char(vlan_names[name_index++]);
	}
	print_string("\n");

	vlan_print(vlan_settings.vlan);
	cmd_status = CMD_OK;
}

// vlan 2 show
// vlan 2 name <name>
// vlan 2 remove
// vlan 2 create
void cmd_parse_vlan_NUMBER(void)
{
	cmd_at_least_words(3);

	if (cmd_compare(2, "show")) {
		cmd_parse_vlan_NUMBER_show();
	} else if (cmd_compare(2, "name")) {
		cmd_parse_vlan_NUMBER_name();
	} else if (cmd_compare(2, "remove")) {
		cmd_parse_vlan_NUMBER_remove();
	} else if (cmd_compare(2, "create")) {
		cmd_expect_words(3);
		vlan_create();
		cmd_status = CMD_OK;
	}
}
