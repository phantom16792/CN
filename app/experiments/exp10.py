# Exp 10: TCP sockets - (a) Hello (b) File transfer. Wireshark filter: tcp.port == 5010
#  python exp10.py hello server | hello client [ip]
#  python exp10.py file  server | file  client [ip] <path>
import socket, sys, os, struct
PORT = 5010

def recvall(c, n):
    b = b""
    while len(b) < n:
        p = c.recv(n - len(b))
        if not p: raise ConnectionError("closed")
        b += p
    return b

def listen():
    s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("0.0.0.0", PORT)); s.listen(1); print("Listening on", PORT); return s

def hello_server():
    c, a = listen().accept(); print("Connected:", a)
    print("Client says:", c.recv(1024).decode()); c.send(b"Hello Client, this is Server!"); c.close()

def hello_client(ip):
    s = socket.socket(); s.connect((ip, PORT)); s.send(b"Hello Server, this is Client!")
    print("Server says:", s.recv(1024).decode()); s.close()

def file_server():
    c, a = listen().accept(); print("Connected:", a)
    nl = struct.unpack("!I", recvall(c, 4))[0]; name = recvall(c, nl).decode()
    size = struct.unpack("!Q", recvall(c, 8))[0]; out = "received_" + os.path.basename(name)
    with open(out, "wb") as f: f.write(recvall(c, size))
    print(f"Saved {out} ({size} bytes)"); c.send(b"OK"); c.close()

def file_client(ip, path):
    s = socket.socket(); s.connect((ip, PORT)); name = os.path.basename(path).encode(); size = os.path.getsize(path)
    s.sendall(struct.pack("!I", len(name)) + name + struct.pack("!Q", size))
    with open(path, "rb") as f:
        while chunk := f.read(4096): s.sendall(chunk)
    print("Server reply:", s.recv(10).decode()); s.close()

if __name__ == "__main__":
    kind, role = sys.argv[1], sys.argv[2]; ip = sys.argv[3] if len(sys.argv) > 3 else "127.0.0.1"
    if kind == "hello": hello_server() if role == "server" else hello_client(ip)
    else: file_server() if role == "server" else file_client(ip, sys.argv[4])
