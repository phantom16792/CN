# Exp 19: UDP multithreaded chat. Wireshark: udp.port == 6019
#  python exp19.py server   |   python exp19.py client <server_ip> <nickname>
import socket, sys, threading
PORT = 6019

def server():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("0.0.0.0", PORT)); users = {}
    print("UDP chat server on", PORT)
    while True:
        d, a = s.recvfrom(2048); msg = d.decode()
        def work(msg=msg, a=a):      # each datagram handled in its own thread
            if msg.startswith("JOIN|"): users[a] = msg[5:]; out = f"* {users[a]} joined"
            elif msg == "LEAVE": out = f"* {users.pop(a, '?')} left"
            else: out = f"{users.get(a, '?')}: {msg}"
            print(out)
            for u in list(users):
                if u != a: s.sendto(out.encode(), u)
        threading.Thread(target=work, daemon=True).start()

def client(ip, name):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); srv = (ip, PORT); s.sendto(f"JOIN|{name}".encode(), srv)
    def rx():
        while True: print("\r" + s.recvfrom(2048)[0].decode() + "\n> ", end="")
    threading.Thread(target=rx, daemon=True).start()
    while (m := input("> ")) != "quit": s.sendto(m.encode(), srv)
    s.sendto(b"LEAVE", srv)

if __name__ == "__main__":
    server() if sys.argv[1] == "server" else client(sys.argv[2], sys.argv[3])
