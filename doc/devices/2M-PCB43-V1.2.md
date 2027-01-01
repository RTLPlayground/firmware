# 2M-PCB43-V1.2

This board is documented together with the V2.1 board. See
[2M-PCB43-V2.1](2M-PCB43-V2.1.md) for the full documentation (brands, targets, photos,
connectors, GPIO map and LEDs).

## Measured on a V1.2 board

On a `KP-9000-6XHML-X2`:

- **RX-LOS:** only port 6's cage has it, on `GPIO37`, which goes low with a DAC or a linked
  copper module in the cage. With the same two in port 5's cage no GPIO input changes but the
  module detect, `GPIO50`. `GPIO10` is LED pad `0a`, port 5's LED 1.
- **P LED:** not on any LED pad of the switch chip. It stays lit while `GPIO0` to `GPIO29` and
  `GPIO36` are driven low and high. So it can't show the states of `SYS_LED`, `GPIO28`.
