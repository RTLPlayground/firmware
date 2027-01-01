/*
 * test_sfp_auto.c - SFP cages without module-detect or EEPROM.
 *
 * sfp.c is compiled unmodified from the firmware tree.  sds_pcs_config()
 * records the requested SerDes mode; the MAC LINK_STS register tells the
 * probe whether it came up.  The other calls (timer, GPIO and the register
 * scratch space) use the normal host test stubs.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "rtl837x_common.h"
#include "rtl837x_regs.h"
#include "machine.h"
#include "rtl837x_pins.h"
#include "rtl837x_serdes.h"
#include "sfp.h"
#include <test/hw_mock.h>
#include <test/support.h>

#define SFP_TICK_STEP 10

const struct machine machine = {
	.machine_name = "HOSTTEST",
	.log_to_phys_port = { 0, 0, 0, 6, 1, 2, 3, 4, 5 },
	.sds_settings[0].usage = SDS_SFP,
	.sds_settings[0].sds_settings_t.sfp.pin_detect = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[0].sds_settings_t.sfp.i2c = GPIO_NA,
	.sds_settings[1].usage = SDS_SFP,
	.sds_settings[1].sds_settings_t.sfp.pin_detect = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.pin_los = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
	.sds_settings[1].sds_settings_t.sfp.i2c = GPIO_NA,
};
struct machine_runtime machine_detected = { .isRTL8373 = 0 };

volatile uint32_t ticks;

static uint8_t current_mode[2];
static unsigned config_calls[2];

void print_byte(uint8_t b)
{
	static const char hex[] = "0123456789abcdef";
	write_char(hex[b >> 4]);
	write_char(hex[b & 0xf]);
}

void print_phys_port(uint8_t port)
{
	write_char(machine.log_to_phys_port[port] + '0');
}

/* gpio_pin_test() lives in rtlplayground.c on the target.  The fixed-rate
 * path below never reaches it (pin_detect is GPIO_NA), but the other path in
 * handle_sfp() still references it. */
bool gpio_pin_test(uint8_t pin)
{
	(void)pin;
	return true;
}

void sds_pcs_config(uint8_t sds, enum sds_modes interface, bool en_inband)
{
	(void)en_inband;
	current_mode[sds] = (uint8_t)interface;
	config_calls[sds]++;
}

static void link_set(uint8_t sds, bool up)
{
	uint8_t port = sds ? MAC_SDS1 : MAC_SDS0;
	uint32_t v = hw_reg_get(RTL837X_REG_LINKS_STS);
	uint32_t bit = 1UL << (8 * (2 - (port >> 3)) + (port & 7));

	if (up)
		v |= bit;
	else
		v &= ~bit;
	hw_reg_set(RTL837X_REG_LINKS_STS, v);
}

static void world_reset(void)
{
	hw_reset();
	out_reset();
	ticks = 0;
	sfp_pins_last = 0x33;
	memset(current_mode, 0, sizeof(current_mode));
	memset(config_calls, 0, sizeof(config_calls));
	sfp_speed[0] = sfp_speed[1] = SFP_SPEED_AUTO;
	setup_sfp_gpio();
}

static void at(unsigned long t)
{
	ticks = t;
	handle_sfp();
}

static void expect_mode(uint8_t sds, uint8_t mode, const char *what)
{
	CHECK(current_mode[sds] == mode, what);
}

/*
 * Walk the probe through its steps up to the capped interval.  One
 * handle_sfp() call advances at most one mode, so the test has to visit
 * each expiry instead of jumping to the end of the timeline.
 */
static void reach_capped_probe(void)
{
	world_reset();
	at(1000);
	at(2000);
	at(3000);
	at(5000);
	at(7000);
	at(9000);
	at(13000);
	at(17000);
	at(21000);
	at(29000);
	at(37000);
	at(45000);
	expect_mode(0, SDS_10GBASER, "the probe reaches 10GBASE-R with a 60 s interval");
}

static void test_probe_sequence(void)
{
	printf("[test] no-detect SFP probes 10GBASE-R -> 2500BASE-X -> 1000BASE-X\n");
	world_reset();
	expect_mode(0, SDS_10GBASER, "SDS0 starts in 10GBASE-R");
	expect_mode(1, SDS_10GBASER, "SDS1 starts in 10GBASE-R");
	CHECK(config_calls[0] == 1 && config_calls[1] == 1,
	      "each lane is configured once at setup");
	CHECK((sfp_pins_last & 0x03) == 0 && (sfp_pins_last & 0x30) == 0,
	      "no-detect cages report present");

	at(999);
	expect_mode(0, SDS_10GBASER, "before 5 s the mode is unchanged");
	at(1000);
	expect_mode(0, SDS_2500BASEX, "after 5 s without link it tries 2500BASE-X");
	at(1999);
	expect_mode(0, SDS_2500BASEX, "2500BASE-X is given a full 5 s");
	at(2000);
	expect_mode(0, SDS_1000BASEX, "after another 5 s it tries 1000BASE-X");
	at(3000);
	expect_mode(0, SDS_10GBASER, "after another 5 s it wraps to 10GBASE-R");
	at(4999);
	expect_mode(0, SDS_10GBASER, "after a full pass the next wait is 10 s");
	at(5000);
	expect_mode(0, SDS_2500BASEX, "after 10 s it tries 2500BASE-X again");
	at(6999);
	expect_mode(0, SDS_2500BASEX, "2500BASE-X is given the longer 10 s");
	at(7000);
	expect_mode(0, SDS_1000BASEX, "then 1000BASE-X");
	at(8999);
	expect_mode(0, SDS_1000BASEX, "1000BASE-X also gets 10 s");
	at(9000);
	expect_mode(0, SDS_10GBASER, "then it wraps again");
	at(12999);
	expect_mode(0, SDS_10GBASER, "the next wait doubles to 20 s");
	at(13000);
	expect_mode(0, SDS_2500BASEX, "after 20 s it tries 2500BASE-X");
}

static void test_backoff_caps_at_60s(void)
{
	printf("[test] the probe interval doubles up to 60 s\n");
	reach_capped_probe();
	at(56999);
	expect_mode(0, SDS_10GBASER, "a capped 60 s wait has not expired yet");
	at(57000);
	expect_mode(0, SDS_2500BASEX, "after 60 s it tries 2500BASE-X");
	at(69000);
	expect_mode(0, SDS_1000BASEX, "each mode then gets 60 s");
	at(81000);
	expect_mode(0, SDS_10GBASER, "and the cycle repeats");
	at(93000);
	expect_mode(0, SDS_2500BASEX, "without growing past 60 s");
}

static void test_link_resets_backoff(void)
{
	printf("[test] a link puts the probe back on the 5 s interval\n");
	reach_capped_probe();
	link_set(0, true);
	at(50000);
	expect_mode(0, SDS_10GBASER, "a linked 10GBASE-R lane is not changed");
	link_set(0, false);
	at(50999);
	expect_mode(0, SDS_10GBASER, "the 5 s retry interval is still running");
	at(51000);
	expect_mode(0, SDS_2500BASEX, "a link drop retries after 5 s, not 60 s");
}

static void test_restart_resets_backoff(void)
{
	printf("[test] sfp_auto_restart and manual rates reset the backoff\n");
	reach_capped_probe();
	sfp_auto_restart(0);
	at(45999);
	expect_mode(0, SDS_10GBASER, "after a restart the 5 s wait has not expired");
	at(46000);
	expect_mode(0, SDS_2500BASEX, "after 5 s the restarted probe moves on");
}

static void test_link_stops_probe_and_rearms_timer(void)
{
	printf("[test] a linked mode stops probing and a link dip waits 5 s\n");
	world_reset();
	link_set(0, true);
	/*
	 * The link is up long after the boot timeout.  A linked port must stay
	 * in its mode, and the timer must be rearmed so a brief drop retries the
	 * same mode for a full probe interval instead of jumping immediately.
	 */
	at(50000);
	expect_mode(0, SDS_10GBASER, "a linked 10GBASE-R lane is not changed");
	unsigned calls = config_calls[0];
	at(60000);
	expect_mode(0, SDS_10GBASER, "it stays in 10GBASE-R while link is up");
	CHECK(config_calls[0] == calls, "no further probe while link is up");

	link_set(0, false);
	at(60010);
	expect_mode(0, SDS_10GBASER, "a link drop retries the same mode first");
	at(60999);
	expect_mode(0, SDS_10GBASER, "the retry interval is still 5 s");
	at(61000);
	expect_mode(0, SDS_2500BASEX, "only after 5 s does it fall back");
}

static void test_manual_rate(void)
{
	printf("[test] manual rate holds; auto restarts at 10GBASE-R\n");
	world_reset();
	sfp_speed[0] = SFP_SPEED_1G;
	at(10000);
	expect_mode(0, SDS_1000BASEX, "SFP_SPEED_1G selects 1000BASE-X");
	link_set(0, true);
	at(50000);
	expect_mode(0, SDS_1000BASEX, "manual 1G does not auto-probe");
	sfp_speed[0] = SFP_SPEED_AUTO;
	sfp_auto_restart(0);
	expect_mode(0, SDS_10GBASER, "AUTO restarts at 10GBASE-R even from a linked 1G mode");
	at(50010);
	expect_mode(0, SDS_10GBASER, "the restarted 10G probe has its own 5 s timer");
}

static void test_no_eeprom(void)
{
	printf("[test] an SFP with i2c = GPIO_NA does not touch the I2C master\n");
	world_reset();
	unsigned long reads = hw_reads;
	CHECK(!sfp_read_block(0, 11, 2), "the EEPROM read reports failure");
	CHECK(hw_reads == reads, "and does not issue a register transaction");
}

int main(void)
{
	test_probe_sequence();
	test_backoff_caps_at_60s();
	test_link_resets_backoff();
	test_restart_resets_backoff();
	test_link_stops_probe_and_rearms_timer();
	test_manual_rate();
	test_no_eeprom();
	printf("%d checks, %d failed\n", tests_run, tests_failed);
	return tests_failed ? 1 : 0;
}
