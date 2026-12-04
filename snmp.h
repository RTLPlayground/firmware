#ifndef _SNMP_H_
#define _SNMP_H_

#include <stdint.h>

#define SNMP_PORT 161
#define SNMP_COMMUNITY_MAX 20

struct uip_udp_conn;

struct snmp_state {
	uint8_t enabled;
	char community[SNMP_COMMUNITY_MAX + 1];
	__xdata struct uip_udp_conn *conn;
};

extern __xdata struct snmp_state snmp_state;

void snmp_init(void) __banked;
void snmp_start(void) __banked;
void snmp_stop(void) __banked;
void snmp_callback(uint16_t lport) __banked;
void snmp_parse(void) __banked __reentrant;

#ifdef RTLP_HOST_TEST
extern __xdata uint8_t snmp_tx[];
extern volatile __xdata uint16_t snmp_tx_pos;
extern __xdata const uint8_t * __xdata snmp_rx_buf;
extern __xdata uint16_t snmp_rx_len;
uint16_t snmp_handle_packet(void) __banked;
#endif

#endif
