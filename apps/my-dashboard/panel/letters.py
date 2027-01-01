# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the characters that Chrono draws by itself: their shapes at each size, as a header for the page
import string

from PIL import Image, ImageDraw
from ids import US
from ink import FINE, MINUS, face, pitch, width_of

# name of the font in the page, size, whether it is the numbers' weight, characters; - stands for the longer dash
FIGURES, NAMES = "0123456789.-", string.ascii_letters + string.digits + " -/.%"
FULL = NAMES + ",?':+"
FONTS = (("b118", 118, True, FIGURES), ("b96", 96, True, FIGURES), ("b54", 54, True, FIGURES),
         ("b46", 46, True, FIGURES + "+"), ("b42", 42, True, FIGURES), ("b38", 38, True, FIGURES + "+"),
         ("b36", 36, True, FIGURES + "+"), ("n40", 40, False, FULL), ("n38", 38, False, FULL),
         ("n36", 36, False, string.digits + "-"), ("n34", 34, False, FULL), ("n30", 30, False, NAMES),
         ("n28", 28, False, NAMES), ("n26", 26, False, NAMES), ("n24", 24, False, "hpsgkm/%" + "ft" * US))
PAD = 3


# the character's coverage in 16 steps, with the place of its upper left corner from the start of the baseline
def shape(char, size, bold):
    text = MINUS if char == "-" else char
    wide, high = round(width_of(text, size, bold)) + 2 * PAD, size + size // 3
    mask = Image.new("L", (wide * FINE, high * FINE))
    ImageDraw.Draw(mask).text((PAD * FINE, size * FINE), text, 255, font=face(size, bold), anchor="ls")
    small = mask.resize((wide, high), Image.Resampling.BOX).point([(a + 8) // 17 for a in range(256)])
    box = small.getbbox()
    if not box:
        return 0, 0, 0, 0, []
    return box[0] - PAD, box[1] - size, box[2] - box[0], box[3] - box[1], list(small.crop(box).getdata())


def header():
    bits, letters, fonts = [], [], []
    for _, size, bold, chars in FONTS:
        fonts.append(f"{{{len(letters)}, {len(chars)}, {pitch(size)}}}")
        for char in chars:
            left, top, wide, high, steps = shape(char, size, bold)
            advance = round(width_of(MINUS if char == "-" else char, size, bold) * 64)
            letters.append(f"{{{ord(char)}, {left}, {top}, {wide}, {high}, {advance}, {len(bits)}}}")
            steps += [0] * (len(steps) % 2)
            bits += [low | high << 4 for low, high in zip(steps[::2], steps[1::2])]
    rows = lambda items, n: ",\n".join("    " + ", ".join(items[i:i + n]) for i in range(0, len(items), n))
    names = ", ".join(name for name, *_ in FONTS)
    return "\n".join((
        "// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0",
        "// written by panel/letters.py while the page is built",
        f"enum Font {{ {names} }};",
        "struct Letter { int code, left, top, wide, high, advance; unsigned at; };",
        "struct Letters { int first, count, pitch; };",
        f"static const Letters fonts[] = {{\n{rows(fonts, 6)}}};",
        f"static const Letter letters[] = {{\n{rows(letters, 4)}}};",
        f"static const unsigned char letter_bits[] = {{\n{rows([str(b) for b in bits], 40)}}};", ""))
