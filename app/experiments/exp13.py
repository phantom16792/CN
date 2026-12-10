# Exp 13: UDP file transfer (script, text, audio, video) using stop-and-wait for reliability.
#  python exp13.py receiver      |      python exp13.py sender <ip> <file>   (run once per file type)
# Wireshark: udp.port == 6013
import socket, sys, os, struct
PORT, CHUNK = 6013, 1024

def sender(ip, path):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(1); addr = (ip, PORT)
    def send(t, seq, payload):
        pkt = t + struct.pack("!I", seq) + payload
        while True:
            s.sendto(pkt, addr)
            try:
                if struct.unpack("!I", s.recvfrom(16)[0])[0] == seq: return
            except socket.timeout: print("timeout, resend", seq)
    send(b"N", 0, os.path.basename(path).encode()); seq = 1
    with open(path, "rb") as f:
        while ch := f.read(CHUNK): send(b"D", seq, ch); seq += 1
    send(b"E", seq, b""); print(f"Sent {path} in {seq} packets")

def receiver():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("0.0.0.0", PORT)); f = None; last = -1
    print("Receiver ready")
    while True:
        d, a = s.recvfrom(CHUNK + 16); t, seq, p = d[:1], struct.unpack("!I", d[1:5])[0], d[5:]
        if seq != last:
            if t == b"N": f = open("received_" + p.decode(), "wb"); print("Receiving", p.decode())
            elif t == b"D": f.write(p)
            elif t == b"E": f.close(); print("File complete"); last = seq; s.sendto(struct.pack("!I", seq), a); last = -1; continue
            last = seq
        s.sendto(struct.pack("!I", seq), a)

if __name__ == "__main__":
    receiver() if sys.argv[1] == "receiver" else sender(sys.argv[2], sys.argv[3])
