# CLI command reference

The primary means of configuration on the switches is through the WebUI, however
this CLI is what actually changes the configuration

## Conventions

- `<port>` is a front-panel port number (a single digit, 1-9).
- `<lag>` is a LAG group, 1-4.
- `<vlan>` is a VLAN ID, 1-4094.

## Top-level commands

| Command | Description |
|---|---|
| `help [debug\|feature\|lag\|system\|port\|stp\|vlan]` | Usage for a command group |
| `status` | Port statistics and chip temperature |
| `show` | Explains where the `show` subcommands now live |
| `history` | Commands executed since boot |
| `health` | Health/idle statistics (only in builds with `HEALTH`) |
| `system ...` | Switch-wide settings, see [system](#system) |
| `port <port> ...` | Per-port settings, see [port](#port) |
| `vlan <vlan> ...` | VLANs, see [vlan](#vlan) |
| `lag <lag> ...` | Link aggregation, see [lag](#lag) |
| `stp ...` | Spanning tree bridge settings, see [stp](#stp) |
| `feature ...` | Protocol on/off switches, see [feature](#feature) |
| `debug ...` | Low-level debugging, see [debug](#debug) |

## system

| Command | Description |
|---|---|
| `system ip dhcp` | Use DHCP for the management address |
| `system ip static <a.b.c.d>/<0-32>` | Static address and prefix length (stops DHCP) |
| `system ip gateway <a.b.c.d>` | Default gateway |
| `system ip show` | Show address, netmask, gateway and DHCP state |
| `system dns server <ip> [<ip>]` | DNS servers (the second one defaults to 0.0.0.0) |
| `system dns show` | Show DNS servers |
| `system hostname set <name>` | Host name, up to 23 characters, no spaces or quotes |
| `system hostname show` | Show the host name |
| `system mac set <aa:bb:cc:dd:ee:ff>` | Management MAC; must be unicast with a non-zero OUI |
| `system mac show` | Show the management MAC |
| `system mac-table [show\|clear]` | Show or flush the learned L2 table |
| `system mgmt-vlan set <vlan>` | Management VLAN (restarts DHCP if it is on) |
| `system mgmt-vlan show` | Show the management VLAN |
| `system ntp server <hostname>` | NTP server, up to 47 characters |
| `system ntp interval <1-1440>` | Poll interval in minutes |
| `system ntp timezone <[+\|-]hh[:mm]>` | UTC offset; minutes must be 00, 30 or 45; -12:00 to +14:00 |
| `system ntp [on\|off]` | Start or stop NTP |
| `system ntp show` | NTP state and current time |
| `system dst [off\|eu\|us]` | Daylight saving rule |
| `system syslog server <ip>` | Syslog server address |
| `system syslog port <1-65535>` | Syslog server port |
| `system syslog [on\|off\|show]` | Enable, disable or show syslog |
| `system password <password>` | Web password, up to 20 characters; ends existing sessions |
| `system session-timeout <1-65535>` | Web session timeout in seconds |
| `system version` | Firmware version, build and hardware |
| `system reboot` | Reboot the switch |
| `system factory-reset` | Write the default configuration to flash |

## port

All commands start with `port <port>`.

| Command | Description |
|---|---|
| `port <port> show` | Name, PHY/media state, MTU, PVID and SFP details |
| `port <port> name [<name>]` | Port name, up to 31 characters; no name clears it |
| `port <port> up` | Enable the port (auto-negotiation) |
| `port <port> down` | Disable the port |
| `port <port> speed [10g\|5g\|2g5\|1g\|auto]` | Copper port speed |
| `port <port> speed [10m\|100m] [full\|half]` | Copper port 10/100M; duplex is required |
| `port <port> speed [10g\|2g5\|1g\|100m\|auto]` | SFP port speed |
| `port <port> mtu <64-16383>` | Maximum frame length |
| `port <port> cabletest [run\|show]` | Run or show a cable test |
| `port <port> lldp [permit\|block]` | Allow or block LLDP on the port |
| `port <port> eee show` | EEE state |
| `port <port> eee disable` | Disable EEE |
| `port <port> eee speed [100m\|1g\|2g5\|10g]` | Enable EEE up to this speed; `10g` only on 10G copper PHYs |
| `port <port> pvid <0-4094>` | Port VLAN ID; 0 drops untagged frames |
| `port <port> untagged <vlan>` | Add as untagged member (creates the VLAN if needed) |
| `port <port> tagged <vlan>` | Add as tagged member (creates the VLAN if needed) |
| `port <port> remove-untagged <vlan>` | Remove from the VLAN |
| `port <port> remove-tagged <vlan>` | Remove from the VLAN |
| `port <port> ingress-filter [untagged\|tagged\|none]` | Accept only untagged, only tagged, or all frames |
| `port <port> isolation show` | Ports this port may send to |
| `port <port> isolation off` | No isolation (all ports and the CPU) |
| `port <port> isolation limit-to <port> [<port>...]` | Only send to these ports; `0` is the CPU port |
| `port <port> mirror-from show` | Mirroring state |
| `port <port> mirror-from none` | Turn mirroring off |
| `port <port> mirror-from ports <port>[r\|t] [...]` | Mirror these ports to `<port>`; `r` = RX only, `t` = TX only, neither = both |
| `port <port> bw in off` | No ingress limit |
| `port <port> bw in fc <hex>` | Ingress limit with flow control |
| `port <port> bw in drop <hex>` | Ingress limit, dropping excess |
| `port <port> bw out off` | No egress limit |
| `port <port> bw out limit <hex>` | Egress limit |
| `port <port> storm [bcast\|mcast\|ucast\|umcast] <rate> [kbps\|pps]` | Storm control; up to 10000000 kbps or 1048575 pps |
| `port <port> storm [bcast\|mcast\|ucast\|umcast] off` | Storm control off for that traffic type |
| `port <port> stp [on\|off\|mcheck]` | STP on the port, or force a protocol migration check |
| `port <port> stp-cost [auto\|<1-200000000>]` | Path cost; `auto` uses the link speed |
| `port <port> stp-edge [on\|auto\|off]` | Edge port |
| `port <port> stp-p2p [on\|auto\|off]` | Point-to-point link |
| `port <port> stp-priority <0-240>` | Port priority, a multiple of 16 |
| `port <port> stp-guard [none\|bpdu\|root]` | BPDU guard or root guard |
| `port <port> stp-filter [on\|off]` | BPDU filter |
| `port <port> pause ...` | Not implemented yet |

Bandwidth rates (`<hex>`) are kbit/s written in hexadecimal, 1-8 digits, minimum `10`
(16 kbit/s).

## vlan

| Command | Description |
|---|---|
| `vlan <vlan> create` | Create the VLAN |
| `vlan <vlan> name [<name>]` | Set the name (creates the VLAN if needed); blank name accepted and removes the name |
| `vlan <vlan> show` | Show name and members |
| `vlan <vlan> remove` | Delete the VLAN |

Membership and PVIDs are set per port: see `port <port> untagged/tagged/remove-*/pvid` above.
The management VLAN is `system mgmt-vlan set <vlan>`.

## lag

| Command | Description |
|---|---|
| `lag <lag> show` | Members and hash |
| `lag <lag> static <port> [<port>...]` | Static LAG with these members (turns LACP off) |
| `lag <lag> lacp <port> [<port>...]` | LACP LAG with these members |
| `lag <lag> hash [spa\|smac\|dmac\|sip\|dip\|sport\|dport] [...]` | Hash inputs |
| `lag <lag> remove` | Remove the LAG (members and LACP) |
| `lag <lag> stp [on\|off\|mcheck]` | As for ports |
| `lag <lag> stp-cost [auto\|<1-200000000>]` | As for ports |
| `lag <lag> stp-edge [on\|auto\|off]` | As for ports |
| `lag <lag> stp-p2p [on\|auto\|off]` | As for ports |
| `lag <lag> stp-priority <0-240>` | As for ports |
| `lag <lag> stp-guard [none\|bpdu\|root]` | As for ports |
| `lag <lag> stp-filter [on\|off]` | As for ports |

## stp

| Command | Description |
|---|---|
| `stp [on\|off]` | Enable or disable spanning tree |
| `stp status` | Bridge and port state |
| `stp clear` | Clear the counters |
| `stp priority <0-15>` | Bridge priority in steps of 4096 (`prio` also accepted) |
| `stp hello <1-10>` | Hello time in seconds |
| `stp max-age <6-40>` | Max age in seconds (`maxage` also accepted) |
| `stp forward-delay <4-30>` | Forward delay in seconds (`fwd` also accepted) |
| `stp transmit-hold <1-10>` | Transmit hold count (`txhold` also accepted) |
| `stp version [rstp\|stp]` | Protocol version |
| `stp pathcost [long\|short]` | Path cost method |
| `stp bpdu [filter\|flood]` | BPDU handling when STP is off |

The timers must satisfy 2 × (forward-delay − 1) ≥ max-age ≥ 2 × (hello + 1). This is checked
for commands typed at runtime, not while the startup configuration is applied.

## feature

| Command | Description |
|---|---|
| `feature igmp [on\|off\|show]` | IGMP snooping |
| `feature lldp [on\|off\|show]` | LLDP receiver |
| `feature stp [on\|off\|show]` | Spanning tree |

## debug

| Command | Description |
|---|---|
| `debug dns lookup <hostname>` | Resolve a host name |
| `debug leds` | LED registers |
| `debug flash [s\|u\|j]` | Flash security registers, JEDEC ID or unique ID |
| `debug gpio` | GPIO state |
| `debug phyget <phy-id> <dev-id> <reg>` | Read a PHY register |
| `debug physet <phy-id> <dev-id> <reg> <value>` | Write a PHY register |
| `debug regget <reg>` | Read a switch register |
| `debug regset <reg> <value>` | Write a switch register |
| `debug rnd` | Random number generator output |
| `debug sds` | SerDes state |
| `debug sdsget <sds-id> <page> <reg>` | Read a SerDes register |
| `debug sdsset <sds-id> <page> <reg> <value>` | Write a SerDes register |

