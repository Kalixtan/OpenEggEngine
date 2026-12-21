"""Read FSA containers and BCI bitmaps. Pillow is needed only for images."""
from __future__ import annotations

from dataclasses import dataclass
from io import BytesIO
from pathlib import Path
import struct

FSA_MAGIC = 0x00BFF5A7


@dataclass(frozen=True)
class BciImage:
    width: int
    height: int
    encoding: int
    indices: bytes
    header: bytes
    trailing: bytes = b''

    def to_image(self, palette=None, transparent_index=None):
        """Return a Pillow P image; palette is up to 16 RGB or RGBA tuples.

        The default grayscale palette displays indices, not the game's colours.
        Animation colours normally come from a runtime-generated palette.
        """
        from PIL import Image
        image = Image.frombytes('P', (self.width, self.height), self.indices)
        colours = list(palette) if palette is not None else [(i * 17,) * 3 for i in range(16)]
        if len(colours) > 16 or any(len(c) not in (3, 4) or any(not 0 <= v <= 255 for v in c) for c in colours):
            raise ValueError('palette must contain at most 16 RGB or RGBA byte tuples')
        image.putpalette([v for colour in colours for v in colour[:3]] + [0] * (768 - len(colours) * 3))
        if any(len(c) == 4 for c in colours):
            image.info['transparency'] = bytes(c[3] if len(c) == 4 else 255 for c in colours)
        if transparent_index is not None:
            if not 0 <= transparent_index <= 15:
                raise ValueError('transparent index must be between 0 and 15')
            image.info['transparency'] = transparent_index
        return image


def read_bci(data: bytes) -> BciImage:
    if len(data) < 16 or data[:4] != b'BCI ':
        raise ValueError('invalid BCI header')
    half_width, height, unpacked_size, encoding = struct.unpack_from('<HHII', data, 4)
    if not half_width or not height or unpacked_size != half_width * height:
        raise ValueError('invalid BCI dimensions or unpacked size')
    if unpacked_size > 128 * 1024 * 1024:
        raise ValueError('BCI image is too large')
    pos = 16
    packed = bytearray()
    if not (encoding & 1):
        if len(data) - pos < unpacked_size:
            raise ValueError('truncated packed BCI pixels')
        packed.extend(data[pos:pos + unpacked_size])
        pos += unpacked_size
    else:
        while len(packed) < unpacked_size:
            if pos + 2 > len(data):
                raise ValueError('truncated BCI run')
            colour, count = data[pos:pos + 2]
            pos += 2
            if count == 255:
                if pos == len(data):
                    raise ValueError('truncated extended BCI run')
                count = data[pos] * 255
                pos += 1
            if not count or count > unpacked_size - len(packed):
                raise ValueError('invalid BCI run length')
            packed.extend(bytes([colour]) * count)
    indices = bytearray(unpacked_size * 2)
    indices[0::2] = bytes(c & 15 for c in packed)
    indices[1::2] = bytes(c >> 4 for c in packed)
    return BciImage(half_width * 2, height, encoding, bytes(indices), data[:16], data[pos:])


@dataclass(frozen=True)
class Entry:
    name: str
    offset: int
    size: int
    header: bytes
    data: bytes

    def image(self, palette=None, transparent_index=None):
        """Decode BCI or a Pillow-supported image entry."""
        if self.data.startswith(b'BCI '):
            return read_bci(self.data).to_image(palette, transparent_index)
        from PIL import Image
        image = Image.open(BytesIO(self.data))
        image.load()
        return image


@dataclass(frozen=True)
class FsaFile:
    header: bytes
    entries: tuple[Entry, ...]
    data: bytes

    @classmethod
    def open(cls, path):
        return cls.from_bytes(Path(path).read_bytes())

    @classmethod
    def from_bytes(cls, data):
        if len(data) < 64 or struct.unpack_from('<I', data)[0] != FSA_MAGIC:
            raise ValueError('invalid FSA header')
        count = struct.unpack_from('<H', data, 8)[0]
        start = 64 + count * 128
        if start > len(data):
            raise ValueError('truncated FSA directory')
        entries = []
        for i in range(count):
            header = data[64 + 128 * i:64 + 128 * (i + 1)]
            offset, size = struct.unpack_from('<II', header)
            if offset > len(data) - start or size > len(data) - start - offset:
                raise ValueError(f'entry {i} extends beyond the file')
            name = header[12:68].split(b'\0', 1)[0].decode('utf-8', 'replace')
            entries.append(Entry(name, start + offset, size, header, data[start + offset:start + offset + size]))
        return cls(data[:64], tuple(entries), data)


def generated_palette(fill, outline):
    """Build the engine's 16-entry animation palette from RGB byte colours."""
    if any(len(c) != 3 or any(not 0 <= v <= 255 for v in c) for c in (fill, outline)):
        raise ValueError('colours must be RGB byte tuples')
    result = [(0, 0, 0, 0)] * 16
    for i in range(5):
        alpha = int((1.0 - i / 6.0) * 255)
        result[1 + i] = (*fill, alpha)
        result[6 + i] = (*outline, alpha)
        result[11 + i] = tuple(int(a + (b - a) * (i + 1) / 6.0 + 0.5)
                               for a, b in zip(fill, outline)) + (255,)
    return result


def read_named_colours(path):
    """Read the game's name and RGB float rows from colours.dat."""
    import math
    colours = {}
    for line in Path(path).read_text(encoding='utf-8-sig').splitlines():
        fields = line.split()
        if len(fields) < 4:
            continue
        try:
            channels = tuple(float(value) for value in fields[1:4])
            if not all(math.isfinite(value) for value in channels):
                continue
            colours[fields[0]] = tuple(int(value * 255) & 255 for value in channels)
        except ValueError:
            continue
    return colours


def colourise_mask(image, fill, outline):
    """Preview the engine's red/blue weighted mask using two RGB colours."""
    from PIL import Image
    rgba = image.convert('RGBA')
    pixels = []
    for red, _green, blue, alpha in rgba.getdata():
        total = red + blue
        if not total:
            pixels.append((0, 0, 0, 0))
            continue
        rgb = tuple((fill[i] * red + outline[i] * blue) // total for i in range(3))
        pixels.append((*rgb, alpha * min(255, total) // 255))
    result = Image.new('RGBA', rgba.size)
    result.putdata(pixels)
    return result
