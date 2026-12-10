# Exp 18: TCP multithreaded chat (server broadcasts to all clients). Wireshark: tcp.port == 5018
#  python exp18.py server   |   python exp18.py client <server_ip> <nickname>
import socket, sys, threading
PORT = 5018; clients = {}; lock = threading.Lock()

def broadcast(msg, skip=None):
    with lock:
        for c in list(clients):
            if c is not skip:
                try: c.send(msg.encode())
                except OSError: clients.pop(c, None)

def handle(c):
    try:
        name = c.recv(1024).decode(); clients[c] = name; broadcast(f"* {name} joined", c); print(name, "joined")
        while (d := c.recv(1024)): broadcast(f"{name}: {d.decode()}", c)
    except OSError: pass
    with lock: nm = clients.pop(c, "?")
    broadcast(f"* {nm} left"); c.close()

def server():
    s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("0.0.0.0", PORT)); s.listen(10); print("Chat server on", PORT)
    while True: c, a = s.accept(); threading.Thread(target=handle, args=(c,), daemon=True).start()

def client(ip, name):
    s = socket.socket(); s.connect((ip, PORT)); s.send(name.encode())
    def rx():
        while (d := s.recv(1024)): print("\r" + d.decode() + "\n> ", end="")
    threading.Thread(target=rx, daemon=True).start()
    while (m := input("> ")) != "quit": s.send(m.encode())
    s.close()

if __name__ == "__main__":
    server() if sys.argv[1] == "server" else client(sys.argv[2], sys.argv[3])
