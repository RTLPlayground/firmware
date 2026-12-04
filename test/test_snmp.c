/*
 * Host unit tests for the read-only SNMPv1/SNMPv2c agent (snmp.c).
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "rtl837x_common.h"
#include "rtl837x_regs.h"
#include "rtl837x_port.h"
#include "machine.h"
#include "uip.h"
#include "cmd_parser.h"
#include "snmp.h"
#include "hw_mock.h"

/* Minimal stubs for symbols referenced by snmp.c */
const struct machine machine = {
	.machine_name = "TEST_SWITCH",
	.log_to_phys_port = { NOP, NOP, NOP, 6, 1, 2, 3, 4, 5 },
};
struct machine_runtime machine_detected = { .isRTL8373 = 0 };

char hostname[24] = "sw-test";
char port_names[9][PORT_NAME_SIZE];
struct uip_eth_addr uip_ethaddr = { .addr = { 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee } };

uint8_t cmd_buffer[CMD_BUF_SIZE];
uint8_t cmd_words_len;
uint8_t cmd_words_b[15];
uint8_t err_status;

void *uip_appdata;
u16_t uip_len;
u8_t uip_flags;
struct uip_udp_conn *uip_udp_conn;
static struct uip_udp_conn fake_conn;

struct uip_udp_conn *uip_udp_new(uip_ipaddr_t *ripaddr, u16_t rport)
{
	(void)ripaddr;
	(void)rport;
	memset(&fake_conn, 0, sizeof(fake_conn));
	return &fake_conn;
}
void uip_send(const void *data, uint16_t len) { (void)data; (void)len; }

void print_string(const char *s) { (void)s; }
void write_char(char c) { (void)c; }
void memcpyc(uint8_t *dst, const uint8_t *src, uint16_t len) { memcpy(dst, src, len); }
uint16_t strlen_x(const char *s) { return (uint16_t)strlen(s); }
uint8_t cmd_compare(uint8_t start, const uint8_t *cmd)
{
	const char *w = (const char *)&cmd_buffer[cmd_words_b[start]];
	size_t n = strlen((const char *)cmd);
	return strncmp(w, (const char *)cmd, n) == 0 && (w[n] == 0 || w[n] == ' ');
}

/* Mock STAT_GET / reg_read_m via hw_mock */
static uint16_t send_req(const uint8_t *pkt, uint16_t len)
{
	snmp_rx_buf = pkt;
	snmp_rx_len = len;
	return snmp_handle_packet();
}

/* Helper to build a single-OID SNMP request packet */
static uint16_t build_req(uint8_t *buf, uint8_t ver, const char *comm,
			  uint8_t pdu_tag, uint8_t req_id,
			  const uint8_t *oid_ber, uint8_t oid_len)
{
	uint8_t clen = (uint8_t)strlen(comm);
	uint8_t vb_len = (uint8_t)(2 + oid_len + 2);
	uint8_t vbl_len = (uint8_t)(2 + vb_len);
	uint8_t pdu_len = (uint8_t)(3 + 3 + 3 + 2 + vbl_len);
	uint8_t msg_len = (uint8_t)(3 + 2 + clen + 2 + pdu_len);
	uint16_t p = 0;

	buf[p++] = 0x30; buf[p++] = msg_len;
	buf[p++] = 0x02; buf[p++] = 0x01; buf[p++] = ver;
	buf[p++] = 0x04; buf[p++] = clen;
	memcpy(buf + p, comm, clen); p += clen;
	buf[p++] = pdu_tag; buf[p++] = pdu_len;
	buf[p++] = 0x02; buf[p++] = 0x01; buf[p++] = req_id;
	buf[p++] = 0x02; buf[p++] = 0x01; buf[p++] = 0x00;
	buf[p++] = 0x02; buf[p++] = 0x01; buf[p++] = 0x00;
	buf[p++] = 0x30; buf[p++] = vbl_len;
	buf[p++] = 0x30; buf[p++] = vb_len;
	buf[p++] = 0x06; buf[p++] = oid_len;
	memcpy(buf + p, oid_ber, oid_len); p += oid_len;
	buf[p++] = 0x05; buf[p++] = 0x00;
	return p;
}

/* Parse a simple single-varbind SNMP response for assertions */
struct parsed_resp {
	uint8_t ver;
	uint8_t pdu;
	uint8_t req_id;
	uint8_t err_status;
	uint8_t err_index;
	uint8_t oid[32];
	uint8_t oid_len;
	uint8_t val_tag;
	uint8_t val[64];
	uint8_t val_len;
};

static uint16_t read_len(const uint8_t *p, uint16_t *pos)
{
	uint8_t b = p[(*pos)++];
	if ((b & 0x80) == 0)
		return b;
	uint8_t n = b & 0x7f;
	uint16_t v = 0;
	while (n--)
		v = (v << 8) | p[(*pos)++];
	return v;
}

static void parse_resp(const uint8_t *buf, uint16_t len, struct parsed_resp *out)
{
	uint16_t pos = 0;
	uint16_t l;
	memset(out, 0, sizeof(*out));
	assert(buf[pos++] == 0x30);
	l = read_len(buf, &pos);
	assert(pos + l == len);

	assert(buf[pos++] == 0x02);
	l = read_len(buf, &pos);
	assert(l == 1);
	out->ver = buf[pos++];

	assert(buf[pos++] == 0x04);
	l = read_len(buf, &pos);
	pos += l;

	out->pdu = buf[pos++];
	l = read_len(buf, &pos);
	assert(pos + l == len);

	assert(buf[pos++] == 0x02);
	l = read_len(buf, &pos);
	assert(l == 1);
	out->req_id = buf[pos++];

	assert(buf[pos++] == 0x02);
	l = read_len(buf, &pos);
	assert(l == 1);
	out->err_status = buf[pos++];

	assert(buf[pos++] == 0x02);
	l = read_len(buf, &pos);
	assert(l == 1);
	out->err_index = buf[pos++];

	assert(buf[pos++] == 0x30);
	l = read_len(buf, &pos);
	if (l == 0)
		return;

	assert(buf[pos++] == 0x30);
	read_len(buf, &pos);

	assert(buf[pos++] == 0x06);
	l = read_len(buf, &pos);
	assert(l <= sizeof(out->oid));
	memcpy(out->oid, buf + pos, l);
	out->oid_len = (uint8_t)l;
	pos += l;

	out->val_tag = buf[pos++];
	l = read_len(buf, &pos);
	assert(l <= sizeof(out->val));
	memcpy(out->val, buf + pos, l);
	out->val_len = (uint8_t)l;
}

int main(void)
{
	uint8_t req[128];
	uint16_t rlen, olen;
	struct parsed_resp r;

	hw_reset();
	snmp_init();
	assert(snmp_state.enabled == 0);
	assert(strcmp(snmp_state.community, "public") == 0);

	/* Wrong community -> silently dropped */
	const uint8_t oid_sysname[] = { 0x2b, 6, 1, 2, 1, 1, 5, 0 };
	rlen = build_req(req, 1, "wrong", 0xA0, 1, oid_sysname, sizeof(oid_sysname));
	assert(send_req(req, rlen) == 0);

	/* SNMPv2c GET sysName.0 */
	rlen = build_req(req, 1, "public", 0xA0, 42, oid_sysname, sizeof(oid_sysname));
	olen = send_req(req, rlen);
	assert(olen > 0);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.ver == 1 && r.pdu == 0xA2 && r.req_id == 42);
	assert(r.err_status == 0 && r.err_index == 0);
	assert(r.val_tag == 0x04 && r.val_len == 7);
	assert(memcmp(r.val, "sw-test", 7) == 0);

	/* SNMPv1 GET sysUpTime.0 (sec=123 -> 12300 ticks = 0x300C) */
	hw_reg_set(RTL837X_REG_SEC_COUNTER, 123);
	const uint8_t oid_uptime[] = { 0x2b, 6, 1, 2, 1, 1, 3, 0 };
	rlen = build_req(req, 0, "public", 0xA0, 7, oid_uptime, sizeof(oid_uptime));
	olen = send_req(req, rlen);
	assert(olen > 0);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.ver == 0 && r.val_tag == 0x43);
	assert(r.val_len == 2 && r.val[0] == 0x30 && r.val[1] == 0x0C);

	/* SNMPv2c GET ifNumber.0 (6 ports: logical 3..8) */
	const uint8_t oid_ifnum[] = { 0x2b, 6, 1, 2, 1, 2, 1, 0 };
	rlen = build_req(req, 1, "public", 0xA0, 8, oid_ifnum, sizeof(oid_ifnum));
	olen = send_req(req, rlen);
	assert(olen > 0);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.val_tag == 0x02 && r.val_len == 1 && r.val[0] == 6);

	/* Port 1 is logical port 4; mark link UP at 2.5G (code 5) */
	hw_reg_set(RTL837X_REG_LINKS_STS, (1u << 4) << 16);
	hw_reg_set(RTL837X_REG_LINKS, (5u << 16));
	hw_counter_set(4, 0, 0x00123456ULL); /* ifInOctets */
	const uint8_t oid_ifoper1[] = { 0x2b, 6, 1, 2, 1, 2, 2, 1, 8, 1 };
	rlen = build_req(req, 1, "public", 0xA0, 9, oid_ifoper1, sizeof(oid_ifoper1));
	olen = send_req(req, rlen);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.val_tag == 0x02 && r.val_len == 1 && r.val[0] == 1);

	const uint8_t oid_ifspeed1[] = { 0x2b, 6, 1, 2, 1, 2, 2, 1, 5, 1 };
	rlen = build_req(req, 1, "public", 0xA0, 10, oid_ifspeed1, sizeof(oid_ifspeed1));
	olen = send_req(req, rlen);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.val_tag == 0x42 && r.val_len == 5 && r.val[0] == 0x00); /* 2500000000 = 0x9502F900 */

	const uint8_t oid_ifinoct1[] = { 0x2b, 6, 1, 2, 1, 2, 2, 1, 10, 1 };
	rlen = build_req(req, 1, "public", 0xA0, 15, oid_ifinoct1, sizeof(oid_ifinoct1));
	olen = send_req(req, rlen);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.val_tag == 0x41 && r.val_len == 3 && r.val[0] == 0x12 && r.val[1] == 0x34 && r.val[2] == 0x56);

	/* SetRequest must be rejected (read-only) */
	rlen = build_req(req, 1, "public", 0xA3, 11, oid_sysname, sizeof(oid_sysname));
	olen = send_req(req, rlen);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.err_status == 17 && r.err_index == 1);

	rlen = build_req(req, 0, "public", 0xA3, 12, oid_sysname, sizeof(oid_sysname));
	olen = send_req(req, rlen);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.err_status == 2 && r.err_index == 1);

	/* Unknown OID: v1 noSuchName, v2c noSuchObject */
	const uint8_t oid_bad[] = { 0x2b, 6, 1, 2, 1, 99, 0 };
	rlen = build_req(req, 0, "public", 0xA0, 13, oid_bad, sizeof(oid_bad));
	olen = send_req(req, rlen);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.err_status == 2 && r.err_index == 1);

	rlen = build_req(req, 1, "public", 0xA0, 14, oid_bad, sizeof(oid_bad));
	olen = send_req(req, rlen);
	parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
	assert(r.err_status == 0 && r.val_tag == 0x80 && r.val_len == 0);

	/* Full SNMPv2c walk from 1.3.6.1.2.1 -> 8 scalars + 13*6 ifTable = 86 entries */
	uint8_t cur_oid[32] = { 0x2b, 6, 1, 2, 1 };
	uint8_t cur_len = 5;
	int walked = 0;
	for (;;) {
		rlen = build_req(req, 1, "public", 0xA1, (uint8_t)(walked & 0x7f), cur_oid, cur_len);
		olen = send_req(req, rlen);
		assert(olen > 0);
		parse_resp(&snmp_tx[snmp_tx_pos], olen, &r);
		assert(r.err_status == 0);
		if (r.val_tag == 0x82) /* endOfMibView */
			break;
		walked++;
		assert(walked <= 100);
		memcpy(cur_oid, r.oid, r.oid_len);
		cur_len = r.oid_len;
	}
	assert(walked == 8 + 13 * 6);

	/* Malformed / truncated packets must not crash */
	for (uint16_t t = 0; t < rlen; t++) {
		send_req(req, t);
	}

	printf("test_snmp: OK (%d MIB entries walked)\n", walked);
	return 0;
}
