# Exp 1: Line coding schemes. Run: python exp01.py 10110010
import sys

def unipolar_nrz(b): return [1 if x == '1' else 0 for x in b]
def polar_nrz_l(b):  return [1 if x == '1' else -1 for x in b]
def nrz_i(b):
    lvl, out = -1, []
    for x in b:
        if x == '1': lvl = -lvl          # 1 => transition at start of bit
        out.append(lvl)
    return out
def bipolar_ami(b):
    last, out = -1, []
    for x in b:
        if x == '1': last = -last; out.append(last)   # 1s alternate +/-
        else: out.append(0)
    return out
def manchester(b):                        # IEEE 802.3: 1 = low->high, 0 = high->low
    out = []
    for x in b: out += [-1, 1] if x == '1' else [1, -1]
    return out
def diff_manchester(b):                   # 0 = transition at start, 1 = none; always mid-bit transition
    lvl, out = -1, []
    for x in b:
        if x == '0': lvl = -lvl
        out.append(lvl); lvl = -lvl; out.append(lvl)
    return out

def plot(name, levels, per_bit):
    print(f"\n{name}\nLevels: {levels}")
    samples = [l for l in levels for _ in range(2 // per_bit)]   # 2 samples per bit
    for lv in sorted(set(samples), reverse=True):
        print(f"{lv:+d} | " + "".join("██" if x == lv else "  " for x in samples))

if __name__ == "__main__":
    bits = sys.argv[1] if len(sys.argv) > 1 else "10110010"
    print("Input bits:", bits)
    plot("Unipolar NRZ", unipolar_nrz(bits), 1)
    plot("Polar NRZ-L", polar_nrz_l(bits), 1)
    plot("NRZ-Inverted", nrz_i(bits), 1)
    plot("Bipolar AMI", bipolar_ami(bits), 1)
    plot("Manchester", manchester(bits), 2)
    plot("Differential Manchester", diff_manchester(bits), 2)
