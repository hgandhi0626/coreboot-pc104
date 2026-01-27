#!/usr/bin/env python3
# vbe_modeinfo_inspect.py
# Usage: python3 vbe_modeinfo_inspect.py /path/to/pci1022.bin

import sys, struct

if len(sys.argv) < 2:
    print("Usage: python3 vbe_modeinfo_inspect.py /path/to/rom.bin")
    sys.exit(1)

F = sys.argv[1]
data = open(F, "rb").read()
n = len(data)

def u16le(b, o): return struct.unpack_from("<H", b, o)[0]
def u32le(b, o): return struct.unpack_from("<I", b, o)[0]

def find_vesa_offsets(b):
    offs = []
    pos = 0
    while True:
        pos = b.find(b'VESA', pos)
        if pos == -1: break
        offs.append(pos)
        pos += 4
    return offs

vesa = find_vesa_offsets(data)
print("Found %d VESA signature(s) at offsets %s" % (len(vesa), [hex(x) for x in vesa]))

for off in vesa:
    print("\n--- VESA @ file offset 0x%X ---" % off)
    # attempt to parse controller structure (best-effort)
    if off + 0x14 <= n:
        ver = u16le(data, off+4)
        vmode_ptr = u32le(data, off+0x0E)
        totmem = u16le(data, off+0x12) if off+0x12 < n else 0
        print("Raw VBE version word: 0x%04X -> %d.%02d" % (ver, ver>>8, ver & 0xff))
        print("Raw VideoModePtr (DWORD): 0x%08X" % vmode_ptr)
        print("Total memory (64KB blocks): %d -> %d KB" % (totmem, totmem*64))
    else:
        print("Block too small to parse header")

    # Try to find a 0xFFFF-terminated mode list near the VESA block
    search_start = max(0, off + 0x20)
    search_end = min(n, off + 0x2000)   # search region (adjustable)
    modes = None
    for p in range(search_start, search_end - 2, 2):
        # quick check: don't start at 0xFFFF (end marker) and expect at least 2 entries
        if u16le(data, p) == 0xFFFF: 
            continue
        # look ahead for termination within next 512 bytes
        term = None
        for q in range(p+2, min(p+512, search_end-1), 2):
            if u16le(data, q) == 0xFFFF:
                term = q
                break
        if term:
            # extract modes
            modes = [u16le(data, r) for r in range(p, term, 2)]
            print("Mode list found at offsets 0x%X..0x%X  (count=%d)" % (p, term, len(modes)))
            print("Modes (hex):", " ".join("0x%04X" % m for m in modes[:60]))
            break

    if not modes:
        print("No plausible mode list found near this VESA block (searched 0x%X..0x%X)" % (search_start, search_end))
        continue

    # For each mode, try to find a ModeInfo struct for it
    # ModeInfo struct is typically 256 bytes; first field = ModeAttributes (u16),
    # at offset 0x00; Mode number may appear in the table as well.
    # Heuristic: search for the 16-bit mode number in data and probe next 256 bytes
    print("\nSearching for ModeInfo structures for the first 40 modes (be patient)...")
    found_any = False
    for idx, mode in enumerate(modes[:40]):
        modehex = mode
        found = False
        # search for occurrences of mode number as u16le
        p = 0
        while True:
            p = data.find(struct.pack("<H", modehex), p)
            if p == -1: break
            # candidate: ensure we have 256 bytes after p
            if p + 256 <= n:
                # read ModeAttributes (u16) at p (we treat candidate block as ModeInfo)
                mode_attr = u16le(data, p)
                # sanity heuristics on ModeAttributes:
                # bit0 = mode supported in hardware (should be 1 usually); check low bits plausibility
                # check plausible winA/winB etc not performed here — this is heuristic
                # If mode_attr looks reasonable, report it
                print("Mode 0x%04X candidate ModeInfo at 0x%X: ModeAttributes=0x%04X  (bit14 LFB=%d)" %
                      (modehex, p, mode_attr, (mode_attr >> 14) & 1))
                found_any = True
                found = True
                # break on first plausible candidate per mode to reduce noise
                break
            p += 1
        if not found:
            print("Mode 0x%04X: No ModeInfo candidate found in ROM region (heuristic)" % (modehex))
    if not found_any:
        print("No ModeInfo candidates found for these modes (heuristic). That suggests mode info blocks might be located at runtime or the ROM layout is nonstandard.")
    print("--- done with this VESA block ---")

print("\nDONE")