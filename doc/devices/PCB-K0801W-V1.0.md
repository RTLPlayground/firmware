# PCB-K0801W-V1.0

First revision of the board used in the unmanaged Hisource `Hi-K0801WS` switch. Layout and part placement are nearly identical to
[PCB-K0801W-V2.0](PCB-K0801W-V2.0.md), and it uses the same board definition.

### Brands

* Hisource Hi-K0801WS

### Programming

Build with `make MACHINE=HISOURCE_HI_K0801WS_V1_0`.

Installation requires the SPI clamp, see
[flashing the ROM directly](../../README.md#5-flashing-the-rom-directly-hardware-way-but-also-only-way-to-rescue).
Clamp the flash chip (U6 on the silkscreen) and leave the switch otherwise unpowered. Pin 1 is next to the triangle.

The tested board has a BoyaMicro 25Q16BSSIG, 16 Mbit (2 MiB), 3.3 V, JEDEC ID `68 40 15`. flashrom 1.4.0 detects it as
`B.25D16A`; reading, erasing and writing worked. For flashrom, pad the image to the size of the chip with `0xff`.

<img src="photos/PCB-K0801W-V1.0/flash.jpg" width="300" />

### What works

- All eight RJ45 ports link at 1 Gbps
- 2.5 Gbps on ports 1, 3 and 8, with about 1.7 / 2.2 Gbit/s measured over SSH in each direction
- RJ45 LEDs: left (amber) at 2.5 Gbps, right (green) at 100 Mbps and 1 Gbps, matching the front panel legend
- Web interface, saving the configuration to flash, EEE settings and NTP

### Not verified

- The SFP+ port with a module inserted. With the cage empty it is correctly reported as having no module
- SFP+ LED
- 2.5 Gbps on ports 2, 4, 5, 6 and 7

### PCB overview

**Board markings**
- Top silkscreen: PCB-K0801W-V1.0 / DIP-K0801WS-V1.0

Front

<img src="photos/PCB-K0801W-V1.0/front.jpg" width="400" />

Top side

<img src="photos/PCB-K0801W-V1.0/PCB-top.jpg" width="300" />

Bottom

<img src="photos/PCB-K0801W-V1.0/PCB-bottom.jpg" width="600" />
