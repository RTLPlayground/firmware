# S1506FX VER.A

Documentation for the H3C S1506FX, a managed 4 + 2 switch. The PCB is
silkscreened `S1506FX VER.A` on the component side.

### Brands

| Brand | Type | Managed | PCB | Flash | Chip RTL |
|-------|------|---------|-----|-------|----------|
| H3C | S1506FX | Yes | S1506FX VER.A | Winbond W25Q32JV (4 MiB) | 8372N |

### What works

- all four 2.5GBASE-T RJ45 ports link at 2.5G; the blue LINK/ACT LED was
  verified on all four ports. Copper 1G, 100M and 10M links were also verified,
  with the correct green low-speed LEDs
- both SFP+ cages link at 10G in 10GBASE-R mode; 1G modules also link at
  1000BASE-X on both cages
- per-port LEDs: copper green = 1G/100M/10M, copper blue = 2.5G,
  one green LED per SFP+ cage
- Web UI, configuration save, reboot and the Web firmware update path

### Not verified

- 2.5G SFP modules: the auto probe tries 2500BASE-X, but only 10G and 1G
  modules were tested
- 100M SFP modules are not supported; the fallback modes are 10GBASE-R,
  2500BASE-X and 1000BASE-X
- SFP detect, LOS and module EEPROM: those pins were not identified, so both
  cages use `SDS_SFP` with `pin_detect`, `pin_los`, `pin_tx_disable` and `i2c`
  set to `GPIO_NA`. There is no module-detect, hot-plug or EEPROM/DDM support
- the front Reset button is hard-wired to the SoC and only reboots it: a short
  press and a 10 second hold both reboot, and the saved startup configuration
  survives. It is not a readable GPIO, so `reset_pin` is `GPIO_NA` and there
  is no button-driven factory reset

### Build target

```
make MACHINE=H3C_S1506FX
```

### Ports

```text
physical 1-4    -> logical 4-7
SFP 5 (left)    -> physical 5, logical 8, SDS1
SFP 6 (right)   -> physical 6, logical 3, SDS0
```

Both SFP+ lanes use `SDS_SFP` with no module-detect, LOS, TX-disable or EEPROM
wiring. `pin_detect = GPIO_NA` makes the SFP poll assume a module is fitted;
the auto probe starts at 10GBASE-R. If the lane has no link, it tries
2500BASE-X and 1000BASE-X and stays on the first mode that links. A 10G module
and a 1G module were verified on both cages. A 5GBASE-T module
negotiates its 5G copper link internally; the host side remains 10GBASE-R, and
this SoC has no 5GBASE-R SerDes mode to add to the fallback list. The stock
firmware writes
`CFG_PHY_TX_POLARITY_SWAP` (0x0A94) = 0x596A unconditionally for the internal
PHYs; the board definition repeats that write in `machine_custom_init()`.
The MDI setting is `0x0A90[3:0] = 0x0C`: ports 1/2 straight, 3/4 swapped.

Because the cages use `SDS_SFP`, `SMI_MAC_TYPE` already treats them as non-PHY
ports. Otherwise the SDS0/MAC3 link is not reported and SFP6 stays down in the
Web UI and its LED stays off. The `sfp [<PORT> [10g|2g5|1g|100m|auto]]` command
can still force a rate or return to automatic probing at 10GBASE-R.

### LEDs

Each copper port has two LEDs: the left green LED is the low-speed
1G/100M/10M indicator and the right blue LED is 2.5G. The two SFP+ cages have
one green LED each, and SYS is always on.

The 10 port LEDs were mapped with a GPIO walk (all active low):

| GPIO | LED | GPIO | LED |
|---:|---|---:|---|
| 1 | copper 1 blue | 5 | copper 1 green |
| 4 | copper 2 blue | 8 | copper 2 green |
| 6 | copper 3 blue | 10 | copper 3 green |
| 9 | copper 4 blue | 24 | copper 4 green |
| 2 | SFP 5 green | 25 | SFP 6 green |

Logical ports 4-7 use LED set 0; logical ports 3 and 8 use set 1. The
`LED_GLB_IO_EN` and `LED_GLB_ACTIVE` values need all usable bits set, as on
MD09HT; without those two writes the LEDs only flash during traffic and do
not show a solid link. `LED_MODE` keeps the upstream default 0x21e6b0.

### Flash

The fitted flash is a Winbond `W25Q32JV` (4 MiB). The factory MAC is stored at
`0x1FC000` and matches the printed label. The Web firmware update stages a
temporary image at `0x80000`.

### Device

<img src="photos/S1506FX_VER.A/device-front.jpg" width="600" />

The front panel labels the four RJ45 ports `1`-`4` and the two SFP+ cages
`5` and `6`; the voltage input is 12 V DC.

### PCB overview

Top side, with the `S1506FX VER.A` silkscreen:

<img src="photos/S1506FX_VER.A/PCB-top.jpg" width="600" />

Bottom side:

<img src="photos/S1506FX_VER.A/PCB-bottom.jpg" width="600" />

### Hardware notes

- RTL8372N (register 0x0004 reads `0x83727000`)
- 4 x 2.5GBASE-T RJ45 + 2 x SFP+
- 12 V / 1 A external supply
- Winbond W25Q32JV, 4 MiB
- front Reset button is hard-wired to the chip reset
- the SoC is under the heatsink on the top side
