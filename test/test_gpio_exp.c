/*
 * test_gpio_exp.c - GPIOs on an I2C expander. rtl837x_pins.c is compiled
 * unmodified; hw_mock.c plays the I2C master and a PCA9555-style expander.
 *
 * The expander is driven from the idle hook, one transaction per call, so the
 * tests run the state machine by hand with exp_run() and check that no caller
 * of gpio_pin_test() ever touches the bus.
 */
#include <stdint.h>
#include <stdio.h>

#include "rtl837x_common.h"
#include "rtl837x_regs.h"
#define FRIENDLY_NAME "HOSTTEST"
#include "machine/machine_defs.h"
#include "hw_mock.h"
#include "support.h"

/* Declared by hand: <unistd.h> clashes with the firmware's sleep() */
extern unsigned int alarm(unsigned int);

int tests_run, tests_failed;
__xdata uint8_t sfp_buf[16];
/* timer.c needs the global tick counter; these tests never advance it, so the
 * 4 Hz poll stays armed and the state machine only does what we ask for. */
volatile __xdata uint32_t ticks;
void print_string(const char *s) { (void)s; }
void print_byte(uint8_t b) { (void)b; }

#define EXP_BUS I2CBUS(GPIO49_I2C_SDA1, GPIO48_I2C_SCL1)
#define CTRL_WRITE 0x0010250d
#define CTRL_READ  0x00102509

const struct machine machine = {
	.machine_name = FRIENDLY_NAME,
	.gpio_exp = { .addr = 0x21, .i2c = EXP_BUS, .out = { 0x1f, 0x00 }, .dir = { 0x1a, 0x00 } },
	.sds_settings[0] = { .usage = SDS_SFP, .sds_settings_t.sfp.i2c = EXP_BUS },
};

static uint8_t *exp_regs;

/*
 * Run the state machine until it has nothing left to do. Each transaction needs
 * one call to start it and one to read the result, so a small bound covers the
 * writes plus the two input samples.
 */
static void exp_run(void)
{
	for (int i = 0; i < 16; i++)
		gpio_exp_task();
}

/* A PCA9555 after power-up: all pins inputs, output latches high */
static void boot(void)
{
	hw_reset();
	exp_regs = hw_i2c_dev(EXP_BUS, 0x21);
	exp_regs[0] = exp_regs[1] = 0xff;
	exp_regs[2] = exp_regs[3] = 0xff;
	exp_regs[6] = exp_regs[7] = 0xff;
	gpio_exp_setup();
	exp_run();		/* consume the two power-up input samples */
}

static int writes_to(uint8_t reg)
{
	int n = 0;

	for (int i = 0; i < hw_i2c_count(); i++)
		if (hw_i2c_at(i)->write && hw_i2c_at(i)->reg == reg)
			n++;
	return n;
}

static void test_setup(void)
{
	boot();
	CHECK(writes_to(2) == 1 && writes_to(3) == 1 && writes_to(6) == 1 && writes_to(7) == 1,
	      "setup writes the four configuration registers once");
	CHECK(hw_i2c_at(0)->reg == 2 && hw_i2c_at(1)->reg == 3
	      && hw_i2c_at(2)->reg == 6 && hw_i2c_at(3)->reg == 7,
	      "outputs are written before directions");
	CHECK(exp_regs[2] == 0x1f && exp_regs[3] == 0x00 && exp_regs[6] == 0x1a && exp_regs[7] == 0x00,
	      "registers hold the machine's power-up values");
	CHECK(hw_i2c_at(0)->ctrl == CTRL_WRITE, "write transfer word matches the stock firmware");
}

static void exp_sample(void)
{
	/* make the 4 Hz poll due, then run one sample to completion */
	for (int round = 0; round < 2; round++) {
		ticks += GPIO_EXP_POLL_TICKS + 1;
		gpio_exp_task();	/* start the read */
		gpio_exp_task();	/* take the result */
	}
}

static void test_cached_read(void)
{
	int n;

	boot();
	n = hw_i2c_count();
	exp_regs[0] = 0xf7;
	exp_regs[1] = 0xfe;
	CHECK(hw_i2c_count() == n, "changing the expander's inputs causes no transfer");
	CHECK(gpio_exp_test(GPIO_EXP(3)), "the cache still holds the value sampled at boot");

	exp_sample();
	CHECK(!gpio_exp_test(GPIO_EXP(3)), "P0.3 low reads low after a sample");
	CHECK(gpio_exp_test(GPIO_EXP(1)), "P0.1 high reads high");
	CHECK(!gpio_exp_test(GPIO_EXP(8)), "P1.0 comes from input port 1");
	CHECK(hw_i2c_count() == n + 2, "one transfer per input port");
	for (int i = n; i < hw_i2c_count(); i++)
		CHECK(hw_i2c_at(i)->ctrl == CTRL_READ, "read transfer word matches the stock firmware");
}

/*
 * The SFP path still reads the module with a blocking transfer. If the expander
 * has one in flight, sfp_read_block() must capture its result before it programs
 * the controller, otherwise the expander would read the SFP data as its input.
 */
static void test_sfp_read_reaps_expander(void)
{
	uint8_t *eeprom;

	boot();
	exp_regs[0] = 0xf7;
	exp_regs[1] = 0xfe;
	/* a bare module EEPROM on 0x50 so the blocking read finds a device */
	eeprom = hw_i2c_dev(EXP_BUS, 0x50);
	eeprom[0] = 0x03;

	ticks += GPIO_EXP_POLL_TICKS + 1;	/* make a poll due */
	gpio_exp_task();			/* start the read: state BUSY */
	CHECK(gpio_exp_test(GPIO_EXP(8)), "the cache is untouched while a sample is pending");

	CHECK(sfp_read_block(0, 0, 1), "the SFP read goes through");
	CHECK(!gpio_exp_test(GPIO_EXP(8)), "it captured the pending expander sample first");
}

static void test_write_is_queued(void)
{
	int n;

	boot();
	n = hw_i2c_count();
	gpio_output_setup(GPIO_EXP(2), 0);
	CHECK(hw_i2c_count() == n, "output setup does not touch the bus");
	CHECK(exp_regs[2] == 0x1f, "the expander is untouched until the task runs");

	exp_run();
	CHECK(exp_regs[2] == 0x1b && exp_regs[6] == 0x1a,
	      "the queued output and direction land afterwards");
	CHECK(hw_i2c_count() == n + 2, "two transfers for the two registers");
}

static void test_write_order(void)
{
	gpio_output_setup(GPIO_EXP(1), 0);
	exp_run();
	CHECK(exp_regs[2] == 0x19 && exp_regs[6] == 0x18, "an input pin can be turned into an output");
	CHECK(exp_regs[3] == 0x00 && exp_regs[7] == 0x00, "port 1 keeps its own registers");

	gpio_output_setup(GPIO_EXP(9), 1);
	exp_run();
	CHECK(exp_regs[3] == 0x02 && exp_regs[7] == 0x00, "a port 1 pin uses registers 3 and 7");
}

static void test_level(void)
{
	boot();
	gpio_output_setup(GPIO_EXP(2), 0);
	exp_run();
	CHECK(exp_regs[2] == 0x1b, "level cleared");
	gpio_output(GPIO_EXP(2), 1);
	exp_run();
	CHECK(exp_regs[2] == 0x1f && exp_regs[6] == 0x1a, "gpio_output() sets the level of an output");
}

static void test_input(void)
{
	boot();
	gpio_input_setup(GPIO_EXP(5));
	exp_run();
	CHECK(exp_regs[6] == 0x3a, "input setup sets the direction bit");
}

static void test_missing(void)
{
	hw_reset();		/* no expander on the bus */
	gpio_exp_setup();
	exp_run();
	CHECK(gpio_exp_test(GPIO_EXP(4)), "an expander that does not answer reads high");
	CHECK(gpio_exp_test(GPIO_EXP(0)), "and so does every other pin");
}

static void test_soc_gpio(void)
{
	int n;

	boot();
	n = hw_i2c_count();
	gpio_input_setup(GPIO38);
	CHECK(hw_i2c_count() == n, "SoC GPIOs do not touch the I2C bus");
}

int main(void)
{
	alarm(10);	/* a busy-wait that never ends kills the test */
	test_setup();
	test_cached_read();
	test_sfp_read_reaps_expander();
	test_write_is_queued();
	test_write_order();
	test_level();
	test_input();
	test_missing();
	test_soc_gpio();
	printf("\n%d checks, %d failed\n", tests_run, tests_failed);
	return tests_failed != 0;
}