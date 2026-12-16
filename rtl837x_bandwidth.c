// #define REGDBG
// #define DEBUG

#include "rtl837x_common.h"
#include "rtl837x_sfr.h"
#include "rtl837x_regs.h"
#include "rtl837x_bandwidth.h"
#include "machine.h"

#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata uint8_t sfr_data[4];

void bandwidth_setup(void) __banked
{
#if SOC_FAMILY == RTL836X
	for (uint8_t p = MACHINE_MIN_PORT; p <= MACHINE_MAX_PORT; p++) {
		REG_SET(RTL8367_REG_IGBW_BASE + ((uint16_t)p << 5), 0xffff);
		REG_SET(RTL8367_REG_IGBW_BASE + 1 + ((uint16_t)p << 5), 0x0001);
		REG_SET(RTL8367_REG_EGBW_BASE + ((uint16_t)p << 1), 0xffff);
		REG_SET(RTL8367_REG_EGBW_BASE + 1 + ((uint16_t)p << 1), 0x0001);
	}
	return;
#else
	print_string("bandwidth_setup called\n");
	// Exclude all packets possibly for the CPU port, but do not include bypassed packets or Inter-Frame-Gap into bandwidth
	REG_SET(RTL837X_IGBW_CTRL, IGBW_ADM_DHCP | IGBW_ADM_ARPREQ | IGBW_ADM_RMA | IGBW_ADM_BPDU | IGBW_ADM_RTKPKT | IGBW_ADM_IGMP);

	// We do not count IFG for Egress and allways allow CPU-traffic
	REG_SET(RTL837X_EGBW_CTRL, EGBW_CPUMODE);

	print_string("RTL837X_IGBW_CTRL: "); print_reg(RTL837X_IGBW_CTRL); write_char('\n');
	print_string("RTL837X_EGBW_CTRL: "); print_reg(RTL837X_EGBW_CTRL); write_char('\n');
	print_string("bandwidth_setup done\n");
#endif
}


/*
 * Set the ingress bandwidth
 * bw: Bandwidth in kb
 */
void bandwidth_ingress_set(uint8_t port, __xdata uint32_t bw) __banked
{
#if SOC_FAMILY == RTL836X
	static __xdata uint32_t r;
	r = bw >> 3; /* 8 kbps units */
	if (r > 0x1fffeUL)
		r = 0x1fffeUL;
	REG_SET(RTL8367_REG_IGBW_BASE + ((uint16_t)port << 5), (uint16_t)(r & 0xffff));
	REG_SET(RTL8367_REG_IGBW_BASE + 1 + ((uint16_t)port << 5), (uint16_t)((r >> 16) & 1));
	return;
#else
	__xdata uint8_t * __xdata bwptr = &bw;

	print_string("bandwidth_ingress_set called, port "); print_byte(port); write_char('\n');
	sfr_data[0] = 0;
	sfr_data[1] = 0x10 | (*(bwptr + 2) >> 4);  // Set bit 20 to enable ingress bandwidth control
	sfr_data[2] = (*(bwptr + 2) << 4) | (*(bwptr + 1) >> 4);
	sfr_data[3] = (*(bwptr) >> 4) | (*(bwptr + 1) << 4);
	reg_write_m(RTL837X_IGBW_PORT_CTRL + port * 4);

	// We enable Flow Control instead of just dropping packets
	reg_bit_set(RTL837X_IGBW_PORT_FC_CTRL, port);
#endif
}


void bandwidth_ingress_drop(uint8_t port) __banked
{
#if SOC_FAMILY == RTL836X
	reg_read_m(RTL8367_REG_PORT0_MISC_CFG + ((uint16_t)port << 5));
	sfr_data[2] &= ~0x08; /* PORTn_MISC_CFG bit 11: INGRESSBW_FLOWCTRL */
	reg_write_m(RTL8367_REG_PORT0_MISC_CFG + ((uint16_t)port << 5));
#else
	reg_bit_clear(RTL837X_IGBW_PORT_FC_CTRL, port);
	print_string("RTL837X_IGBW_PORT_FC_CTRL:"); print_reg(RTL837X_IGBW_PORT_FC_CTRL); write_char('\n');
#endif
}


void bandwidth_ingress_fc(uint8_t port) __banked
{
#if SOC_FAMILY == RTL836X
	reg_read_m(RTL8367_REG_PORT0_MISC_CFG + ((uint16_t)port << 5));
	sfr_data[2] |= 0x08; /* PORTn_MISC_CFG bit 11: INGRESSBW_FLOWCTRL */
	reg_write_m(RTL8367_REG_PORT0_MISC_CFG + ((uint16_t)port << 5));
#else
	reg_bit_set(RTL837X_IGBW_PORT_FC_CTRL, port);
	print_string("RTL837X_IGBW_PORT_FC_CTRL:"); print_reg(RTL837X_IGBW_PORT_FC_CTRL); write_char('\n');
#endif
}


void bandwidth_ingress_disable(uint8_t port) __banked
{
	print_string("Ingress bandwidth limit disabled, port "); print_byte(port); write_char('\n');
#if SOC_FAMILY == RTL836X
	REG_SET(RTL8367_REG_IGBW_BASE + ((uint16_t)port << 5), 0xffff);
	REG_SET(RTL8367_REG_IGBW_BASE + 1 + ((uint16_t)port << 5), 0x0001);
#else
	REG_SET(RTL837X_IGBW_PORT_CTRL + port * 4, 0x0fffff);
#endif
}


void bandwidth_egress_set(uint8_t port, __xdata uint32_t bw) __banked
{
#if SOC_FAMILY == RTL836X
	static __xdata uint32_t r;
	r = bw >> 3; /* 8 kbps units */
	if (r > 0x1fffeUL)
		r = 0x1fffeUL;
	REG_SET(RTL8367_REG_EGBW_BASE + ((uint16_t)port << 1), (uint16_t)(r & 0xffff));
	REG_SET(RTL8367_REG_EGBW_BASE + 1 + ((uint16_t)port << 1), (uint16_t)((r >> 16) & 1));
	return;
#else
	__xdata uint8_t * __xdata bwptr = &bw;

	print_string("bandwidth_egress_set called, port "); print_byte(port); write_char('\n');
	sfr_data[0] = 0;
	sfr_data[1] = 0x10 | (*(bwptr + 2) >> 4);  // Set bit 20 to enable egress bandwidth control
	sfr_data[2] = (*(bwptr + 2) << 4) | (*(bwptr + 1) >> 4);
	sfr_data[3] = (*(bwptr) >> 4) | (*(bwptr + 1) << 4);
	reg_write_m(RTL837X_EGBW_PORT_CTRL + port * 1024);
#endif
}


void bandwidth_egress_disable(uint8_t port) __banked
{
	print_string("Egress bandwidth limit disabled, port "); print_byte(port); write_char('\n');
#if SOC_FAMILY == RTL836X
	REG_SET(RTL8367_REG_EGBW_BASE + ((uint16_t)port << 1), 0xffff);
	REG_SET(RTL8367_REG_EGBW_BASE + 1 + ((uint16_t)port << 1), 0x0001);
#else
	REG_SET(RTL837X_EGBW_PORT_CTRL + port * 1024, 0x0fffff);
#endif
}


void bandwidth_status(uint8_t port) __banked
{
#if SOC_FAMILY == RTL836X
	static __xdata uint16_t lo;
	static __xdata uint8_t hi;
	print_string("ingress: ");
	reg_read_m(RTL8367_REG_IGBW_BASE + ((uint16_t)port << 5));
	lo = ((uint16_t)sfr_data[2] << 8) | sfr_data[3];
	reg_read_m(RTL8367_REG_IGBW_BASE + 1 + ((uint16_t)port << 5));
	hi = sfr_data[3] & 1;
	if (!(hi && lo == 0xffff)) {
		print_string("enabled: 0x");
		print_byte((uint8_t)(hi << 3) | (uint8_t)(lo >> 13));
		print_byte((uint8_t)(lo >> 5));
		print_byte((uint8_t)(lo << 3));
		write_char('\n');
	} else {
		print_string("disabled\n");
	}
	print_string("egress: ");
	reg_read_m(RTL8367_REG_EGBW_BASE + ((uint16_t)port << 1));
	lo = ((uint16_t)sfr_data[2] << 8) | sfr_data[3];
	reg_read_m(RTL8367_REG_EGBW_BASE + 1 + ((uint16_t)port << 1));
	hi = sfr_data[3] & 1;
	if (!(hi && lo == 0xffff)) {
		print_string("enabled: 0x");
		print_byte((uint8_t)(hi << 3) | (uint8_t)(lo >> 13));
		print_byte((uint8_t)(lo >> 5));
		print_byte((uint8_t)(lo << 3));
		write_char('\n');
	} else {
		print_string("disabled\n");
	}
#else
	print_string("ingress: ");
	reg_read_m(RTL837X_IGBW_PORT_CTRL + port * 4);
	if (sfr_data[1] & 0x10) {
		print_string("enabled: ");
		sfr_data[1] &= 0xef;
		print_string("0x");
		print_byte(sfr_data[1]);
		print_byte(sfr_data[2]);
		print_byte(sfr_data[3]);
		write_char('0');
		write_char('\n');
	} else {
		print_string("disabled\n");
	}

	print_string("egress: ");
	reg_read_m(RTL837X_EGBW_PORT_CTRL + port * 1024);
	if (sfr_data[1] & 0x10) {
		print_string("enabled: ");
		sfr_data[1] &= 0xef;
		print_string("0x");
		print_byte(sfr_data[1]);
		print_byte(sfr_data[2]);
		print_byte(sfr_data[3]);
		write_char('0');
		write_char('\n');
	} else {
		print_string("disabled\n");
	}
#endif
}
