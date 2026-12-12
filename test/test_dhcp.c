/* DHCP DISCOVER as the client puts it on the wire: source address, options, length. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "rtl837x_common.h"
#include "uip.h"
#include "timer.h"
#include "dhcp.h"

/* ---------- platform mocks ---------- */
uint8_t SFR_DATA_0, SFR_DATA_8, SFR_DATA_16, SFR_DATA_24;
char hostname[24] = "RTLPlayground-test";
uint8_t uip_flags;
uint16_t uip_len;
void *uip_appdata;
uip_ipaddr_t uip_hostaddr, uip_draddr, uip_netmask;
struct uip_eth_addr uip_ethaddr = { .addr = {0x06,0x14,0x19,0x5b,0xf9,0x25} };

void get_random_32(void) {}
void print_string(const char *s) {}
void write_char(char c) {}
void itoa(uint8_t v) {}
void print_byte(uint8_t b) {}
void print_long(uint32_t a) {}
void timer_set(struct timer *t, clock_time_t interval) {}
void timer_reset(struct timer *t) {}
int timer_expired(struct timer *t) { return 0; }

static struct uip_udp_conn conn;
struct uip_udp_conn *uip_udp_new(uip_ipaddr_t *ripaddr, u16_t rport) { return &conn; }

static uint8_t pkt[UIP_CONF_BUFFER_ALLOC_SIZE];
static uint16_t sent_len;
static uip_ipaddr_t sent_from;	/* uIP stamps the IP header from uip_hostaddr when sending */
void uip_send(const void *data, uint16_t len)
{
	sent_len = len;
	uip_ipaddr_copy(sent_from, uip_hostaddr);
}

/* Return a pointer to the first option of the given code, or NULL. */
static const uint8_t *find_opt(uint8_t code)
{
	const uint8_t *o = pkt + 240;	/* fixed BOOTP header (236) + magic cookie (4) */
	while (o < pkt + sent_len && *o != 255) {
		if (*o == code)
			return o;
		o += *o ? 2 + o[1] : 1;
	}
	return NULL;
}

int main(void)
{
	uip_appdata = pkt;
	uip_ipaddr(&uip_hostaddr, 192, 168, 2, 2);	/* a static address set before switching to DHCP */

	dhcp_start();
	uip_flags = 0;					/* poll: the client sends its DISCOVER */
	dhcp_callback(HTONS(DHCPC_CLIENT_PORT));

	const uint8_t *type = find_opt(53);
	assert(type && type[2] == 1);			/* it is a DISCOVER */
	assert(uip_ipaddr_cmp(sent_from, ((uip_ipaddr_t){0, 0})));	/* RFC 2131 4.1: from 0.0.0.0 */
	assert(!find_opt(50));				/* no "requested IP" of 0.0.0.0 */
	assert(sent_len >= 300);			/* BOOTP minimum payload */
	puts("test_dhcp: OK");
	return 0;
}
