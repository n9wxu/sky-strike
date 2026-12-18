# mkico.py IN.png OUT.ico: a Windows icon holding the PNG at 256 px (and smaller sizes via sips)
import struct, subprocess, sys, tempfile, os
src, out = sys.argv[1], sys.argv[2]
sizes = [256, 64, 48, 32, 16]
pngs = []
with tempfile.TemporaryDirectory() as d:
    for s in sizes:
        p = os.path.join(d, f"{s}.png")
        subprocess.run(["sips", "-z", str(s), str(s), src, "--out", p], check=True, capture_output=True)
        pngs.append(open(p, "rb").read())
hdr = struct.pack("<HHH", 0, 1, len(sizes))
off = 6 + 16 * len(sizes)
dirs = b""
for s, data in zip(sizes, pngs):
    dirs += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(data), off)
    off += len(data)
open(out, "wb").write(hdr + dirs + b"".join(pngs))
