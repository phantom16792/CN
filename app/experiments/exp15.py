# Exp 15: Subnetting calculator (FLSM + VLSM). Run: python exp15.py 192.168.10.0/24 4
#         python exp15.py vlsm 192.168.10.0/24 100 50 25 10
import ipaddress, sys, math

def flsm(net, n):
    net = ipaddress.ip_network(net, strict=False); bits = math.ceil(math.log2(n))
    print(f"Network {net} -> {2**bits} subnets, new prefix /{net.prefixlen+bits}, mask {list(net.subnets(bits))[0].netmask}")
    print(f"{'Subnet':<18}{'First host':<16}{'Last host':<16}{'Broadcast':<16}Hosts")
    for sn in net.subnets(prefixlen_diff=bits):
        h = list(sn.hosts()); print(f"{str(sn):<18}{str(h[0]):<16}{str(h[-1]):<16}{str(sn.broadcast_address):<16}{len(h)}")

def vlsm(net, hosts):
    pool = ipaddress.ip_network(net, strict=False); cur = pool.network_address
    for need in sorted(hosts, reverse=True):
        bits = math.ceil(math.log2(need + 2)); sn = ipaddress.ip_network(f"{cur}/{32-bits}")
        h = list(sn.hosts()); print(f"Need {need:<5} -> {sn} mask {sn.netmask} range {h[0]}-{h[-1]} bcast {sn.broadcast_address}")
        cur = sn.broadcast_address + 1

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a: a = ["192.168.10.0/24", "4"]
    vlsm(a[1], list(map(int, a[2:]))) if a[0] == "vlsm" else flsm(a[0], int(a[1]))
    print("""
PACKET TRACER STEPS: 1) 2 routers + 2 switches + 4 PCs. 2) Give each LAN one subnet from above; router interface = first host.
3) PCs: IP from range, mask, gateway = router interface. 4) Static route e.g. R1(config)# ip route 192.168.10.64 255.255.255.192 10.0.0.2
5) Test: ping between PCs in different subnets; 'show ip route'; simulation mode to watch packets.""")
