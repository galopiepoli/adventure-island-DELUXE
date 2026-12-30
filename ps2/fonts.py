"""Embed only the two libre UI fonts. No cartridge data goes into this file."""
from pathlib import Path

for name in ("Atkinson", "PressStart2P"):
    data = Path(f"assets/{name}.ttf").read_bytes()
    print(f"alignas(16) static const unsigned char {name}[] = {{")
    for i in range(0, len(data), 32):
        print(",".join(map(str, data[i:i+32])) + ",")
    print("};")
