"""Convert a raw binary to a .mem file: one 32-bit little-endian word per line (for $readmemh)."""
import sys
data = open(sys.argv[1], "rb").read()
data += b"\x00" * (-len(data) % 4)
open(sys.argv[2], "w").write("\n".join(f"{int.from_bytes(data[i:i+4], 'little'):08x}" for i in range(0, len(data), 4)) + "\n")
