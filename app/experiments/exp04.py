# Exp 4: CRC error detection (mod-2 division).
# Local: python exp04.py | Wireshark: python exp04.py server  /  python exp04.py client [corrupt]
import socket, sys
POLY = "10001000000100001"          # CRC-16-CCITT x^16+x^12+x^5+1

def xor(a, b): return "".join('0' if x == y else '1' for x, y in zip(a, b))

def mod2div(dividend, divisor):
    n = len(divisor); tmp = dividend[:n]
    for i in range(n, len(dividend) + 1):
        tmp = xor(tmp, divisor) if tmp[0] == '1' else xor(tmp, '0'*n)
        tmp = tmp[1:]
        if i < len(dividend): tmp += dividend[i]
    return tmp

def crc_encode(data):
    rem = mod2div(data + '0'*(len(POLY)-1), POLY); return data + rem

def crc_check(frame): return '1' not in mod2div(frame, POLY)

def to_bits(t): return "".join(format(ord(c), '08b') for c in t)
def to_text(b): return "".join(chr(int(b[i:i+8], 2)) for i in range(0, len(b), 8))

if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else "local"
    if mode == "server":
        s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind(("0.0.0.0", 5004)); s.listen(1); c, a = s.accept()
        f = c.recv(65535).decode(); print("Frame:", f)
        ok = crc_check(f); print("CRC OK" if ok else "ERROR DETECTED - frame discarded")
        if ok: print("Data:", to_text(f[:-(len(POLY)-1)]))
        c.send(b"ACK" if ok else b"NAK"); c.close()
    elif mode == "client":
        host = input("Server IP [127.0.0.1]: ") or "127.0.0.1"; t = input("Message: ")
        fr = crc_encode(to_bits(t))
        if len(sys.argv) > 2: fr = fr[:3] + ('1' if fr[3] == '0' else '0') + fr[4:]; print("Corrupted a bit")
        s = socket.socket(); s.connect((host, 5004)); s.send(fr.encode()); print("Reply:", s.recv(10).decode())
    else:
        d = input("Enter binary data [1101011011]: ") or "1101011011"
        fr = crc_encode(d); print("Transmitted frame:", fr, "| check:", crc_check(fr))
        bad = fr[:2] + ('1' if fr[2] == '0' else '0') + fr[3:]
        print("Corrupted frame  :", bad, "| check:", crc_check(bad))
