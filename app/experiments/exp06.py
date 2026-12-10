# Exp 6: Go-Back-N over UDP with simulated loss.
# python exp06.py receiver      |      python exp06.py sender [receiver_ip]   (Wireshark: udp.port == 6006)
import socket, sys, random
PORT, LOSS, N = 6006, 0.25, 4
MSGS = [f"Packet-{i}" for i in range(10)]

def sender(host):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(1)
    total, base, nxt = len(MSGS), 0, 0
    def tx(i):
        if random.random() > LOSS: s.sendto(f"{i}|{total}|{MSGS[i]}".encode(), (host, PORT)); print(f"Sent {i}")
        else: print(f"Sent {i} (LOST)")
    while base < total:
        while nxt < base + N and nxt < total: tx(nxt); nxt += 1
        try:
            a = int(s.recvfrom(1024)[0]); print(f"  ACK {a}")
            if a >= base: base = a + 1
        except socket.timeout:
            print(f"  Timeout! Go back to {base}"); nxt = base
    print("Transfer complete")

def receiver():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("0.0.0.0", PORT)); s.settimeout(10)
    exp = 0; print("Receiver ready")
    try:
        while True:
            d, a = s.recvfrom(1024); seq, tot, m = d.decode().split("|", 2); seq = int(seq)
            if seq == exp: print(f"Accepted {seq}: {m}"); exp += 1
            else: print(f"Out of order {seq} (expected {exp}) discarded")
            if random.random() > LOSS: s.sendto(str(exp - 1).encode(), a)   # cumulative ACK
            else: print("  ACK LOST")
    except socket.timeout: print("Receiver done")

if __name__ == "__main__":
    if sys.argv[1] == "receiver": receiver()
    else: sender(sys.argv[2] if len(sys.argv) > 2 else "127.0.0.1")
