# PCB-AFG-SWTG118ANS-V1.2-17459

RTL8373-based 8×2.5G PoE + 1×10G SFP+ web-managed switch, sold as the
**Horaco ZX-AFGW-SWTG218ANS-150**. This is the older revision of the board documented in
[PCB-AFGW SWTG218ANS V2.0.2](PCB-AFGW-SWTG218ANS_V2.0.2_23308.md); units with
this PCB ship with OEM firmware V100.x. It needs its own target because the LED
wiring differs from V2.0.2.

> [!NOTE]
> Searching for this switch: the label reads ZX-AFGW-SWTG218ANS-150. The V2.0.2
> board of the same switch is supported as `REALHD_PSW8_25MG` (RealHD
> PSW8-25MG). This V1.2 board ships with OEM firmware V100.x, and the V200 OEM
> firmware does not boot on it (see #725). The silkscreen between the two
> heatsinks tells the two boards apart.

> [!CAUTION]
> This device contains a mains voltage power supply, which is a potentially lethal hazard. Even after the device is unplugged, high-voltage capacitors can remain charged afterward and may still shock you. Do not attempt to open/disassemble a mains powered device unless you understand how to do so safely.

### Brands

| Brand | Type | Managed | PCB | Flash | Chip RTL |
|---|---|---|---|---|---|
| Horaco | ZX-AFGW-SWTG218ANS-150 | Yes | PCB-AFG-SWTG118ANS-V1.2-17459 | 2MB (FM25Q16A) | RTL8373 |
| XikeStor | SKS3200-8E1X-P | Yes | PCB-AFG-SWTG118ANS-V1.2-17459 | 2MB (25Q16JVSIQ) | RTL8373 |


### Label specifications

- **PCB marking**: `PCB-AFG-SWTG118ANS-V1.2-17459`, silkscreened between the two heatsinks
  (upside down when the ports face away), dated 2024-02-02. The title
  of issue #725 spells it `SWTG218ANS`; the board reads `SWTG118ANS`.
- **Ports**:
  - 8 × RJ45: 10/100/1000/2500 Mbps with PoE
  - 1 × SFP+: 1G / 2.5G / 10G
- **Power input**: internal AC power supply, 150 W for PoE AC100-240V, 150W, 802.3af/at (PoE-150W53-NN1) 
- **Stock firmware**: web-managed PoE switch, OEM V100.9.9

### Build target

```
make MACHINE=HORACO_ZX_AFGW_SWTG218ANS_150
```

### What works

- All eight RJ45 ports 2.5G, 1G, 100M
- SFP+ port with a 10G module; module detection on `GPIO30` (low with a module
  inserted, high with the cage empty)
- LEDs: green on 2.5G link/activity and amber on 1G/100M/10M link/activity per
  RJ45 port; blue on 10G and green on 2.5G/1G/100M on the SFP+ port; `SYS` LED

### Not verified

- SFP+ with 1G and 2.5G modules
- Reset button (`GPIO48`, taken over from the V2.0.2 definition)
- PoE: the PoE controller needs a firmware upload from the switch at every cold
  start, which RTLPlayground does not do on this target, so PoE stays off. See
  issue #265 / #712 for the work on PoE support.

### MokerLink POE-2G08110GS

The unmanaged **MokerLink POE-2G08110GS** (8 × 2.5G PoE, 1 × SFP+) uses this
board. Not to be confused with the POE-2G080110GS (with an extra `0`), which is
a different board ([2M-PCB51-ML-V1.1](2M-PCB51-ML-V1.1.md)).

```
make MACHINE=MOKERLINK_POE_2G08110GS
```

Differences from the Horaco build, found on a unit with the board dated
2024-02-02:

- **Flash**: 512 KB Winbond W25Q40 (`U23`). The OEM firmware is a ~80 KB
  unmanaged Realtek image without web interface. Firmware updates from the web
  interface need 1 MB and are refused: flash with a SOIC clip.
- **MAC address**: none in flash (also none in the flash security registers)
  and none on the label. RTLPlayground derives a locally administered one from
  the chip ID; a `mac` line in the configuration sets another one.
- **SFP+**: module detection is on `GPIO30`. `GPIO38` reads low with an empty
  cage on this board.
- **Reset button**: not fitted (`K1` empty), so the target has no reset pin.
- **PoE**: works on its own, as with the OEM firmware; RTLPlayground needs
  no PoE code for it. An extra MCU (`U2`, TSSOP-20 next to header `J3`, empty
  on the Horaco) is fitted, the OEM firmware never accesses the PSE, and the
  PSE does not answer on GPIO46/47. PoE can therefore not be monitored or
  switched, and the PSE firmware upload used on the Horaco does not apply.
- **Power supply**: 100 W (label), shared by the switch and PoE.

Tested: RJ45 ports 1 (1G) and 8 (2.5G), PoE (powered device on ports 1 and 8, also
after a cold start), SFP+ with a 1000BASE-T module (detect, insert/remove,
link), saving the configuration across a power cycle.

### LED configuration

Taken from the LED init routine of OEM firmware V100.9.9:

| Register | Value |
|---|---|
| `LED1_0_SET0` (0x6548) | `0x01410141` |
| `LED3_2_SET0` (0x6544) | `0x01410174` |
| `LED1_0_SET1` (0x6540) | `0x00000140` |
| `LED3_2_SET1` (0x653c), bits 15:0 | `0x0155` |
| `LED3_0_SET1` (0x6528) | bits 7:0 = 0, bits 19:16 = 0xf |
| `LED_PORT_SET_SEL` (0x654c) | SFP+ port uses LED set 1 |
| `PIN_MUX_0` | bits 27 and 29 set |
| `LED_GLB_IO_EN` (0x65dc) | bit 29 set, bit 27 clear |
| `LED_MODE` (0x6520) | bits 12:9 = 0, bits 8:5 = 7 (set in `machine_custom_init()`) |

The OEM firmware does not write `LED_GLB_MUX_1..6`, so this target keeps the
default pad mux (`led_mux_custom = 0`). The SYS LED (pad 28) is kept enabled as
on V2.0.2; the OEM LED routine does not touch it.

### Port layout

| Logical port | Physical port | Type |
|---|---|---|
| 1-8 | 1-8 | RJ45 |
| 9 | 9 | SFP+ |

### Photos

Switch Front:

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/front.jpg" width="800" />

Switch Label:

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/label.jpg" width="800" />

Internal Layout:

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/layout.jpg" width="800" />

PCB Top:

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/pcb_top.jpg" width="800" />

PCB Bottom:

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/pcb_bottom.jpg" width="800" />

MokerLink POE-2G08110GS, PCB top (`U2` fitted, `U15` empty):

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/mokerlink_pcb_top.jpg" width="800" />

MokerLink: `U2`, headers `J3` and `J4`:

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/mokerlink_u2_j3_j4.jpg" width="800" />

MokerLink: PSE `U20` (RTL8238B):

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/mokerlink_pse_u20.jpg" width="800" />

MokerLink: 512 KB flash `U23`, `U4` empty:

<img src="photos/PCB-AFG-SWTG118ANS-V1.2-17459/mokerlink_flash_u23.jpg" width="800" />
