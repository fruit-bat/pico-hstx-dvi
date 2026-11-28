#!/usr/bin/env python3
# Turns an 8x8 font in GNU Unifont's .hex format (a line "CODE:16 hex digits"
# a glyph, a byte a row, the leftmost pixel in the top bit) into src/font_inv.c:
# the 95 glyphs of ASCII 32 (space) to 126 (~), 8 bytes each.
#
# src/font_inv.c is made from Viznut's unscii-8-thin, which is in the public
# domain (as is the bolder unscii-8, which would do as well):
#   curl -O http://viznut.fi/unscii/unscii-8-thin.hex
#   python3 tools/hex2font8x8.py unscii-8-thin.hex > src/font_inv.c

import os
import sys

FIRST, LAST = 32, 126


def main():
	if len(sys.argv) != 2:
		sys.exit("usage: hex2font8x8.py font.hex > font_inv.c")
	glyphs = {}
	with open(sys.argv[1]) as f:
		for line in f:
			line = line.strip()
			if not line or ":" not in line:
				continue
			code, bits = line.split(":", 1)
			if len(bits) == 16:
				glyphs[int(code, 16)] = bytes.fromhex(bits)
	missing = [c for c in range(FIRST, LAST + 1) if c not in glyphs]
	if missing:
		sys.exit("missing 8x8 glyphs for: " + " ".join("%02X" % c for c in missing))

	out = sys.stdout
	out.write("// Made by tools/hex2font8x8.py from Viznut's %s, public domain:\n" % os.path.splitext(os.path.basename(sys.argv[1]))[0])
	out.write("// http://viznut.fi/unscii/\n\n")
	out.write('#include "font_inv.h"\n\n')
	out.write("#ifndef _IMG_ASSET_SECTION\n#define _IMG_ASSET_SECTION \".data\"\n#endif\n\n")
	out.write('const char __attribute__((aligned(4), section(_IMG_ASSET_SECTION ".font_8x8"))) font_8x8[] = {\n')
	for c in range(FIRST, LAST + 1):
		name = "<space>" if c == 32 else chr(c)
		row = ", ".join("0x%02X" % b for b in glyphs[c])
		out.write("  %s,  /* %s */\n" % (row, name.replace("*/", "* /")))
	out.write("};\n")


if __name__ == "__main__":
	main()
