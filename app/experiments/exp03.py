# Exp 3: Hamming(7,4) error detection & correction for 7/8-bit ASCII.
# Local demo : python exp03.py
# Wireshark  : python exp03.py server   |   python exp03.py client [flip]   (TCP, port 5003)
import socket, sys

def enc4(d):                       # d = [d1,d2,d3,d4] -> 7-bit codeword p1 p2 d1 p3 d2 d3 d4
    d1, d2, d3, d4 = d
    return [d1^d2^d4, d1^d3^d4, d1, d2^d3^d4, d2, d3, d4]

def dec7(c):                       # returns (data bits, error position or 0)
    s1 = c[0]^c[2]^c[4]^c[6]; s2 = c[1]^c[2]^c[5]^c[6]; s3 = c[3]^c[4]^c[5]^c[6]
    pos = s1 + 2*s2 + 4*s3
    c = c[:]
    if pos: c[pos-1] ^= 1
    return [c[2], c[4], c[5], c[6]], pos

def encode_text(text):
    out = ""
    for ch in text:
        bits = [int(b) for b in format(ord(ch), '08b')]
        for nib in (bits[:4], bits[4:]): out += "".join(map(str, enc4(nib)))
    return out

def decode_bits(stream):
    chars, errs = "", []
    for i in range(0, len(stream), 14):
        blk = stream[i:i+14]
        hi, p1 = dec7([int(b) for b in blk[:7]]); lo, p2 = dec7([int(b) for b in blk[7:]])
        if p1: errs.append((i//14, p1))
        if p2: errs.append((i//14, p2 + 7))
        chars += chr(int("".join(map(str, hi + lo)), 2))
    return chars, errs

def flip(stream, k=5):
    b = list(stream); b[k] = '1' if b[k] == '0' else '0'; return "".join(b)

if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else "local"
    if mode == "server":
        s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind(("0.0.0.0", 5003)); s.listen(1); print("Waiting...")
        c, a = s.accept(); data = c.recv(65535).decode(); print("Received:", data)
        msg, errs = decode_bits(data); print("Corrected text:", msg, "| errors (char, bit pos):", errs)
        c.close()
    elif mode == "client":
        host = input("Server IP [127.0.0.1]: ") or "127.0.0.1"; text = input("Message: ")
        code = encode_text(text)
        if len(sys.argv) > 2 and sys.argv[2] == "flip": code = flip(code); print("Injected 1-bit error")
        s = socket.socket(); s.connect((host, 5003)); s.sendall(code.encode()); s.close(); print("Sent:", code)
    else:
        text = input("Enter text: ") or "Hi"
        code = encode_text(text); print("Codeword:", code)
        bad = flip(code); print("Corrupted:", bad)
        msg, errs = decode_bits(bad); print("Decoded:", msg, "| errors:", errs)
