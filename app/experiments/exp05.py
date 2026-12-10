# Exp 5: One-bit sliding window (Stop-and-Wait ARQ) over UDP with simulated loss.
# Terminal 1: python exp05.py receiver     Terminal 2: python exp05.py sender [receiver_ip]
# Capture in Wireshark with filter: udp.port == 6005
import socket, sys, random
PORT, LOSS = 6005, 0.3
MSGS = ["Frame-A", "Frame-B", "Frame-C", "Frame-D", "Frame-E"]

def sender(host):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(1); seq = 0
    for m in MSGS:
        while True:
            if random.random() > LOSS: s.sendto(f"{seq}|{m}".encode(), (host, PORT)); print(f"Sent seq={seq} '{m}'")
            else: print(f"Frame seq={seq} LOST in transit")
            try:
                ack = int(s.recvfrom(1024)[0]);  print(f"  ACK {ack} received")
                if ack == seq: break
            except socket.timeout: print("  Timeout -> retransmit")
        seq ^= 1
    for _ in range(3): s.sendto(b"END", (host, PORT))
    print("All frames delivered")

def receiver():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("0.0.0.0", PORT)); s.settimeout(15)
    exp = 0; print("Receiver ready")
    try:
        while True:
            d, a = s.recvfrom(1024)
            if d == b"END": break
            seq, m = d.decode().split("|", 1); seq = int(seq)
            if seq == exp: print(f"Delivered '{m}' (seq {seq})"); exp ^= 1
            else: print(f"Duplicate seq {seq} discarded")
            if random.random() > LOSS: s.sendto(str(seq).encode(), a)
            else: print("  ACK LOST")
    except socket.timeout: pass
    print("Receiver done")

if __name__ == "__main__":
    if sys.argv[1] == "receiver": receiver()
    else: sender(sys.argv[2] if len(sys.argv) > 2 else "127.0.0.1")
