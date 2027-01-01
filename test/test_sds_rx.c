/*
 * test_sds_rx.c - the check of the SFP ports' 10G receivers, once a second.
 *
 * A receiver is two flags here: does a signal come in, and is there a lock on
 * it. The test calls sds_check_sfp_rx() like the main loop does, and writes
 * down in which seconds it resets which receiver.
 */
#include <stdio.h>
#include <string.h>

#include "rtl837x_common.h"
#include "rtl837x_sfr.h"
#include "rtl837x_regs.h"
#include "rtl837x_serdes.h"
#include "machine.h"

#define RX_EN_MASK (SDS_FRC_RX_EN_VAL_MASK | SDS_FRC_RX_EN_ON_MASK)

const struct machine machine = {
	.log_to_phys_port = { 0, 0, 0, 5, 1, 2, 3, 4, 6 },
	.sds_settings = { { .usage = SDS_SFP }, { .usage = SDS_SFP } },
};
struct machine_runtime machine_detected;
uint8_t sfr_data[4];
volatile uint16_t SFR_DATA_U16;

static struct { bool signal, lock; uint8_t mode; } rx[2];
static unsigned now;
static char resets[2][128];	/* the seconds in which each receiver was reset */
static char said[4096];
static int fails;

#define CHECK(cond, msg) do { \
	if (cond) printf("  ok:   %s\n", msg); \
	else { fails++; printf("  FAIL: %s (line %d; resets:%s |%s)\n", msg, __LINE__, resets[0], resets[1]); } \
} while (0)

void write_char(char c) { size_t n = strlen(said); if (n < sizeof(said) - 1) said[n] = c; }
void print_string(const char *s) { while (*s) write_char(*s++); }
void print_string_no_syslog(const char *s) { print_string(s); }
void print_byte(uint8_t b) { (void)b; }
void print_phys_port(uint8_t port) { write_char('0' + machine.log_to_phys_port[port]); }
void delay(uint16_t t) { (void)t; }
void reg_bit_clear(uint16_t reg, char bit) { (void)reg; (void)bit; }
void reg_write_m(uint16_t reg) { (void)reg; }

void reg_read_m(uint16_t reg)
{
	uint16_t v = reg == RTL837X_REG_SDS_MODES ? rx[0].mode | rx[1].mode << 5 : 0;

	sfr_data[0] = sfr_data[1] = 0;
	sfr_data[2] = v >> 8;
	sfr_data[3] = v;
}

void sds_read(uint8_t sds, uint8_t page, uint8_t reg)
{
	SFR_DATA_U16 = 0;
	if (page == 0x1f && reg == 0x15)
		SFR_DATA_U16 = rx[sds].signal ? BITU16(6) : BITU16(7);
	else if (page == SDS_PAGE_CTRL05 && reg == SDS_REG_CTRL05_10GR_STS && rx[sds].lock)
		SFR_DATA_U16 = SDS_CTRL05_10GR_STS_SYNC_OK | SDS_CTRL05_10GR_STS_LINK_OK;
}

void sds_write_v(uint8_t sds, uint8_t page, uint8_t reg, uint16_t v) { (void)sds; (void)page; (void)reg; (void)v; }

/* A reset switches the receiver off for a moment. */
void sds_modify(uint8_t sds, uint8_t page, uint8_t reg, uint16_t mask, uint16_t set)
{
	size_t n = strlen(resets[sds]);

	if (page == SDS_PAGE_FRC && reg == SDS_REG_FRC && mask == RX_EN_MASK && set == SDS_FRC_RX_EN_ON_MASK)
		snprintf(resets[sds] + n, sizeof(resets[sds]) - n, " %u", now);
}

static void run(unsigned seconds)
{
	while (seconds--) {
		now++;
		sds_check_sfp_rx();
	}
}

/* Both ports at 10G with a lock, and the clock at 0. */
static void start(void)
{
	for (uint8_t sds = 0; sds < 2; sds++) {
		rx[sds].signal = rx[sds].lock = true;
		rx[sds].mode = SDS_10GBASER;
	}
	run(1);
	now = 0;
	memset(resets, 0, sizeof(resets));
	memset(said, 0, sizeof(said));
}

int main(void)
{
	printf("[test] an SFP port's receiver has a signal and no lock\n");
	start(); rx[0].lock = false; run(330);
	CHECK(!strcmp(resets[0], " 1 2 4 8 16 32 64 128 192 256 320"), "the gap between resets doubles, up to 64 s");
	CHECK(!resets[1][0], "the other port is left alone");
	CHECK(strstr(said, "port: 5\n") && !strstr(said, "port: 6\n"), "the log names the port");

	start(); rx[1].lock = false; run(3); rx[0].lock = false; run(3);
	CHECK(!strcmp(resets[0], " 4 5") && !strcmp(resets[1], " 1 2 4"), "each port has a gap of its own");
	CHECK(strstr(said, "port: 5\n") && strstr(said, "port: 6\n"), "and the log names both");

	start(); rx[0].lock = false; run(10); rx[0].lock = true; run(1); rx[0].lock = false; run(3);
	CHECK(!strcmp(resets[0], " 1 2 4 8 12 13"), "it starts over once the lock was there");

	start(); rx[0].lock = false; run(10); rx[0].signal = false; run(1); rx[0].signal = true; run(3);
	CHECK(!strcmp(resets[0], " 1 2 4 8 12 13"), "and once the signal was gone");

	start(); rx[0].lock = false; run(10); rx[0].mode = SDS_OFF; run(1); rx[0].mode = SDS_10GBASER; run(3);
	CHECK(!strcmp(resets[0], " 1 2 4 8 12 13"), "and once the port was off or at another speed");

	start(); rx[0].lock = false; run(10); sds_pcs_config(0, SDS_10GBASER, false); memset(resets, 0, sizeof(resets)); run(3);
	CHECK(!strcmp(resets[0], " 11 12"), "and when the module is set up again");

	printf("test_sds_rx: %s\n", fails ? "FAILED" : "ALL PASSED");
	return fails != 0;
}
