#include <stdint.h>
#include "rtl837x_common.h"
#include "rtl837x_sfr.h"
#include "rtl837x_regs.h"
#include "rtl837x_storm.h"
#include "machine.h"

#pragma codeseg BANK3
#pragma constseg BANK3

extern __code const struct machine machine;
extern __xdata uint8_t sfr_data[4];

/* RTL837X_STORM_MIDX words, row type * 2 + half: half 0 holds ports 0-4, half 1 ports 5-9,
 * 6 bits per port, each set to STORM_METER(port, type) */
static const __code uint8_t storm_midx[8][4] = {
	{ 0x28, 0x92, 0x07, 0x18 }, { 0x3c, 0xe3, 0x4c, 0x2c },
	{ 0x29, 0x96, 0x17, 0x59 }, { 0x3d, 0xe7, 0x5c, 0x6d },
	{ 0x2a, 0x9a, 0x27, 0x9a }, { 0x3e, 0xeb, 0x6c, 0xae },
	{ 0x2b, 0x9e, 0x37, 0xdb }, { 0x3f, 0xef, 0x7c, 0xef },
};

__code const char * __code const storm_names[STORM_TYPES] = { " bcast ", " mcast ", " ucast ", " umcast " };

void storm_set(uint8_t port, __xdata uint8_t type, __xdata uint32_t rate, __xdata uint8_t pps) __banked
{
#if SOC_FAMILY == RTL836X
	static __xdata uint16_t reg, val, en, lo;
	static __xdata uint8_t idx, hi;
	__xdata uint8_t * __xdata rp = (__xdata uint8_t *)&rate;
	if (port > MACHINE_MAX_PORT || type >= STORM_TYPES || pps)
		return;
	/* Real RTL8367S storm control:
	 *   Enable mask (1 bit/port): 0x0A40=bcast, 0x0A41=mcast, 0x0A42=ucast, 0x0A43=umcast
	 *   Meter-select (2 ports/reg, [4:0] even / [12:8] odd): 0x0A44 + type*8 + (port>>1)
	 *   Shared 32-meter pool (8 kbps/LSB): 0x1400 + idx*2 (lo16), 0x1401 + idx*2 (bit 16)
	 *   Dedicated meter index per (port, type): 8 + port*4 + type (indices 8..27 of 0..31). */
	idx = 8 + (port << 2) + type;
	if (rp[3] || (rp[2] & 0xf0)) {
		lo = 0xffff;
		hi = 1;
	} else {
		lo = ((uint16_t)rp[0] >> 3) | ((uint16_t)rp[1] << 5) | ((uint16_t)(rp[2] & 7) << 13);
		hi = (rp[2] >> 3) & 1;
		if (!lo && !hi && (rp[0] | rp[1] | rp[2]))
			lo = 1;
	}
	reg = RTL8367_REG_STORM_METER_BASE + ((uint16_t)idx << 1);
	REG_SET(reg, lo);
	REG_SET(reg + 1, hi);
	reg = RTL8367_REG_STORM_MSEL_BASE + ((uint16_t)type << 3) + (port >> 1);
	reg_read_m(reg);
	val = ((uint16_t)sfr_data[2] << 8) | sfr_data[3];
	if (port & 1)
		val = (val & 0xe0ff) | ((uint16_t)(idx & 0x1f) << 8);
	else
		val = (val & 0xffe0) | (idx & 0x1f);
	REG_SET(reg, val);
	reg = RTL8367_REG_STORM_EN_BASE + type;
	reg_read_m(reg);
	en = (((uint16_t)sfr_data[2] << 8) | sfr_data[3]) | ((uint16_t)1 << port);
	REG_SET(reg, en);
	return;
#else
	__xdata uint8_t idx = STORM_METER(port, type);
	__xdata uint8_t row = (type << 1) | (port >= 5 ? 1 : 0);
	__xdata uint8_t * __xdata r = (uint8_t *)&rate;

	sfr_data[0] = 0;
	sfr_data[1] = r[2];
	sfr_data[2] = r[1];
	sfr_data[3] = r[0];
	reg_write_m(RTL837X_METER_RATE + (idx << 2));

	if (!pps) {
		sfr_data[1] = 0;
		sfr_data[2] = 0x20;
		sfr_data[3] = 0;
	}
	reg_write_m(RTL837X_METER_BURST + (idx << 2));

	if (pps)
		reg_bit_set(RTL837X_METER_MODE + ((idx >> 5) << 2), idx & 0x1f);
	else
		reg_bit_clear(RTL837X_METER_MODE + ((idx >> 5) << 2), idx & 0x1f);

	sfr_data[0] = storm_midx[row][0];
	sfr_data[1] = storm_midx[row][1];
	sfr_data[2] = storm_midx[row][2];
	sfr_data[3] = storm_midx[row][3];
	reg_write_m(RTL837X_STORM_MIDX + (row << 2));

	reg_bit_set(RTL837X_STORM_CTRL + (type << 2), port);
#endif
}


void storm_off(uint8_t port, __xdata uint8_t type) __banked
{
#if SOC_FAMILY == RTL836X
	static __xdata uint16_t reg, en;
	if (port > MACHINE_MAX_PORT || type >= STORM_TYPES)
		return;
	reg = RTL8367_REG_STORM_EN_BASE + type;
	reg_read_m(reg);
	en = (((uint16_t)sfr_data[2] << 8) | sfr_data[3]) & ~((uint16_t)1 << port);
	REG_SET(reg, en);
	return;
#else
	reg_bit_clear(RTL837X_STORM_CTRL + (type << 2), port);
#endif
}


void storm_show(void) __banked
{
#if SOC_FAMILY != RTL836X
	uint8_t i, t, idx;
#else
	static __xdata uint8_t i, t;
	static __xdata uint16_t r, lo, hi;
#endif

	for (i = MACHINE_MIN_PORT; i <= MACHINE_MAX_PORT; i++) {
		print_string("port ");
		write_char('0' + machine.log_to_phys_port[i]);
		for (t = 0; t < STORM_TYPES; t++) {
			print_string(storm_names[t]);
#if SOC_FAMILY == RTL836X
			reg_read_m(RTL8367_REG_STORM_EN_BASE + t);
			if (!((((uint16_t)sfr_data[2] << 8) | sfr_data[3]) & ((uint16_t)1 << i))) {
				print_string("off");
				continue;
			}
			r = RTL8367_REG_STORM_METER_BASE + ((uint16_t)(8 + (i << 2) + t) << 1);
			reg_read_m(r);
			lo = ((uint16_t)sfr_data[2] << 8) | sfr_data[3];
			reg_read_m(r + 1);
			hi = sfr_data[3] & 1;
			print_byte((uint8_t)(hi << 3) | (uint8_t)(lo >> 13));
			print_byte((uint8_t)(lo >> 5));
			print_byte((uint8_t)(lo << 3));
			print_string(" kbps");
#else
			if (!reg_bit_test(RTL837X_STORM_CTRL + (t << 2), i)) {
				print_string("off");
				continue;
			}
			idx = STORM_METER(i, t);
			reg_read_m(RTL837X_METER_RATE + (idx << 2));
			print_byte(sfr_data[1]); print_byte(sfr_data[2]); print_byte(sfr_data[3]);
			if (reg_bit_test(RTL837X_METER_MODE + ((idx >> 5) << 2), idx & 0x1f))
				print_string(" pps");
			else
				print_string(" kbps");
#endif
		}
		write_char('\n');
	}
}
