# Exp 17: Parse a Wireshark capture (classic .pcap) and decode Ethernet, IP, TCP, UDP headers.
# Save in Wireshark: File > Save As > "Wireshark/tcpdump - pcap".   Run: python exp17.py capture.pcap [max_packets]
import struct, sys, socket

def mac(b): return ":".join(f"{x:02x}" for x in b)

def parse(path, limit=20):
    data = open(path, "rb").read(); magic = data[:4]
    if magic in (b"\xd4\xc3\xb2\xa1", b"\x4d\x3c\xb2\xa1"): e = "<"
    elif magic in (b"\xa1\xb2\xc3\xd4", b"\xa1\xb2\x3c\x4d"): e = ">"
    else: sys.exit("Not a classic pcap file (re-save from Wireshark as pcap, not pcapng)")
    off, n = 24, 0
    while off + 16 <= len(data) and n < limit:
        _, _, incl, _ = struct.unpack(e + "IIII", data[off:off+16]); pkt = data[off+16:off+16+incl]; off += 16 + incl; n += 1
        print(f"\n=== Packet {n} ({incl} bytes) ===")
        dst, src, et = struct.unpack("!6s6sH", pkt[:14])
        print(f"[Ethernet] dst={mac(dst)} src={mac(src)} type=0x{et:04x}")
        if et != 0x0800: print("  (non-IPv4 payload: ARP/IPv6/other)"); continue
        ip = pkt[14:]; vihl, tos, tl, ident, ff, ttl, proto, ck = struct.unpack("!BBHHHBBH", ip[:12])
        ihl = (vihl & 0xF) * 4; s_ip, d_ip = socket.inet_ntoa(ip[12:16]), socket.inet_ntoa(ip[16:20])
        print(f"[IPv4] ver={vihl>>4} ihl={ihl} tos={tos} len={tl} id={ident} flags={ff>>13:03b} frag={ff&0x1FFF} ttl={ttl} proto={proto} cksum=0x{ck:04x} {s_ip} -> {d_ip}")
        l4 = ip[ihl:]
        if proto == 6:
            sp, dp, seq, ack, off_fl, win, ck, urg = struct.unpack("!HHIIHHHH", l4[:20])
            fl = off_fl & 0x1FF; names = [nm for bit, nm in ((1,"FIN"),(2,"SYN"),(4,"RST"),(8,"PSH"),(16,"ACK"),(32,"URG")) if fl & bit]
            print(f"[TCP] {sp} -> {dp} seq={seq} ack={ack} hdrlen={(off_fl>>12)*4} flags={'|'.join(names)} win={win} cksum=0x{ck:04x}")
        elif proto == 17:
            sp, dp, ln, ck = struct.unpack("!HHHH", l4[:8]); print(f"[UDP] {sp} -> {dp} len={ln} cksum=0x{ck:04x}")
        else: print(f"[Other protocol {proto}] (1 = ICMP)")

if __name__ == "__main__":
    parse(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 20)
