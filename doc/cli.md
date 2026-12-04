# CLI 

| Old Command | New Command |
| ---------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------- |
| ` N/A` | `show` (greedy command that will just output a help message saying "try port x show, lag x show etc"| 
| `sfp` | `port X show` |
| `sfp <sfp_number> [10g\|2g5\|1g\|100m\|auto]` | `port X speed 10g` same as copper |
| `port 1 show` | `port 1 show` |
| `port 1 name <name>` | `port 1 name <name>` |
| `port 1 lldp [block\|permit]` | `port 1 lldp [block\|permit]` |
| `port 1 cabletest [show\|run]` | `port 1 cabletest run; port 1 cabletest show` |
| `port 1 10m [half\|full]` | `port 1 speed [10\|100m] [half\|full]` |
| `port 1 100m [half\|full]` | `port 1 speed [10\|100m] [half\|full]` |
| `port 1 10g` | `port 1 speed 10g` |
| `port 1 5g` | `port 1 speed 5g` |
| `port 1 2g5` | `port 1 speed 2g5` |
| `port 1 1g` | `port 1 speed 1g` |
| `port 1 auto` | `port 1 speed auto` |
| `port 1 off` | `port 1 down` |
| `port 1 on` | `port 1 up` |
| `port 1 duplex [full\|_else_]` | Remove this, included in speed |
| `mtu show` | `port x show` |
| `mtu 1 1500` | `port 1 mtu 1500` |
| `syslog` | `system syslog show` |
| `syslog [on\|off]` | `feature syslog on\|off` |
| `syslog ip <0.0.0.0>` | `system syslog server 1.2.3.4` |
| `syslog port <514>` | `system syslog port 514` |
| `dns server <0.0.0.0>` | `system dns server 1.1.1.` |
| `dns lookup <record>` | `debug dns lookup 1.1.1.1` |
| `time` | `feature ntp show` (includes time now) |
| `ntp` | `feature ntp show` |
| `ntp on` | `feature ntp on` |
| `ntp off` | `feature ntp off` |
| `ntp server` | `system ntp server 10.2.3.4` |
| `ntp interval <600>` | `system ntp interval 600` |
| `ntp timezone +02:30` | `system ntp timezone ` |
| `ntp dst [off\|eu\|us]` | `system dst …` |
| `ip dhcp` | `system ip dhcp on` |
| `ip 123.45.67.89` | `system ip static 123.45.67.89/24` |
| `gw` | `system ip show` |
| `gw 123.45.67.89` | `system ip gateway 123.45.67.89` |
| `netmask` | removed and moved into ip command |
| `netmask 123.45.67.89` | removed and moved into ip command |
| `l2` | `system mac-table show` |
| `l2 forget` | `system mac-table clear` |
| `igmp on` | `feature igmp on` |
| `igmp off` | `feature igmp off` |
| `igmp show` | `feature igmp show` |
| `mac` | `system mac show` |
| `mac <aa:bb:cc:dd:ee:ff>` | `system mac <aa:bb...>` |
| `hostname` | `system hostname show` |
| `hostname <newnamehere>` | `system hostname` |
| `stp [on\|off\|clear]` | `feature stp [on\|off\|clear]` |
| `stp [on\|off\|clear]` | `feature stp show` |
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
| `lacp show` | `lag 1 show` |
| `lacp off` | Remove this, disables all LACP; when would you do this? |
| `lacp off 1` | `lag 1 static <ports>` |
| `pvid <port> <vid>` | `port 1 pvid 3` |
| `vlan 2 show` | `vlan 2 show` |
| `vlan 2 mgmt` | `system mgmt-vlan set 2` |
| show current mgmt VLAN | `system mgmt-vlan show`  |
| `vlan 2 d` | `vlan 2 remove` |
| `vlan 2 <name>` | `vlan 2 name <name>` |
| `vlan 2 <name> 1 2t 3` | `port 1 untagged 1; port 2 tagged 2; port 3 untagged 3`  also `port 1 remove-untagged 2; port 3 remove-tagged 4`|
| `isolate [show]` | `port 2 isolation show`  or maybe just `port <port> show`|
| `isolate [off]` | `port 2 isolation off` |
| `isolate <port> <list of other port that the port can access>` | `port 2 isolation limit-to <list of ports>` |
| `mirror [status]` | `port 2 mirror-from show`  or maybe just `port <port> show`|
| `mirror <monitor-port> <list of ports to mirror>` | `port 2 mirror-from ports <list of ports to mirror from>` and `port 2 mirror-from none` to disable |
| `lag show` | `lag 2 show` |
| `lag <number> d` | `lag 2 remove` |
| `lag <number> [lacp] <list of ports>` | `lag 2 [static\|lacp] 1 2 3 4` |
| `laghash <number> <list of hashes>` | `lag 2 hash <list of hashes>` |
| `stat` | `status` |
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
| `eee [on\|off] <port>` | `port <port> eee speed <speed>` (as below) and `port 1 eee disable` |
| `eee status <port>` | `port <port> eee show` or maybe just `port <port> show` |
| `eee on <port> [100m\|1g\|2g5]` | `port <port> eee <speed>` |
| `bw [status] <port>` | `port <port> bw show` or maybe just `port <port> show`|
| `bw in 1 <hex value>` | See below |
| `bw in 1 [drop\|fc]` | `port 1 bw in [drop\|fc] <hex>` |
| `bw in 1 off` | `port 1 bw in off` |
| `bw out off` | `port 1 bw out off`  |
| `bw out <hex value>` | `port 1 bw out limit <hex>` |
| `storm <port> [bcast\|mcast\|ucast\|umcast] <value> [pps\|kbps]` | `port 1 storm [bcast\|mcast…] <val> [pps\|kbps]` |
| `storm <port> [bcast\|mcast\|ucast\|umcast] off` | `port 1 storm [bcast\|mcast] disable` |
| N/A | `port x pause [tx-only/rx-only/auto/off]` -- functionality not implemented yet, slot reserved |
| `ingress [uta]` | Remove this, applies to all ports |
| `ingress <list of ports and modes>` | `port 1 ingress-filter [untagged\|tagged\|none]` |
| `session <number>` | `system session-timeout <number>` |
| `lldp [on\|off]` | `feature lldp on` |
| `reset` | `system reboot` |
| `factory-reset` | `system factory-reset` |
