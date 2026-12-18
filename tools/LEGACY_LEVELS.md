# Legacy level conversion

`convert_legacy_levels.py` writes compressed JSON copies of supplied JSON or
XML levels, converting the old rectangle fields. It never edits its inputs.

```sh
python3 tools/convert_legacy_levels.py --output /path/to/output /path/to/level.xml.z
```

JSON and XML inputs can be plain or zlib compressed. Use
`--include-unchanged` to also copy levels without legacy rectangles. Numbered
compressed snapshots are given normal `.json.z` filenames in the output.

`import_converted_levels.py` can add validated copies to an existing OpenEgg
save. It requires a JSON list of `{name, mode, status}` results with both
`play` and `edit` marked `PASS`; it previews by default and writes only with
`--apply`. It preserves existing entries and backs up the TOC. Source game
files are required separately. Audio-preview `.jef` files are not generated.
