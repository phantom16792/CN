# Exp 11: TCP Calculator server (arithmetic + trigonometry). Wireshark: tcp.port == 5011
#  python exp11.py server      |      python exp11.py client [ip]
# Commands: add 2 3 | sub | mul | div | mod | pow   ;   sin 30 | cos 60 | tan 45 | asin 0.5 | acos | atan | (degrees)
import socket, sys, math, threading
PORT = 5011
ARITH = {"add": lambda a, b: a+b, "sub": lambda a, b: a-b, "mul": lambda a, b: a*b,
         "div": lambda a, b: a/b, "mod": lambda a, b: a % b, "pow": lambda a, b: a**b}
TRIG = {"sin": lambda x: math.sin(math.radians(x)), "cos": lambda x: math.cos(math.radians(x)),
        "tan": lambda x: math.tan(math.radians(x)), "asin": lambda x: math.degrees(math.asin(x)),
        "acos": lambda x: math.degrees(math.acos(x)), "atan": lambda x: math.degrees(math.atan(x))}

def calc(line):
    try:
        p = line.split(); op = p[0].lower()
        if op in ARITH: return str(ARITH[op](float(p[1]), float(p[2])))
        if op in TRIG:  return str(round(TRIG[op](float(p[1])), 6))
        return "Unknown command"
    except ZeroDivisionError: return "Error: divide by zero"
    except Exception as e: return f"Error: {e}"

def handle(c, a):
    print("Client", a)
    while (d := c.recv(1024)):
        r = calc(d.decode().strip()); print(d.decode().strip(), "=>", r); c.send(r.encode())
    c.close()

if __name__ == "__main__":
    if sys.argv[1] == "server":
        s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind(("0.0.0.0", PORT)); s.listen(5); print("Calculator server on", PORT)
        while True: c, a = s.accept(); threading.Thread(target=handle, args=(c, a), daemon=True).start()
    else:
        s = socket.socket(); s.connect((sys.argv[2] if len(sys.argv) > 2 else "127.0.0.1", PORT))
        print("Type e.g. 'add 5 3' or 'sin 30'; 'quit' to exit")
        while (q := input("> ")) != "quit": s.send(q.encode()); print("Result:", s.recv(1024).decode())
        s.close()
