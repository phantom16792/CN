# Exp 16: DNS lookup. Input hostname -> IP(s); input IP -> hostname.  python exp16.py [name_or_ip]
import socket, sys, ipaddress

def lookup(q):
    try:
        ipaddress.ip_address(q)
        host, aliases, _ = socket.gethostbyaddr(q); return f"{q} -> {host} {aliases}"
    except ValueError:
        name, aliases, ips = socket.gethostbyname_ex(q); return f"{q} -> {ips} (canonical: {name})"
    except (socket.herror, socket.gaierror) as e: return f"Lookup failed: {e}"

if __name__ == "__main__":
    if len(sys.argv) > 1: print(lookup(sys.argv[1]))
    else:
        while (q := input("Enter URL/IP (blank to quit): ").strip()): print(lookup(q))
