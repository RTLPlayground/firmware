#include "rtl837x_common.h"
#include "rtl837x_sfr.h"
#include "rtl837x_regs.h"
#include "rtl837x_trap.h"

#pragma codeseg BANK2
#pragma constseg BANK2

extern __xdata uint8_t sfr_data[4];

void trap_init(void) __banked
{
#if SOC_FAMILY == RTL836X
	REG_SET(RTL8367_REG_RMA_LLDP_EN, 0x0001);
	REG_SET(RTL8367_REG_RMA_LLDP, 0x0000);
#else
	REG_SET(RTL837X_EXT_CPU_CTRL, CPU_LOGICAL_PORT);
#endif
}

void trap_rma_set(uint16_t reg, uint8_t act) __banked
{
#if SOC_FAMILY == RTL836X
	static __xdata uint16_t r, op;
	op = ((uint16_t)((act & RTL837X_RMA_ACT_MASK) >> 4)) << 7;
	if (reg == RTL837X_RMA0_CONF)
		r = 0x0800;
	else if (reg == RTL837X_RMA2_CONF)
		r = 0x0802;
	else if (reg == RTL837X_RMA0E_CONF)
		r = RTL8367_REG_RMA_LLDP;
	else
		return;
	reg_read_m(r);
	REG_SET(r, ((((uint16_t)sfr_data[2] << 8) | sfr_data[3]) & ~0x0180) | op);
	if (reg == RTL837X_RMA0E_CONF) {
		reg_read_m(0x080e);
		REG_SET(0x080e, ((((uint16_t)sfr_data[2] << 8) | sfr_data[3]) & ~0x0180) | op);
	}
#else
	reg_read_m(reg);
	sfr_data[3] = (sfr_data[3] & ~RTL837X_RMA_ACT_MASK) | act;
	reg_write_m(reg);
#endif
}
