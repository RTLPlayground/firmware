# CLI 
| `stp [on\|off\|clear]` | `feature stp [on\|off\|clear]` |
| `stp [on\|off\|clear]` | `show feature stp` |
| `stp [port\|lag] <pnum\|lagnum> [on\|off\|mcheck]` | `port 1 stp [on\|off\|mcheck]` and `lag 1 stp [on\|off\|mcheck]` |
| `stp [port\|lag] <pnum\|lagnum> edge [on\|auto\|off]` | `port 1 stp-edge [on\|auto\|off]` and lag as above |
| `stp [port\|lag] <pnum\|lagnum> cost 200` | `port 1 stp-cost [auto\|xxx]` |
| `stp [port\|lag] <pnum\|lagnum> p2p [auto\|on\|off]` | `port 1 stp-p2p [on\|auto\|off]` |
| `stp [port\|lag] <pnum\|lagnum> prio 123456` | `port 1 stp-priority 1234` |
| `stp [port\|lag] <pnum\|lagnum> guard [bpdu\|root\|none]` | `port 1 stp-guard [bpdu\|root\|none]` |
| `stp [port\|lag] <pnum\|lagnum> filter [on\|off]` | `port 1 stp-filter [on\|off]` |
| `stp version [rstp\|stp]` | `stp version [rstp\|stp]` |
| `stp pathcost [long\|short]` | `stp pathcost [long\|short]` |
| `stp bpdu [filter\|flood]` | `stp bpdu [filter\|flood]` |
| `stp prio 15` | `stp priority 15` |
| `stp hello 10` | `stp hello 10` |
| `stp maxage 30` | `stp maxage 30` |
| `stp fwd 4` | `stp fwd 4` |
| `stp txhold 5` | `stp txhold 5` |
| `lacp show` | `show lag lacp` |
| `lacp off` | Remove this, disables all LACP; when would you do this? |
| `lacp off 1` | `lag 1 static <ports>` |
| `pvid <port> <vid>` | `port 1 pvid 3` |
| `vlan 2 show` | `show vlan 2` |
| `vlan 2 mgmt` | `system mgmt-vlan 2` |
| show current mgmt VLAN | `show system mgmt-vlan`  |
| `vlan 2 d` | `vlan 2 remove` |
| `vlan 2 <name>` | `vlan 2 name <name>` |
| `vlan 2 <name> 1 2t 3` | `port 1 untagged 1; port 2 tagged 2; port 3 untagged 3` |
| `isolate [show]` | `show port` |
| `isolate [off]` | `port 1 isolate-to off` reads weird but neither all or none works either |
| `isolate <port> <list of other port that the port can access>` | `port 2 limit-to <list of ports>` |
| `mirror [status]` | `show mirror` |
| `mirror <monitor-port> <list of ports to mirror>` | `port 2 mirror-from <list of ports to mirror from>` and `port 2 mirror-from none` to disable |
| `lag show` | `show lag` |
| `lag <number> d` | `lag 2 remove` |
| `lag <number> [lacp] <list of ports>` | `lag 2 [static\|lacp] 1 2 3 4` |
| `laghash <number> <list of hashes>` | `lag 2 hash <list of hashes>` |
| `stat` | `show status` |
| `flash [sju]` | `debug flash [sju]` |
| `sds` | `debug sds` |
| `gpio` | `debug gpio` |
| `leds` | `debug leds` |
| `regget <hex value>` | `debug regget <hex value>` |
| `regset <register hex> <value hex>` | `debug regset <register hex> <value hex>` |
| `sdsget <id> <page> <reg>` | `debug sdsget <id> <page> <reg>` |
| `sdsset <id> <page> <reg> <val>` | `debug sdsset <id> <page> <reg> <val>` |
| `phyget <id> <devid> <ereg>` | `debug phyget <id> <devid> <ereg>` |
| `physet <id> <devid> <reg> <val>` | `debug physet <id> <devid> <reg> <val>` |
| `rnd` | `debug rnd` |
| `passwd <new password>` | `system passwd <pass>` |
| `eee [on\|off] <port>` | `port <port> eee <speed>` (as below) and `port 1 eee disable` |
| `eee status <port>` | `show eee` |
| `eee on <port> [100m\|1g\|2g5]` | `port <port> eee <speed>` |
| `bw [status] <port>` | `show port <port> bw` |
| `bw in 1 <hex value>` | See below |
| `bw in 1 [drop\|fc]` | `port 1 bw-in [drop\|fc] <hex>` |
| `bw in 1 off` | `port 1 bw-in off` |
| `bw out off` | `port 1 bw-out off`  |
| `bw out <hex value>` | `port 1 bw-out <hex>` |
| `storm <port> [bcast\|mcast\|ucast\|umcast] <value> [pps\|kbps]` | `port 1 storm [bcast\|mcast…] <val> [pps\|kbps]` |
| `storm <port> [bcast\|mcast\|ucast\|umcast] off` | `port 1 storm [bcast\|mcast] off` |
| `ingress [uta]` | Remove this, applies to all ports |
| `ingress <list of ports and modes>` | `port 1 ingress-filter [untagged\|tagged\|none]` |
| `session <number>` | `system session-timeout <number>` |
| `lldp [on\|off]` | `feature lldp on` |
| `reset` | `system reboot` |
| `factory-reset` | `system factory-reset` |
