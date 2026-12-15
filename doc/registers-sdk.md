# RTL8372/RTL8373 registers: Realtek SDK names

Register and field names from the Realtek RTL8373 SDK, compared with
[registers.md](registers.md). Kept apart on purpose: the SDK is written for
the RTL8373 driven from a host CPU, and it does not match the RTL8372 in
every detail (see 0x0f64 below). An entry moves to registers.md once it is
tested on hardware.

Source: `src/rtl8372/dal/rtl8373/rtl8373_reg_definition.h` (about 1600
registers, every field named) and the `dal_rtl8373_*.c` drivers in
https://github.com/JiaY-shi/rtl83xx. The same SDK is in
https://github.com/RuijieNetworksCommunity/rtl837x-gsw-driver
(`src/rtk-api/dal/rtl8373/`).

Of the about 190 addresses in registers.md and `rtl837x_regs.h`, 152 are in
the SDK. The rest are PHY registers, values, or the middle of an SDK array.

Marks:

| Mark | Meaning |
|---|---|
| **read** | Read on hardware; the value fits the SDK fields |
| **SDK wrong** | Hardware disagrees with the SDK |
| **SDK** | Name and fields from the SDK only |

## Tested on the REM-8x

Both switches are RTL8372N, read 2026-12-09 with `regget` (High via `peer
regget`). 0x0f64/0x0f68, 0x7880, 0x0004, 0x6344, 0x1250, 0x0024 and 0x7124 are
in registers.md now.

| Address | Ours | SDK | Result | |
|---|---|---|---|---|
| 0x0f64 / 0x0f68 | `STAT_V_HIGH` / `STAT_V_LOW` | `INDIRECT_ACCESS_CNT_L` / `_CNT_H` | After `STAT_GET` of counter 0 on Low's port 3 (backplane, busy): 0x0f68 = 0x0120f6d6, 0x012103fb, 0x012112f6 two seconds apart, 0x0f64 = 0. The low word is in 0x0f68, as in registers.md: the SDK names are swapped | **SDK wrong** |
| 0x7880 | — (guess: RX write slot) | `NIC_TX_BUFF_AVAIL`, 10:0 `FREE_SPACE` | 0x2ff on both chips, idle, while `CPU_RX_CURR_PKT` (0x787c) was 0x35e / 0x126. 0x2ff is the whole TX ring: `NIC_RXBUFF_RX` ends at 0x4ff, `NIC_BUFFSIZE_TX` at 0x7fe. So it is free TX space in 8-byte slots, not the RX write slot | read |
| 0x0004 | `REG_CHIP_ID` | `MODEL_NAME_INFO`: 31:16 `RTL_ID`, 15:11 `MODEL_CHAR_1ST`, 10:6 `MODEL_CHAR_2ND`, 5:4 `TEST_CUT`, 3:0 `RTL_VID` | 0x83727000: 0x8372, first letter 14 = "N" (A = 1), no second letter, cut 0, version 0. This is the "15:8 = 0x70 on N parts" in registers.md | read |
| 0x6344 + 4 × port | `REG_MAC_FORCE_MODE` | `MAC_FORCE_MODE_CTRL0`: 0 `MAC_FORCE_EN`, 1 `FORCE_LINK_EN`, 2 `DUP_SEL`, 6:3 `SPD_SEL`, 7 `TX_PAUSE_EN`, 8 `RX_PAUSE_EN`, 9 `SMI_FORCE_FC_EN`, 10 `MEDIA_SEL`, 11 `FORCE_BYP_LINK` | Ports 0-8 0x194: full duplex, speed 2, TX and RX pause, not forced. CPU (0x6368) 0x197: the same, forced with link. Speed 2 = 1G, the code `REG_LINKS` reads for the CPU port | read |
| 0x6040 | `REG_HW_CONF` | `DW8051_CFG`: 0 `DW8051_READY`, 1 `ACS_IROM_ENABLE`, 3:2 `IROM_MSB`, 5:4 `DW8051_RATE`, 7 `RRCP_MDOE`, 8 `SPIF_CK2`, 9 `VIAROM_WRITE_EN`, 10 `CPUIDL_ENR`, 11 `CPUIDL_EXT`, 12 `NIC_EN` | 0x1101: ready, fast SPI, NIC on, 125 MHz. Same as registers.md (5:4 divider, 8 fast SPI, 12 NIC) | read |
| 0x1250 + (port << 8) | `RTL8373_REG_MAC_L2_PORT_MAX_LEN` | `MAC_L2_PORT_MAX_LEN_CTRL`: 13:0 `MAX_LEN_100M_10M_SEL`, 27:14 `MAX_LEN_1G_2P5G_5G_10G_SEL`, 28 `MAX_LEN_TAG_INC` | 0x0fffffff: both fields 0x3fff. So 13:0 is the limit at 10/100M and 27:14 the one at 1G and up, which is why the `mtu` command must write both | read (which field applies at which speed: SDK) |
| 0x0024 | `REG_RESET` | `RST_GLB_CTRL_0`: 0 `SW_CHIP_RST`, 1 `SW_Q_RST`, 2 `SW_NIC_RST`, 3 `SW_SERDES_RST`, 4 `DW8051_RST`, 5 `SW_RST`, 6 `SDS_REG_RST`, 10:7 `GPHY_EN`, 11 `CFG_EN_8051` | 0xf80: the four internal PHYs enabled, 8051 enabled. Bits 0 and 2 agree with registers.md | read |
| 0x0408 | — | `MAC_SLV_TIMEOUT`: 29:16 `I2C_TIMEOUT_SET`, 15 `I2C_TIMEOUT_FLAG`, 14:1 `SPI_TIMEOUT_SET`, 0 `SPI_TIMEOUT_FLAG` | 0x3fff7ffe: both timeouts at their maximum, no flag. Timeout of the I2C slave interface, which the REM-8x peer link uses | read |
| 0x7124 + 4 × port | — (trace: 0x1032 / 0x1050) | `FC_PORT_ACT_CTRL`: 11:0 `ALLOW_PAGE_CNT`, 12 `ACT` | Ports 0-8 0x1032, CPU port (0x7148) 0x1050: flow control on, 50 / 80 buffer pages allowed per port. The RTL8373 init writes 0x1050 everywhere | read |

## SDK names for registers in registers.md

Not tested. Where registers.md has only a trace or a guess, the SDK field
names explain it.

| Address | Ours | SDK name and fields | Adds |
|---|---|---|---|
| 0x000c | `REG_CHIP_INFO` | `CHIP_INFO`: 15:0 `RL_ID`, 19:16 `CHIP_INFO_EN`, 23:20 `BO_CHIP_MODE_RO`, 27:24 `MCID`, 31:28 `RL_VID` | The 0xa written to 19:16 is `CHIP_INFO_EN`; with it set the ID and version read. Locked it reads 0x00200000 here |
| 0x02f4 / 0x02f8, 0x06f4 / 0x06f8 | (scratch), `REG_SEC_COUNTER(2)` | `TM0_CTRL_DUMY_0/1`, `MIB_0_DUMY_0/1`: 31:0 `DUMMY_REGISTER` | Scratch registers. Fits "not a counter: a 32-bit store" |
| 0x0414 | `REG_I2C_MST_IF_CTRL` | `I2C_MST_IF_CTRL`: 5:0 `I2C_OPEN_DRN_SDA_1`, 10:6 `I2C_OPEN_DRN_SCK_1`, 12:11 `CFG_WAIT_SCK_MODE_1`, 16:13 `CFG_SCK_I_DLY_1`, 17 `CFG_DATA_HOLD_TIME_1` | Open-drain per SDA/SCL line, clock stretching, delays. Reads 0 |
| 0x0418 | `REG_I2C_CTRL` | `I2C_MST1_CTRL1`: also 22 `READ_MODE` | As registers.md, plus bit 22 |
| 0x041c | `REG_I2C_CTRL2` | `I2C_MST1_CTRL2`: 1:0 `SCL_FREQ`, 3 `TBUF_DELAY`, 5:4 `BYTE_TO_BYTE_DLY`, 9:6 `DRV_ACK_DLY`, 13:10 `CHK_ACK_DLY`, 14 `I2C_RESET`, 15 `I2C_MST_CODE`, 18:16 `MST_CODE` | 1:0 is the clock, as measured. Bit 14 may reset a hung master |
| 0x0a90 | `CFG_PHY_MDI_REVERSE` | `CFG_PHY_MDI_REVERSE`: bit n `Pn_MDI_REVERSE`, bit 4 + n `Pn_PHY_R_FRC` | Per internal PHY. 0xc = PHYs 2 and 3 reversed |
| 0x0a94 | `CFG_PHY_TX_POLARITY_SWAP` | One nibble per internal PHY, `Pn_TX_POLARITY_SWAP` | 0x596a on both REM-8x chips |
| 0x0b7c | (bit 5 set at init) | `RS_LAYER_CONFIG`: 0 `RS_LINK_FAULT_LINT_OFF`, 1 `_REMOTE_OFF`, 2 `_LOCAL_OFF`, 3 `RS_PASS_FAULT2MAC`, 4 `RS_SEQ_CONV`, 5 `RS_LINK_FAULT_INDI_OFF`, 6 `RS_FB_ON`, 7 `RS_BYPASS` | Bit 5 turns off the link fault indication. Reads 0xf8 here |
| 0x1074 | `RTL8373_RLDP_TIMER` | `PERIOD_CTRL`: 15:0 `PERIOD_CHK`, 31:16 `PERIOD_LOOP` | The two halves are the check and loop periods |
| 0x125c + (port << 8) | `EEE_CTRL_BASE` | `EEE_CTRL`: 0 `EEE_PORT_RX_EN`, 1 `EEE_PORT_TX_EN`, 2 `EEE_TX_STS`, 3 `EEE_RX_STS` | Bits 2-3 are status |
| 0x4e30 / 0x4e34 | `VLAN_L2_LRN_DIS_0/1` | `VLAN_L2_LRN_DIS`: 0 `VALID`, 12:1 `VID`, 13 `ACT` | Two entries, each turns learning off for one VLAN. The guess was right |
| 0x4f1c | `RMA_CONF` (guess: RMA entry 20) | `RMA_CFG`: 2:0 `RMA_TRAP_PRI`, 3 `LLDP_EN` | Global RMA settings, not an entry |
| 0x4f80 | `L2_LRN_PORT_CONSTRT_ACT` | 1:0 `LRN_ACT` | One action for all ports. Answers the "probably port 0's action only" entry under Known problems |
| 0x529c | `IGMP_ROUTER_PORT` | 9:0 `STIC_PMSK`, 25:16 `ALLOW_DYN_ROTR_PMSK` | Static router ports; ports allowed to become dynamic router ports. Fits the guess for 31:16 |
| 0x5350 | `L2_CTRL` | 2:0 `AGE_TIMER`, 3 `LUT_IPMC_HASH`, 4 `LINKDOWN_AGEOUT`, 5 `LUTCAM_DISABLE`, 7:6 `HASH_FULL_ACT`, 8 `CFG_LOOKUP_HIT_ISO_ACT`, 11:9 `TRAP_PRI`, 14:12 `MUL_TRAP_PRI`, 16:15 `CPU_PMSK` | Reads 0x17007 |
| 0x5f84 | `ISR_SW_INT_MODE` (0x42, unknown) | 0 `SW_INT_OD`, 2:1 `SW_INT_MODE`, 5:3 `SW_INT_PULSE_INTERVAL`, 6 `SWITCH_IE`, 7 `INTP_OUT_SDS_CTRL` | 0x42 = switch interrupt enabled, mode 1 |
| 0x5fd4 | (bits 19, 20 set at init) | `MAC_L2_GLOBAL_CTRL0`: 4:0 / 9:5 `LIMIT_IPG_CFG_10M_100M` / `_1G_2P5G`, 10 `IOL_MAX_LEN_EN`, 11 `IOL_LEN_ERR_EN`, 13:12 `LIMIT_PFC_EN`, 14 `FWD_PFC_EN`, 16:15 `CRC_CPU_RC_EN`, 18:17 `LIMIT_PAUSE_EN`, 19 `FWD_UNKN_OPCODE_EN`, 20 `FWD_INVLD_MAC_CTRL_EN`, 21 `FWD_PAUSE_EN` | Bits 19 and 20 forward MAC control frames with an unknown opcode or an invalid address. Reads 0x1a914a |
| 0x6520 | `REG_LED_MODE` | `LED_GLB_CTRL`: 4:3 `PWR_ON_BLINK_SEL`, 8:5 `STP1_PWR_ON_LED`, 12:9 `STP2_PWR_ON_LED`, 13 `POB_EN`, 14 `FIB_UNIDIR_LED_EN`, 15 `SYS_LED_EN`, 17:16 `SYS_LED_MODE`, 18 `LED_LOAD_EN`, 23:21 `BLINK_TIME_SEL` | The "two 4-bit mode fields" are the power-on LED steps |
| 0x6720 | `REG_CPU_TAG` | 0 `INT_CPUTAG_EN`, 1 `EXT_CPUTAG_EN`, 9:8 `INT_CPUTAG_INSERTMOD`, 11:10 `EXT_CPUTAG_INSERTMOD` | Separate internal / external CPU tag settings. Reads 0x401 |
| 0x785c | `REG_RX_CTRL` | `NIC_RX_CTRL`: 0 `RX_EN`, 1 `RMCRC_EN`, 2 `RCRCEPE`, 3 `RL3CEPE`, 4 `RL4CEPE`, 9:8 `RXPPS`, 10 `RXMPE`, 11 `RXBPE`, 12 `ARPPE`, 13 `RXAPE`, 14 `HFPPE`, 15 `HFMPE`, 17:16 `RXMTU`, 18 `RXPAD`, 31:24 `RXFST` | Accept filters by frame type. Reads 0x0400201b |

Everything else in registers.md has the same meaning in the SDK. The
per-port strides of the SDK (`+ (port << 8)`, `+ (port << 10)`,
`+ 4 × (port / 10)` …) agree with ours.

## Blocks registers.md does not cover

SDK names only; addresses from the RTL8373 SDK. Whether a block exists on
the RTL8372 is not known unless noted.

| Block | Addresses | Notes |
|---|---|---|
| PTP clock | 0x7C00-0x7CFF, 0x7EB4, 0x7EB8 | Time read/write/adjust (0x7C74 `PTP_TIME_CRTL`: 1:0 command, 2 execute), trigger operation on PTP_SYNC (0x7CAC: 6:4 START / LATCH / STOP / CMD_EXEC / FREQ_APPLY, 3 rising, 2 falling), PPS output (0x7CB0), clock output (0x7CA0), clock source (0x7CCC), TX time stamp FIFO (0x7CB4), interrupts (0x7CC4). 0x7EB4: 10 `TIMER_GPIO_OE`, 9 `SELF_GPI`, 8 `TIMER_GPO`. Starting the clock with 0x7CAC = 8, 0x7EB4 = 0x200 then 0x300 works on RTL8372 and RTL8373 (RTLPlayground PR #879). All read 0 on the REM-8x |
| I2C / MDIO / SPI slave | 0x0404 `I2C_SLV_CTRL`, 0x0408, 0x040C `MAC_IF_CTRL`, 0x0410 `SLV_MDX_CTRL` | Settings of the management slave interfaces; 0x040C 1:0 `REG_IF_SEL` selects which |
| SPI master | 0x0434-0x043C, data 0x04F0 + 4 × n | `SPI_CTRL0/1`, `SPI_ADDR`, `SPI_DATA` |
| SerDes indirect read | 0x03FC `SDS_INDACS_RD` | Read data for `SDS_INDACS_CMD` |
| Crystal | 0x0038 `CFG_XTAL` | Reference buffer settings; reads 0xec |
| Pad drive and slew | 0x7F68-0x7F7C `IO_DRVING_0..2`, `IO_SLEW_0..2` | One bit per pad |
| eFuse | 0x7FE0-0x8098 | `EFUSE_ACCESS_EN`, `_AUTOLOAD_CTRL`, `_ACCESS_CTRL`, `_WDATA_CTRL` … |
| Interrupts | 0x5F34-0x5F54 `IMR_INT_*`, 0x5F7C-0x5FA8 `ISR_INT_*` | Masks and status besides link change: GPHY, learn overflow, loop, WOL … |
| Packet generator | 0x0990-0x0A28 `PKTGEN*` | Per internal PHY |
| ACL | 0x4810-0x4BFC | `ACL_CTRL`, `ACL_GPIO_CTRL`, `ACL_PORT_EN` … |
| Flow control | 0x1CE4, 0x452C, 0x50F4, 0x511C, 0x7124 … | Page counters and thresholds |
| MACsec | 0xC0F0-0xDAD0 | About 290 registers, named for port 4 (`*_PORT4`) |
| Counters | 0x0710-0x07DC `PHYn_RX_MIB_CNTR*`, 0x0810 … `SDS_CH0_RX_MIB_CNTR*` | Per internal PHY and SerDes |
