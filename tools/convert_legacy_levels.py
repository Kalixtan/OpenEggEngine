#!/usr/bin/env python3
"""Convert legacy Sound Shapes level tables to compressed JSON copies.

Requires user-supplied level data. Originals are never modified. XML conversion
preserves the scalar and table conventions used by OpenEgg's XML loader.
"""
import argparse
import json
import math
from pathlib import Path
import re
import struct
import sys
import xml.etree.ElementTree as ET
import zlib

SUFFIXES = ('.json.z', '.xml.z', '.json', '.xml')
RECTANGLES = {'Platformer_EntityPacks_GroundResizeNoRotate',
              'Platformer_EntityPacks_GroundResizeNoRotateFire',
              'Platformer_EntityPacks_GroundResizeNoRotateNoClimb'}
CORNERS = ('ax', 'ay', 'bx', 'by', 'cx', 'cy', 'dx', 'dy')
BOUNDS = ('minx', 'miny', 'maxx', 'maxy')
NUMBER = re.compile(r'^\s*[+-]?(?:(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?)$')
INTEGER = re.compile(r'^[+-]?\d+$')


def f32(value):
    return struct.unpack('>f', struct.pack('>f', value))[0]


def xml_leaf(value):
    value = value or ''
    if NUMBER.fullmatch(value):
        number = float(value)
        if INTEGER.fullmatch(value) and -2147483648 <= number <= 2147483647:
            return int(number)
        number = f32(number)
        if not math.isfinite(number): raise ValueError('non-finite XML number')
        return number
    return value


def xml_table(node):
    values = {}
    for index, child in enumerate(node):
        if child.tag not in ('element', 'tableElement'): continue
        key = child.get('key')
        if key is None: key = index
        elif re.fullmatch(r'-?\d+', key): key = int(key)
        value = xml_leaf(child.get('value')) if child.tag == 'element' else xml_table(child)
        values[key] = value
    if not values: return {}
    numeric = [key for key in values if isinstance(key, int)]
    if numeric:
        if len(numeric) != len(values) or sorted(numeric) != list(range(len(values))):
            raise ValueError('mixed or sparse XML table cannot be represented faithfully as JSON')
        return [values[index] for index in range(len(values))]
    return values


def load_level(path):
    raw = path.read_bytes()
    if path.name.endswith('.z') or re.search(r'\.(?:json|xml)\.z_\d+$', path.name): raw = zlib.decompress(raw)
    text = raw.decode('utf-8-sig')
    if '.json' in path.name: return json.loads(text)
    text = re.sub(r'^\s*<\?xml[^?]*\?>', '', text, count=1)
    return xml_table(ET.fromstring('<level-root>' + text + '</level-root>'))


def distance(x1, y1, x2, y2):
    x = f32(f32(x2) - f32(x1)); y = f32(f32(y2) - f32(y1))
    return f32(math.sqrt(f32(f32(x*x) + f32(y*y))))


def convert_rectangle(entity):
    if entity.get('entType') not in RECTANGLES: return False
    present_bounds = [key for key in BOUNDS if entity.get(key) is not None]
    present_corners = [key for key in CORNERS if entity.get(key) is not None]
    if not present_bounds and not present_corners and not any(entity.get(k) is not None for k in ('rotationx','rotationy')):
        return False
    if present_bounds:
        if len(present_bounds) != len(BOUNDS): raise ValueError('incomplete rectangle bounds')
        minx, miny, maxx, maxy = (float(entity[key]) for key in BOUNDS)
        entity.update(ax=minx, ay=miny, bx=maxx, by=miny, cx=maxx, cy=maxy, dx=minx, dy=maxy)
    present_corners = [key for key in CORNERS if entity.get(key) is not None]
    if present_corners:
        if len(present_corners) != len(CORNERS): raise ValueError('incomplete rectangle corner data')
        ax, ay, bx, by, cx, cy, dx, dy = (float(entity[key]) for key in CORNERS)
        if not all(math.isfinite(x) for x in (ax,ay,bx,by,cx,cy,dx,dy)): raise ValueError('non-finite rectangle corner')
        abx, aby, adx, ady = bx-ax, by-ay, dx-ax, dy-ay
        wa, ha = math.hypot(abx,aby), math.hypot(adx,ady)
        tolerance = 0.0001 * max(wa, ha, 1.0)
        if wa == 0 or ha == 0 or math.hypot(cx-(bx+dx-ax),cy-(by+dy-ay)) > tolerance or abs(abx*adx+aby*ady) > 0.0001*wa*ha:
            raise ValueError('corner geometry cannot be preserved as a rectangle')
        entity['w'] = distance(ax, ay, bx, by)
        entity['h'] = distance(ax, ay, dx, dy)
    if entity.get('rotationx') is not None:
        if entity.get('rotationy') is None: raise ValueError('incomplete old rotation')
        entity['rx'], entity['ry'] = entity['rotationx'], entity['rotationy']
    for key in (*BOUNDS, *CORNERS, 'rotationx', 'rotationy'): entity.pop(key, None)
    entity.setdefault('rx', 1); entity.setdefault('ry', 0)
    return True


def convert_level(doc):
    if not isinstance(doc, dict): raise ValueError('level must be a table/object')
    count = 0
    for key in ('entities', 'entitiesB'):
        if key not in doc: continue
        if not isinstance(doc[key], list): raise ValueError(key + ' must be an indexed array')
        for entity in doc[key]:
            if not isinstance(entity, dict): raise ValueError(key + ' contains a non-object entry')
            count += convert_rectangle(entity)
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('inputs', nargs='+', type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--include-unchanged', action='store_true', help='also copy levels without legacy rectangles')
    args = parser.parse_args(); args.output.mkdir(parents=True, exist_ok=True)
    failures = 0
    for path in args.inputs:
        suffix = next((s for s in SUFFIXES if path.name.endswith(s)), None)
        snapshot = re.fullmatch(r'(.+)\.(?:json|xml)\.z_(\d+)', path.name)
        if not suffix and not snapshot:
            print(f'{path}: unsupported extension', file=sys.stderr); failures += 1; continue
        output_name = snapshot.group(1) + '__snapshot_' + snapshot.group(2) if snapshot else path.name[:-len(suffix)]
        dest = args.output / (output_name + '.json.z')
        try:
            if dest.exists(): raise ValueError('output already exists')
            doc = load_level(path); count = convert_level(doc)
            if not count and not args.include_unchanged: print(f'{path.name}: no legacy rectangles; skipped'); continue
            if not count and suffix == '.json.z':
                dest.write_bytes(path.read_bytes())
            else:
                encoded = json.dumps(doc, ensure_ascii=False, allow_nan=False, separators=(',', ':')).encode('utf-8')
                dest.write_bytes(zlib.compress(encoded))
            print(f'{path.name} -> {dest.name}: {count} rectangle(s)')
        except (OSError, ValueError, TypeError, OverflowError, UnicodeError, ET.ParseError, zlib.error) as error:
            failures += 1; print(f'{path.name}: {error}', file=sys.stderr)
    return 1 if failures else 0

if __name__ == '__main__': raise SystemExit(main())
