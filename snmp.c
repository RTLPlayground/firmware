/*
 * Minimal read-only SNMPv1/SNMPv2c agent for RTL837x (MIB-2 system + interfaces).
 * Placed in BANK4 with static __xdata scratch to keep internal RAM (DSEG) usage at 0.
 */

#include <stdint.h>
#include "machine.h"
#include "version.h"
#include "rtl837x_sfr.h"
#include "rtl837x_common.h"
#include "rtl837x_regs.h"
#include "rtl837x_port.h"
#include "cmd_parser.h"
#include "uip/uip.h"
#include "snmp.h"

#pragma codeseg BANK4
#pragma constseg BANK4

extern __code const struct machine machine;
extern __xdata struct uip_eth_addr uip_ethaddr;
extern __xdata uint8_t sfr_data[4];
extern __xdata uint8_t cmd_buffer[CMD_BUF_SIZE];
extern __xdata uint8_t cmd_words_len;
extern __xdata uint8_t cmd_words_b[15];
uint8_t cmd_compare(uint8_t start, __code const uint8_t * cmd);

/* ASN.1 / BER tags */
#define BER_INTEGER       0x02
#define BER_OCTET_STRING  0x04
#define BER_NULL          0x05
#define BER_OID           0x06
#define BER_SEQUENCE      0x30
#define BER_COUNTER32     0x41
#define BER_GAUGE32       0x42
#define BER_TIMETICKS     0x43
#define BER_GET_REQ       0xA0
#define BER_GETNEXT_REQ   0xA1
#define BER_GET_RESP      0xA2
#define BER_SET_REQ       0xA3
#define BER_NO_SUCH_OBJ   0x80
#define BER_NO_SUCH_INST  0x81
#define BER_END_OF_MIB    0x82

/* SNMP error-status values */
#define SNMP_ERR_NONE         0
#define SNMP_ERR_TOOBIG       1
#define SNMP_ERR_NOSUCHNAME   2
#define SNMP_ERR_NOTWRITABLE  17

#define SNMP_TX_SIZE      384
#define SNMP_MAX_VARBINDS 8
#define SNMP_MAX_OID_SUBS 16

/* Number of scalar MIB entries before ifTable */
#define MIB_SCALAR_COUNT  8
#define MIB_IF_COL_COUNT  13

__xdata struct snmp_state snmp_state;

/* All working buffers and locals live in __xdata to avoid DSEG spill slots. */
#ifdef RTLP_HOST_TEST
__xdata uint8_t snmp_tx[SNMP_TX_SIZE];
volatile __xdata uint16_t snmp_tx_pos;
__xdata const uint8_t * __xdata snmp_rx_buf;
__xdata uint16_t snmp_rx_len;
#else
static __xdata uint8_t snmp_tx[SNMP_TX_SIZE];
static volatile __xdata uint16_t snmp_tx_pos;
static __xdata const uint8_t * __xdata snmp_rx_buf;
static __xdata uint16_t snmp_rx_len;
#endif

static volatile __xdata uint8_t snmp_tx_ovf;
static __xdata uint16_t rx_pos;
static __xdata uint8_t ber_tag;
static __xdata uint16_t ber_len;
static __xdata uint16_t ber_val_off;

/* Parsed request fields */
static __xdata uint8_t req_ver;
static __xdata uint8_t req_pdu;
static __xdata uint16_t req_id_off;
static __xdata uint16_t req_id_len;
static __xdata uint8_t vb_count;
static __xdata uint16_t vb_oid_off[SNMP_MAX_VARBINDS];
static __xdata uint16_t vb_oid_len[SNMP_MAX_VARBINDS];
static __xdata uint8_t resp_err_status;
static __xdata uint8_t resp_err_index;

/* Decoded request OID and candidate OID scratch */
static __xdata uint32_t req_oid[SNMP_MAX_OID_SUBS];
static __xdata uint8_t req_oid_len;
static __xdata uint8_t match_is_if;
static __xdata uint8_t match_scalar;
static __xdata uint8_t match_col;
static __xdata uint8_t match_ifidx;
static __xdata uint8_t cand_oid[11];
static __xdata uint8_t cand_len;

/* Scratch for 32-bit values and loops */
static __xdata uint32_t tmp_u32;
static __xdata uint8_t tmp_b;
static __xdata uint8_t tmp_log_port;

/* MIB-2 scalar OIDs (all sub-identifiers < 128) */
static __code const uint8_t scalar_oids[MIB_SCALAR_COUNT][9] = {
	{ 1, 3, 6, 1, 2, 1, 1, 1, 0 }, /* 0: sysDescr.0 */
	{ 1, 3, 6, 1, 2, 1, 1, 2, 0 }, /* 1: sysObjectID.0 */
	{ 1, 3, 6, 1, 2, 1, 1, 3, 0 }, /* 2: sysUpTime.0 */
	{ 1, 3, 6, 1, 2, 1, 1, 4, 0 }, /* 3: sysContact.0 */
	{ 1, 3, 6, 1, 2, 1, 1, 5, 0 }, /* 4: sysName.0 */
	{ 1, 3, 6, 1, 2, 1, 1, 6, 0 }, /* 5: sysLocation.0 */
	{ 1, 3, 6, 1, 2, 1, 1, 7, 0 }, /* 6: sysServices.0 */
	{ 1, 3, 6, 1, 2, 1, 2, 1, 0 }, /* 7: ifNumber.0 */
};

/* Supported ifEntry columns in strictly ascending order */
static __code const uint8_t if_cols[MIB_IF_COL_COUNT] = {
	1,  /* ifIndex */
	2,  /* ifDescr */
	3,  /* ifType */
	5,  /* ifSpeed */
	6,  /* ifPhysAddress */
	7,  /* ifAdminStatus */
	8,  /* ifOperStatus */
	10, /* ifInOctets */
	11, /* ifInUcastPkts */
	14, /* ifInErrors */
	16, /* ifOutOctets */
	17, /* ifOutUcastPkts */
	20, /* ifOutErrors */
};

/* Link speed codes from RTL837X_REG_LINKS -> bps (RFC 2863 caps Gauge32 at 4294967295) */
static __code const uint32_t link_speeds[7] = {
	10000000UL,   /* 0: 10M */
	100000000UL,  /* 1: 100M */
	1000000000UL, /* 2: 1000M */
	500000000UL,  /* 3: 500M */
	4294967295UL, /* 4: 10G (Gauge32 max) */
	2500000000UL, /* 5: 2.5G */
	4294967295UL, /* 6: 5G (Gauge32 max) */
};

/* ---- Backwards BER encoder helpers ---- */

static void ber_put_byte(uint8_t b)
{
	if (snmp_tx_pos == 0) {
		snmp_tx_ovf = 1;
		return;
	}
	snmp_tx[--snmp_tx_pos] = b;
}

static void ber_put_len(uint16_t len)
{
	if (len < 128) {
		ber_put_byte((uint8_t)len);
	} else if (len < 256) {
		ber_put_byte((uint8_t)len);
		ber_put_byte(0x81);
	} else {
		ber_put_byte((uint8_t)(len & 0xff));
		ber_put_byte((uint8_t)(len >> 8));
		ber_put_byte(0x82);
	}
}

static void ber_put_hdr(uint8_t tag, __xdata uint16_t len)
{
	ber_put_len(len);
	ber_put_byte(tag);
}

static void ber_put_bytes_x(__xdata const uint8_t * __xdata p, __xdata uint16_t len)
{
	static __xdata uint16_t i;
	if (len > snmp_tx_pos) {
		snmp_tx_ovf = 1;
		return;
	}
	snmp_tx_pos -= len;
	for (i = 0; i < len; i++)
		snmp_tx[snmp_tx_pos + i] = p[i];
}

static void ber_put_str_c(__code const char * __xdata s)
{
	static __xdata uint16_t n;
	static __xdata uint16_t i;
	n = 0;
	while (s[n])
		n++;
	if (n > snmp_tx_pos) {
		snmp_tx_ovf = 1;
		return;
	}
	snmp_tx_pos -= n;
	for (i = 0; i < n; i++)
		snmp_tx[snmp_tx_pos + i] = (uint8_t)s[i];
}

/* Encodes an unsigned 32-bit value (INTEGER >= 0, Counter32, Gauge32, TimeTicks).
 * Uses tmp_u32 as input to avoid DSEG parameter/spill slots. */
static void ber_put_u32(uint8_t tag)
{
	static __xdata uint16_t end;
	static __xdata uint8_t b;
	end = snmp_tx_pos;
	do {
		b = (uint8_t)(tmp_u32 & 0xff);
		ber_put_byte(b);
		tmp_u32 >>= 8;
	} while (tmp_u32 != 0);
	if (b & 0x80)
		ber_put_byte(0x00);
	ber_put_hdr(tag, end - snmp_tx_pos);
}

/* Encodes an OID whose sub-identifiers are all < 128 from cand_oid[0..cand_len-1]. */
static void ber_put_cand_oid(void)
{
	static __xdata uint8_t i;
	static __xdata uint16_t end;
	end = snmp_tx_pos;
	for (i = cand_len; i > 2; i--)
		ber_put_byte(cand_oid[i - 1]);
	ber_put_byte((uint8_t)(cand_oid[0] * 40 + cand_oid[1]));
	ber_put_hdr(BER_OID, end - snmp_tx_pos);
}

/* ---- Forward BER decoder helpers ---- */

/* Reads a TLV header at rx_pos within limit `end`. Sets ber_tag, ber_len, ber_val_off,
 * and advances rx_pos to ber_val_off. Returns 1 on success, 0 on malformed input. */
static uint8_t ber_read_tlv(uint16_t end)
{
	static __xdata uint8_t b;
	static __xdata uint8_t nlen;
	if (rx_pos >= end)
		return 0;
	ber_tag = snmp_rx_buf[rx_pos++];
	if (rx_pos >= end)
		return 0;
	b = snmp_rx_buf[rx_pos++];
	if ((b & 0x80) == 0) {
		ber_len = b;
	} else {
		nlen = b & 0x7f;
		if (nlen == 0 || nlen > 2 || rx_pos + nlen > end)
			return 0;
		ber_len = 0;
		while (nlen--)
			ber_len = (ber_len << 8) | snmp_rx_buf[rx_pos++];
	}
	if (rx_pos + ber_len > end)
		return 0;
	ber_val_off = rx_pos;
	return 1;
}

/* Decodes a BER-encoded OID at snmp_rx_buf[off..off+len) into req_oid[0..req_oid_len-1]. */
static uint8_t oid_decode(uint16_t off, __xdata uint16_t len)
{
	static __xdata uint16_t p;
	static __xdata uint16_t end;
	static __xdata uint8_t b;
	static __xdata uint32_t sub;

	if (len == 0)
		return 0;
	p = off;
	end = off + len;
	b = snmp_rx_buf[p++];
	req_oid[0] = b / 40;
	req_oid[1] = b % 40;
	req_oid_len = 2;

	while (p < end) {
		if (req_oid_len >= SNMP_MAX_OID_SUBS)
			return 0;
		sub = 0;
		do {
			if (p >= end)
				return 0;
			b = snmp_rx_buf[p++];
			sub = (sub << 7) | (b & 0x7f);
		} while (b & 0x80);
		req_oid[req_oid_len++] = sub;
	}
	return 1;
}

/* Compares req_oid[0..req_oid_len) against cand_oid[0..cand_len).
 * Returns -1 if req < cand, 0 if equal, +1 if req > cand. */
static int8_t oid_cmp_cand(void)
{
	static __xdata uint8_t i;
	static __xdata uint8_t lim;
	lim = req_oid_len < cand_len ? req_oid_len : cand_len;
	for (i = 0; i < lim; i++) {
		if (req_oid[i] < cand_oid[i])
			return -1;
		if (req_oid[i] > cand_oid[i])
			return 1;
	}
	if (req_oid_len < cand_len)
		return -1;
	if (req_oid_len > cand_len)
		return 1;
	return 0;
}

static uint8_t mib_if_count(void)
{
	return (uint8_t)(MACHINE_MAX_PORT - MACHINE_MIN_PORT + 1);
}

static void load_scalar_cand(uint8_t idx)
{
	static __xdata uint8_t i;
	for (i = 0; i < 9; i++)
		cand_oid[i] = scalar_oids[idx][i];
	cand_len = 9;
}

static void load_if_cand(uint8_t col, __xdata uint8_t ifidx)
{
	cand_oid[0] = 1; cand_oid[1] = 3; cand_oid[2] = 6;
	cand_oid[3] = 1; cand_oid[4] = 2; cand_oid[5] = 1;
	cand_oid[6] = 2; cand_oid[7] = 2; cand_oid[8] = 1;
	cand_oid[9] = col;
	cand_oid[10] = ifidx;
	cand_len = 11;
}

/* Finds the matching MIB entry for req_oid (exact for Get, first greater for GetNext).
 * On match, populates cand_oid/cand_len and match_* globals and returns 1. */
static uint8_t mib_lookup(uint8_t is_next)
{
	static __xdata uint8_t s;
	static __xdata uint8_t c;
	static __xdata uint8_t p;
	static __xdata uint8_t nports;
	static __xdata int8_t cmp;

	for (s = 0; s < MIB_SCALAR_COUNT; s++) {
		load_scalar_cand(s);
		cmp = oid_cmp_cand();
		if ((!is_next && cmp == 0) || (is_next && cmp < 0)) {
			match_is_if = 0;
			match_scalar = s;
			return 1;
		}
	}

	nports = mib_if_count();
	for (c = 0; c < MIB_IF_COL_COUNT; c++) {
		for (p = 1; p <= nports; p++) {
			load_if_cand(if_cols[c], p);
			cmp = oid_cmp_cand();
			if ((!is_next && cmp == 0) || (is_next && cmp < 0)) {
				match_is_if = 1;
				match_col = if_cols[c];
				match_ifidx = p;
				return 1;
			}
		}
	}
	return 0;
}

static void read_sfr_u32(void)
{
	tmp_u32 = ((uint32_t)sfr_data[0] << 24)
		| ((uint32_t)sfr_data[1] << 16)
		| ((uint32_t)sfr_data[2] << 8)
		| (uint32_t)sfr_data[3];
}

static void ber_put_scalar_val(void)
{
	static __xdata uint16_t end;
	static __xdata uint16_t n;

	switch (match_scalar) {
	case 0: /* sysDescr.0 */
		end = snmp_tx_pos;
		ber_put_byte(')');
		ber_put_str_c(machine.machine_name);
		ber_put_str_c(" (");
		ber_put_str_c(VERSION_SW);
		ber_put_str_c("RTLPlayground ");
		ber_put_hdr(BER_OCTET_STRING, end - snmp_tx_pos);
		break;
	case 1: /* sysObjectID.0 -> 0.0 (RFC 3418) */
		ber_put_byte(0x00);
		ber_put_hdr(BER_OID, 1);
		break;
	case 2: /* sysUpTime.0 (TimeTicks = seconds * 100) */
		reg_read_m(RTL837X_REG_SEC_COUNTER);
		read_sfr_u32();
		tmp_u32 *= 100UL;
		ber_put_u32(BER_TIMETICKS);
		break;
	case 3: /* sysContact.0 */
	case 5: /* sysLocation.0 */
		ber_put_hdr(BER_OCTET_STRING, 0);
		break;
	case 4: /* sysName.0 */
		n = strlen_x(hostname);
		ber_put_bytes_x((__xdata const uint8_t *)hostname, n);
		ber_put_hdr(BER_OCTET_STRING, n);
		break;
	case 6: /* sysServices.0 -> 2 (L2 bridge) */
		tmp_u32 = 2;
		ber_put_u32(BER_INTEGER);
		break;
	case 7: /* ifNumber.0 */
		tmp_u32 = mib_if_count();
		ber_put_u32(BER_INTEGER);
		break;
	}
}

static void ber_put_if_val(void)
{
	static __xdata uint16_t end;
	static __xdata uint16_t n;

	tmp_log_port = phys_to_log_port(match_ifidx);

	switch (match_col) {
	case 1: /* ifIndex */
		tmp_u32 = match_ifidx;
		ber_put_u32(BER_INTEGER);
		break;
	case 2: /* ifDescr */
		end = snmp_tx_pos;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port) && port_names[tmp_log_port][0]) {
			n = 0;
			while (n < PORT_NAME_SIZE && port_names[tmp_log_port][n])
				n++;
			ber_put_bytes_x((__xdata const uint8_t *)port_names[tmp_log_port], n);
		} else {
			ber_put_byte((uint8_t)('0' + match_ifidx));
			ber_put_str_c("Port ");
		}
		ber_put_hdr(BER_OCTET_STRING, end - snmp_tx_pos);
		break;
	case 3: /* ifType -> 6 (ethernetCsmacd) */
		tmp_u32 = 6;
		ber_put_u32(BER_INTEGER);
		break;
	case 5: /* ifSpeed (Gauge32) */
		tmp_u32 = 0;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port)) {
			reg_read_m(RTL837X_REG_LINKS_STS);
			if ((sfr_data[(tmp_log_port >> 3) + 1] >> (tmp_log_port & 7)) & 1) {
				if (tmp_log_port < 8)
					reg_read_m(RTL837X_REG_LINKS);
				else
					reg_read_m(RTL837X_REG_LINKS_89);
				tmp_b = sfr_data[3 - ((tmp_log_port & 7) >> 1)];
				tmp_b = (tmp_log_port & 1) ? (tmp_b >> 4) : (tmp_b & 0x0f);
				if (tmp_b < 7)
					tmp_u32 = link_speeds[tmp_b];
			}
		}
		ber_put_u32(BER_GAUGE32);
		break;
	case 6: /* ifPhysAddress */
		ber_put_bytes_x(uip_ethaddr.addr, 6);
		ber_put_hdr(BER_OCTET_STRING, 6);
		break;
	case 7: /* ifAdminStatus -> 1 (up) */
		tmp_u32 = 1;
		ber_put_u32(BER_INTEGER);
		break;
	case 8: /* ifOperStatus -> 1 (up) or 2 (down) */
		tmp_u32 = 2;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port)) {
			reg_read_m(RTL837X_REG_LINKS_STS);
			if ((sfr_data[(tmp_log_port >> 3) + 1] >> (tmp_log_port & 7)) & 1)
				tmp_u32 = 1;
		}
		ber_put_u32(BER_INTEGER);
		break;
	case 10: /* ifInOctets (STAT_GET 0) */
		tmp_u32 = 0;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port)) {
			STAT_GET(0, tmp_log_port);
			reg_read_m(RTL837X_STAT_V_LOW);
			read_sfr_u32();
		}
		ber_put_u32(BER_COUNTER32);
		break;
	case 11: /* ifInUcastPkts (STAT_GET 4) */
		tmp_u32 = 0;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port)) {
			STAT_GET(4, tmp_log_port);
			reg_read_m(RTL837X_STAT_V_LOW);
			read_sfr_u32();
		}
		ber_put_u32(BER_COUNTER32);
		break;
	case 14: /* ifInErrors (STAT_COUNTER_ERR_PKTS high) */
		tmp_u32 = 0;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port)) {
			STAT_GET(STAT_COUNTER_ERR_PKTS, tmp_log_port);
			reg_read_m(RTL837X_STAT_V_HIGH);
			read_sfr_u32();
		}
		ber_put_u32(BER_COUNTER32);
		break;
	case 16: /* ifOutOctets (STAT_GET 2) */
		tmp_u32 = 0;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port)) {
			STAT_GET(2, tmp_log_port);
			reg_read_m(RTL837X_STAT_V_LOW);
			read_sfr_u32();
		}
		ber_put_u32(BER_COUNTER32);
		break;
	case 17: /* ifOutUcastPkts (STAT_GET 10) */
		tmp_u32 = 0;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port)) {
			STAT_GET(10, tmp_log_port);
			reg_read_m(RTL837X_STAT_V_LOW);
			read_sfr_u32();
		}
		ber_put_u32(BER_COUNTER32);
		break;
	case 20: /* ifOutErrors (STAT_COUNTER_ERR_PKTS low) */
		tmp_u32 = 0;
		if (!IS_PHYS_PORT_INVALID(tmp_log_port)) {
			STAT_GET(STAT_COUNTER_ERR_PKTS, tmp_log_port);
			reg_read_m(RTL837X_STAT_V_LOW);
			read_sfr_u32();
		}
		ber_put_u32(BER_COUNTER32);
		break;
	}
}

/* Finishes wrapping PDU + Message headers around the already-encoded varbind list. */
static void snmp_wrap_response(void)
{
	static __xdata uint16_t comm_len;

	/* error-index */
	tmp_u32 = resp_err_index;
	ber_put_u32(BER_INTEGER);

	/* error-status */
	tmp_u32 = resp_err_status;
	ber_put_u32(BER_INTEGER);

	/* request-id (echoed verbatim) */
	ber_put_bytes_x(snmp_rx_buf + req_id_off, req_id_len);
	ber_put_hdr(BER_INTEGER, req_id_len);

	/* GetResponse-PDU */
	ber_put_hdr(BER_GET_RESP, SNMP_TX_SIZE - snmp_tx_pos);

	/* community */
	comm_len = strlen_x(snmp_state.community);
	ber_put_bytes_x((__xdata const uint8_t *)snmp_state.community, comm_len);
	ber_put_hdr(BER_OCTET_STRING, comm_len);

	/* version */
	tmp_u32 = req_ver;
	ber_put_u32(BER_INTEGER);

	/* outer SEQUENCE */
	ber_put_hdr(BER_SEQUENCE, SNMP_TX_SIZE - snmp_tx_pos);
}

/* Parses snmp_rx_buf[0..snmp_rx_len) and encodes the reply into snmp_tx[snmp_tx_pos..SNMP_TX_SIZE).
 * Returns the reply length, or 0 if the packet should be silently dropped. */
#ifdef RTLP_HOST_TEST
uint16_t snmp_handle_packet(void) __banked
#else
static uint16_t snmp_handle_packet(void)
#endif
{
	static __xdata uint16_t msg_end;
	static __xdata uint16_t pdu_end;
	static __xdata uint16_t vbl_end;
	static __xdata uint16_t vb_end;
	static __xdata uint16_t comm_len;
	static __xdata uint16_t i;
	static __xdata uint8_t idx;
	static __xdata uint8_t too_big;

	rx_pos = 0;
	if (!ber_read_tlv(snmp_rx_len) || ber_tag != BER_SEQUENCE)
		return 0;
	msg_end = ber_val_off + ber_len;

	/* version (0 = SNMPv1, 1 = SNMPv2c) */
	if (!ber_read_tlv(msg_end) || ber_tag != BER_INTEGER || ber_len != 1)
		return 0;
	req_ver = snmp_rx_buf[ber_val_off];
	if (req_ver > 1)
		return 0;
	rx_pos = ber_val_off + ber_len;

	/* community */
	if (!ber_read_tlv(msg_end) || ber_tag != BER_OCTET_STRING)
		return 0;
	comm_len = strlen_x(snmp_state.community);
	if (ber_len != comm_len || comm_len == 0)
		return 0;
	for (i = 0; i < comm_len; i++) {
		if (snmp_rx_buf[ber_val_off + i] != (uint8_t)snmp_state.community[i])
			return 0;
	}
	rx_pos = ber_val_off + ber_len;

	/* PDU */
	if (!ber_read_tlv(msg_end))
		return 0;
	req_pdu = ber_tag;
	if (req_pdu != BER_GET_REQ && req_pdu != BER_GETNEXT_REQ && req_pdu != BER_SET_REQ)
		return 0;
	pdu_end = ber_val_off + ber_len;

	/* request-id */
	if (!ber_read_tlv(pdu_end) || ber_tag != BER_INTEGER || ber_len == 0 || ber_len > 8)
		return 0;
	req_id_off = ber_val_off;
	req_id_len = ber_len;
	rx_pos = ber_val_off + ber_len;

	/* error-status & error-index (ignored on request) */
	if (!ber_read_tlv(pdu_end) || ber_tag != BER_INTEGER)
		return 0;
	rx_pos = ber_val_off + ber_len;
	if (!ber_read_tlv(pdu_end) || ber_tag != BER_INTEGER)
		return 0;
	rx_pos = ber_val_off + ber_len;

	/* variable-bindings SEQUENCE */
	if (!ber_read_tlv(pdu_end) || ber_tag != BER_SEQUENCE)
		return 0;
	vbl_end = ber_val_off + ber_len;

	vb_count = 0;
	too_big = 0;
	while (rx_pos < vbl_end) {
		if (!ber_read_tlv(vbl_end) || ber_tag != BER_SEQUENCE)
			return 0;
		vb_end = ber_val_off + ber_len;
		if (!ber_read_tlv(vb_end) || ber_tag != BER_OID)
			return 0;
		if (vb_count >= SNMP_MAX_VARBINDS) {
			too_big = 1;
			break;
		}
		vb_oid_off[vb_count] = ber_val_off;
		vb_oid_len[vb_count] = ber_len;
		vb_count++;
		rx_pos = vb_end;
	}

	if (too_big) {
		snmp_tx_pos = SNMP_TX_SIZE;
		snmp_tx_ovf = 0;
		ber_put_hdr(BER_SEQUENCE, 0);
		resp_err_status = SNMP_ERR_TOOBIG;
		resp_err_index = 0;
		snmp_wrap_response();
		return snmp_tx_ovf ? 0 : (SNMP_TX_SIZE - snmp_tx_pos);
	}

	/* Build response backwards */
	snmp_tx_pos = SNMP_TX_SIZE;
	snmp_tx_ovf = 0;
	resp_err_status = SNMP_ERR_NONE;
	resp_err_index = 0;

	if (req_pdu == BER_SET_REQ) {
		resp_err_status = (req_ver == 0) ? SNMP_ERR_NOSUCHNAME : SNMP_ERR_NOTWRITABLE;
		resp_err_index = vb_count ? 1 : 0;
		for (idx = vb_count; idx > 0; idx--) {
			vb_end = snmp_tx_pos;
			ber_put_hdr(BER_NULL, 0);
			ber_put_bytes_x(snmp_rx_buf + vb_oid_off[idx - 1], vb_oid_len[idx - 1]);
			ber_put_hdr(BER_OID, vb_oid_len[idx - 1]);
			ber_put_hdr(BER_SEQUENCE, vb_end - snmp_tx_pos);
		}
	} else {
		for (idx = vb_count; idx > 0; idx--) {
			vb_end = snmp_tx_pos;
			if (oid_decode(vb_oid_off[idx - 1], vb_oid_len[idx - 1])
			    && mib_lookup(req_pdu == BER_GETNEXT_REQ)) {
				if (match_is_if)
					ber_put_if_val();
				else
					ber_put_scalar_val();
				ber_put_cand_oid();
			} else if (req_ver == 0) {
				resp_err_status = SNMP_ERR_NOSUCHNAME;
				resp_err_index = idx;
				ber_put_hdr(BER_NULL, 0);
				ber_put_bytes_x(snmp_rx_buf + vb_oid_off[idx - 1], vb_oid_len[idx - 1]);
				ber_put_hdr(BER_OID, vb_oid_len[idx - 1]);
			} else {
				ber_put_hdr(req_pdu == BER_GETNEXT_REQ ? BER_END_OF_MIB : BER_NO_SUCH_OBJ, 0);
				ber_put_bytes_x(snmp_rx_buf + vb_oid_off[idx - 1], vb_oid_len[idx - 1]);
				ber_put_hdr(BER_OID, vb_oid_len[idx - 1]);
			}
			ber_put_hdr(BER_SEQUENCE, vb_end - snmp_tx_pos);
		}
	}

	ber_put_hdr(BER_SEQUENCE, SNMP_TX_SIZE - snmp_tx_pos);
	snmp_wrap_response();

	if (snmp_tx_ovf) {
		snmp_tx_pos = SNMP_TX_SIZE;
		snmp_tx_ovf = 0;
		ber_put_hdr(BER_SEQUENCE, 0);
		resp_err_status = SNMP_ERR_TOOBIG;
		resp_err_index = 0;
		snmp_wrap_response();
		if (snmp_tx_ovf)
			return 0;
	}

	return SNMP_TX_SIZE - snmp_tx_pos;
}

/* ---- Lifecycle & uIP callback ---- */

void snmp_init(void) __banked
{
	snmp_state.enabled = 0;
	snmp_state.conn = 0;
	memcpyc((__xdata uint8_t *)snmp_state.community, (__code const uint8_t *)"public", 7);
}

void snmp_start(void) __banked
{
	if (snmp_state.conn == 0) {
		snmp_state.conn = uip_udp_new(0, 0);
		if (snmp_state.conn == 0) {
			print_string("Failed to create SNMP UDP listener\n");
			return;
		}
		uip_udp_bind(snmp_state.conn, HTONS(SNMP_PORT));
		snmp_state.enabled = 1;
		print_string("SNMP enabled\n");
	}
}

void snmp_stop(void) __banked
{
	snmp_state.enabled = 0;
	if (snmp_state.conn != 0) {
		uip_udp_remove(snmp_state.conn);
		snmp_state.conn = 0;
		print_string("SNMP disabled\n");
	}
}

void snmp_callback(uint16_t lport) __banked
{
	static __xdata uint16_t resp_len;

	if (!snmp_state.enabled || !snmp_state.conn || lport != snmp_state.conn->lport)
		return;
	if (!uip_newdata() || uip_len == 0)
		return;

	snmp_rx_buf = (__xdata const uint8_t *)uip_appdata;
	snmp_rx_len = uip_len;
	resp_len = snmp_handle_packet();
	if (resp_len > 0) {
		memcpy(uip_appdata, &snmp_tx[snmp_tx_pos], resp_len);
		uip_udp_send(resp_len);
	}
}

/* ---- CLI parser ---- */

void snmp_parse(void) __banked __reentrant
{
	if (cmd_words_len < 2) {
		print_string("SNMP status: ");
		print_string(snmp_state.enabled ? "enabled\n" : "disabled\n");
		return;
	}
	if (cmd_compare(1, "on")) {
		snmp_start();
		return;
	}
	if (cmd_compare(1, "off")) {
		snmp_stop();
		return;
	}
	if (cmd_compare(1, "community") && cmd_words_len >= 3) {
		__xdata uint8_t *s = &cmd_buffer[cmd_words_b[2]];
		uint8_t n = 0;
		while (s[n] && s[n] != ' ') {
			if (s[n] < 0x21 || s[n] > 0x7e || n >= SNMP_COMMUNITY_MAX)
				goto err;
			n++;
		}
		if (n == 0)
			goto err;
		memcpy(snmp_state.community, s, n);
		snmp_state.community[n] = 0;
		print_string("SNMP community updated\n");
		return;
	}
err:
	err_status = ERR_INVALID_ARGUMENT;
	print_string("Error: snmp [on|off|community <password>]\n");
}
