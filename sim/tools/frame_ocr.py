# OCR for OledMenu simulator --ascii dumps: decodes text bands using the
# glyph bitmaps from the library's own font header, so frames can be read
# as text instead of by eye.
#
#   python ocr.py <frame.txt> <fonts128x64.h>
#
# A glyph matches only if its box equals the frame exactly, so overlapping
# text shows up as '?'.
import re
import sys

W = 128


def load_fonts(path):
    src = open(path, encoding="utf-8", errors="replace").read()
    fonts = {}
    for m in re.finditer(r"uint8_t\s+(\w+)\[\]\s*(?:PROGMEM)?\s*=\s*\{(.*?)\};", src, re.S):
        name, body = m.group(1), m.group(2)
        data = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{1,2})", body)]
        if len(data) < 4:
            continue
        first, count = data[2], data[3]
        base = 4 + count * 4  # glyph data follows the jump table; glyph offsets are relative to it
        glyphs = []
        for c in range(count):
            o = 4 + c * 4
            off = (data[o] << 8) | data[o + 1]
            size, adv = data[o + 2], data[o + 3]
            if size == 0:
                continue
            # Column-major bitmap, one byte per column, bit j = pixel row j.
            cols = data[base + off:base + off + size]
            if len(cols) != size:
                continue
            ch = chr(first + c)
            if not (ch.isalnum() or ch in " .,:/()<>-+#!?_'\"%&*=[]"):
                continue
            glyphs.append((ch, cols, adv))
        fonts[name] = (glyphs, data[1])  # (glyphs, height)
    return fonts


def decode(band, glyphs, height):
    """band: 7 rows of ink ('#'). Strict glyph matching; '?' where nothing fits."""
    on = [[band[j][x] == "#" for x in range(W)] for j in range(height)]
    col_ink = [any(on[j][x] for j in range(height)) for x in range(W)]
    if not any(col_ink):
        return ""
    last = max(x for x in range(W) if col_ink[x])
    out = []
    x = 0
    while x <= last:
        found = None
        if col_ink[x]:
            for ch, cols, adv in glyphs:
                w = len(cols)
                if x + w > W:
                    continue
                ok = True
                for cx in range(w):
                    colbits = cols[cx]
                    for j in range(height):
                        if bool(colbits >> j & 1) != on[j][x + cx]:
                            ok = False
                            break
                    if not ok:
                        break
                if ok:
                    found = (ch, adv)
                    if ch != " ":
                        break
        if found is None:
            if col_ink[x]:
                out.append("?")
                x += 1
            else:
                # blank run: one space, jump to the next inked column
                if out and out[-1] != " ":
                    out.append(" ")
                x += 1
                while x <= last and not col_ink[x]:
                    x += 1
        else:
            out.append(found[0])
            x += max(found[1], len(cols_of(found, glyphs)), 1)
    return "".join(out)


def cols_of(found, glyphs):
    for ch, cols, adv in glyphs:
        if ch == found[0] and adv == found[1]:
            return cols
    return []


def main():
    frame_path, font_path = sys.argv[1], sys.argv[2]
    fonts = load_fonts(font_path)
    lines = [l.rstrip("\r\n") for l in open(frame_path, encoding="utf-8", errors="replace")]
    lines = [l for l in lines if len(l) == W and set(l) <= set("#.")]
    H = len(lines)
    if H != 64:
        print("warning: %d pixel rows (expected 64)" % H)

    def is_bar_top(y):
        return y < H and lines[y].count("#") >= W * 0.95

    # Content row k occupies y = 10 + 9k. Menu rows draw their text at +1
    # (inside the 9px bar when highlighted); full-screen list rows draw at +0.
    bands = [0]
    for k in range(6):
        y0 = 10 + 9 * k
        if y0 + 8 >= H:
            continue
        if is_bar_top(y0):
            bands.append((y0 + 1, True))
        elif any(ch == "#" for ch in "".join(lines[y0 + 1:y0 + 8])):
            bands.append((y0 + 1, False))
        elif any(ch == "#" for ch in "".join(lines[y0:y0 + 7])):
            bands.append((y0, False))
    for b in bands:
        s, inv = (b, False) if isinstance(b, int) else b
        if s + 7 > H:
            continue
        band = lines[s:s + 7]
        if not any("#" in r for r in band):
            continue
        if inv:
            band = ["".join("." if ch == "#" else "#" for ch in r) for r in band]
        best = None
        for name, (glyphs, height) in fonts.items():
            if height > 7:
                continue
            text = decode(band, glyphs, height)
            if not text.strip():
                continue
            cand = (text.count("?"), -len(text.replace(" ", "").replace("?", "")), name, text.strip())
            if best is None or cand < best:
                best = cand
        if best is not None:
            print("y=%2d %s%-24s (unsolved=%d)" % (s, "[inv] " if inv else "      ", best[3], best[0]))


if __name__ == "__main__":
    main()
