# MokerLink 2G08110GT (Hasivo S1100P-8GT-1XGT V1.01)

RTL8373 switch with 8 × 2.5G RJ45 ports and 1 × 10G RJ45 port. 2 MB flash
(FM25Q16A), no PoE. Input is 12 V DC, 2 A.

The PCB is marked `hasivo S1100P-8GT-1XGT V1.01`.

## Build

```
make MACHINE=MOKERLINK_2G08110GT CI=1
```

## Port mapping

| Front port | ASIC MAC | Interface | PHY address |
|------------|----------|-----------|-------------|
| 1–8 | 0–7 | RJ45 2.5G | 0–7 |
| 9 | 8 | RJ45 10G (SDS1, RTL8261BE driver) | 16 |

The PHY addresses are those of the stock firmware: register `0x644c` reads
`0x0a418820` and `0x6450` reads `0x000040e6`.

## LEDs

Each port has a green LED on the right and a two-colour LED on the left.

| Port | Right | Left |
|------|-------|------|
| 1–8 | Green: link and activity at any speed | Yellow: 2.5G, green: 1G, off: 100M/10M |
| 9 | Green: link and activity at any speed | Orange/yellow: 10G, green: 5G/2.5G, off: 1G and below |

The 1G and 2.5G colours of ports 1–8 and the 10G colour of port 9 were seen on
the device. The other states follow from the LED conditions of the stock
firmware.

LED pin `3n+m` belongs to port `n+1`, LED function `m`, which is the default
LED mux. The left LED sits between the pins of functions 1 and 2: it is off when
both have the same level, and the colour depends on which one is low.

`LED_GLB_ACTIVE` (`0x65d8`) keeps its default `0x3ffbedff`. The right LEDs of
ports 4, 5 and 7 are active high, the others active low.

## Board signals

| Function | GPIO |
|----------|------|
| Reset button | 54 |
| System LED | 28 |

The `U`/`M` (unmanaged/managed) switch on the front is not used by
RTLPlayground.

## Flash

The factory MAC address is at `0x1FC000`. Keep that area when writing the flash
with a programmer: erasing the whole chip removes the address.

The stock console runs at 57600 baud.

## Photos

![Front](photos/S1100P-8GT-1XGT_V1.01/front.jpg)

![PCB top](photos/S1100P-8GT-1XGT_V1.01/pcb_top.jpg)

![PCB bottom](photos/S1100P-8GT-1XGT_V1.01/pcb_bottom.jpg)
