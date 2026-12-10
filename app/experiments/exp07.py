# Exp 7: Selective Repeat over UDP with simulated loss.
# python exp07.py receiver      |      python exp07.py sender [receiver_ip]   (Wireshark: udp.port == 6007)
import socket, sys, random, time
PORT, LOSS, N, RTO = 6007, 0.25, 4, 1.0
MSGS = [f"Packet-{i}" for i in range(10)]

def sender(host):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(0.2)
    total, base, acked, sent = len(MSGS), 0, set(), {}
    while base < total:
        for i in range(base, min(base + N, total)):
            if i not in acked and (i not in sent or time.time() - sent[i] > RTO):
                print(("Retransmit " if i in sent else "Send ") + str(i))
                if random.random() > LOSS: s.sendto(f"{i}|{MSGS[i]}".encode(), (host, PORT))
                else: print(f"  (packet {i} LOST)")
                sent[i] = time.time()
        try:
            a = int(s.recvfrom(1024)[0]); acked.add(a); print(f"  ACK {a}")
        except socket.timeout: pass
        while base in acked: base += 1
    print("Transfer complete")

def receiver():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("0.0.0.0", PORT)); s.settimeout(8)
    rbase, buf = 0, {}; print("Receiver ready")
    try:
        while True:
            d, a = s.recvfrom(1024); seq, m = d.decode().split("|", 1); seq = int(seq)
            if rbase - N <= seq < rbase + N:
                if random.random() > LOSS: s.sendto(str(seq).encode(), a)
                else: print(f"  ACK {seq} LOST")
            if rbase <= seq < rbase + N:
                buf[seq] = m; print(f"Buffered {seq}")
                while rbase in buf: print(f"Delivered {rbase}: {buf.pop(rbase)}"); rbase += 1
    except socket.timeout: print("Receiver done")

if __name__ == "__main__":
    if sys.argv[1] == "receiver": receiver()
    else: sender(sys.argv[2] if len(sys.argv) > 2 else "127.0.0.1")
