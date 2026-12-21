#!/usr/bin/env python3
"""Inspect an FSA/BCI and optionally export entries or PNG images."""
import argparse
import json
from pathlib import Path
import sys

from fsa import FsaFile, read_bci


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('file', type=Path)
    parser.add_argument('--extract', type=Path, help='directory for original entries and decoded PNGs')
    parser.add_argument('--transparent-index', type=int, help='make this BCI palette index transparent')
    args = parser.parse_args()
    data = args.file.read_bytes()
    if args.extract:
        args.extract.mkdir(parents=True, exist_ok=True)
    if data.startswith(b'BCI '):
        bci = read_bci(data)
        print(json.dumps({'type': 'BCI', 'width': bci.width, 'height': bci.height,
                          'encoding': bci.encoding, 'header_hex': bci.header.hex(),
                          'trailing_bytes': len(bci.trailing)}, indent=2))
        if args.extract:
            bci.to_image(transparent_index=args.transparent_index).save(args.extract / 'bitmap.png')
        return
    fsa = FsaFile.from_bytes(data)
    listing = {
        'type': 'FSA',
        'size': len(data),
        'header_hex': fsa.header.hex(),
        'entries': [
            {'index': i, 'name': entry.name, 'offset': entry.offset,
             'size': entry.size, 'header_hex': entry.header.hex()}
            for i, entry in enumerate(fsa.entries)
        ],
    }
    print(json.dumps(listing, indent=2))
    if args.extract:
        for i, entry in enumerate(fsa.entries):
            name = Path(entry.name.replace('\\', '/')).name or 'unnamed'
            name = ''.join(c if c.isalnum() or c in '._-' else '_' for c in name)
            target = args.extract / f'{i:04d}_{name}'
            target.write_bytes(entry.data)
            try:
                image = entry.image(transparent_index=args.transparent_index)
                image.save(target.with_suffix(target.suffix + '.png'))
            except (ValueError, OSError, ImportError) as exc:
                print(f'{entry.name}: image not exported: {exc}', file=sys.stderr)


if __name__ == '__main__':
    main()
