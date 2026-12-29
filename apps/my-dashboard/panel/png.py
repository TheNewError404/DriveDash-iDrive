# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# writes an image as the smallest of several equal PNG files, since iDrive limits the size of the images ZIP
import zlib

from PIL import Image, ImageChops


# a PNG file is a list of parts, each with its length before it and a checksum behind it
def written(parts):
    file = bytearray(b"\x89PNG\r\n\x1a\n")
    for name, content in parts:
        file += len(content).to_bytes(4, "big") + name + content
        file += zlib.crc32(content, zlib.crc32(name)).to_bytes(4, "big")
    return bytes(file)


# each pixel as it is, less its left neighbour or less the one above: the PNG filters 0, 1 and 2
def filtered(image):
    yield 0, image
    for kind, offset in ((1, (1, 0)), (2, (0, 1))):
        neighbour = Image.new("RGBA", image.size)
        neighbour.paste(image, offset)
        yield kind, ImageChops.subtract_modulo(image, neighbour)


def encode(image):
    width, height = image.size
    row = 4 * width
    best = None
    for kind, pixels in filtered(image):
        data = pixels.tobytes()
        lines = b"".join(bytes((kind,)) + data[at:at + row] for at in range(0, len(data), row))
        for strategy in (zlib.Z_DEFAULT_STRATEGY, zlib.Z_FILTERED):
            packer = zlib.compressobj(9, zlib.DEFLATED, 15, 9, strategy)
            packed = packer.compress(lines) + packer.flush()
            if best is None or len(packed) < len(best):
                best = packed
    # eight bits for each of red, green, blue and alpha, packed, filtered and not interlaced
    head = width.to_bytes(4, "big") + height.to_bytes(4, "big") + bytes((8, 6, 0, 0, 0))
    return written([(b"IHDR", head), (b"IDAT", best), (b"IEND", b"")])
