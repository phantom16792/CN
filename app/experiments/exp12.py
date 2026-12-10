# Exp 12: TCP Audio / Video file transfer (any binary file) with SHA-256 integrity check.
#  python exp12.py server        |      python exp12.py client <server_ip> song.mp3
#  python exp12.py client <server_ip> movie.mp4        Wireshark: tcp.port == 5012
import socket, sys, os, struct, hashlib
PORT = 5012

def recvall(c, n):
    b = b""
    while len(b) < n:
        p = c.recv(min(65536, n - len(b)))
        if not p: raise ConnectionError("closed")
        b += p
    return b

def server():
    s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("0.0.0.0", PORT)); s.listen(1); print("Waiting on", PORT)
    c, a = s.accept(); nl = struct.unpack("!I", recvall(c, 4))[0]; name = recvall(c, nl).decode()
    size = struct.unpack("!Q", recvall(c, 8))[0]; digest = recvall(c, 32)
    out = "received_" + os.path.basename(name); h = hashlib.sha256(); got = 0
    with open(out, "wb") as f:
        while got < size:
            ch = c.recv(min(65536, size - got)); f.write(ch); h.update(ch); got += len(ch)
            print(f"\r{got*100//size}%", end="")
    print(f"\nSaved {out}; integrity", "OK" if h.digest() == digest else "FAILED")
    c.send(b"DONE"); c.close()

def client(ip, path):
    data_hash = hashlib.sha256(open(path, "rb").read()).digest(); name = os.path.basename(path).encode()
    s = socket.socket(); s.connect((ip, PORT)); size = os.path.getsize(path)
    s.sendall(struct.pack("!I", len(name)) + name + struct.pack("!Q", size) + data_hash)
    with open(path, "rb") as f:
        while ch := f.read(65536): s.sendall(ch)
    print("Server:", s.recv(10).decode()); s.close()

if __name__ == "__main__":
    server() if sys.argv[1] == "server" else client(sys.argv[2], sys.argv[3])
