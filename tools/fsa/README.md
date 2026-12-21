# FSA and BCI tools

Read animation containers and their bitmap entries with Python. Install Pillow
(`python3 -m pip install Pillow`) to create or view images.

## Graphical viewer

```sh
python3 tools/fsa/gui.py
python3 tools/fsa/gui.py path/to/extracted/game_data
```

Choose a folder and expand the tree to browse FSA, BCI and ordinary images.
Select a file to see its entries; unknown entries can still be exported. The
viewer finds `Platformer/colours.dat` when you open a game-data folder. You can
also load it manually and choose one numbered colour scheme. The viewer uses
the scheme's background and, where it can identify the calling script, that
asset's fill and outline colour roles. Otherwise it uses the common interaction
colours. Disable **Use colours.dat** to choose the three colours manually.
Use **Apply palette** to switch conversion on or off. With it on, BCI and
16-colour indexed images use the selected palette; direct-colour images are
treated as red/blue fill and outline masks, with green transparent. With it
off, images keep their source colours and BCI indices are shown in grayscale.
Mask conversion is a preview and may look wrong for images that were not made
as masks. Script-specific overrides are not always detectable.

Drag to pan and use the mouse wheel to zoom. Play previews image entries at the
chosen FPS; timing is a preview setting, not extracted game animation timing.
It defaults to 10 FPS, the most common rate in a sample of multi-frame entity
animations with a directly identifiable script duration. Actual rates vary.
The viewer centres each image and does not infer an in-game origin: positioning
can depend on the calling script. Export image saves the displayed frame;
Export entry saves its original bytes.

```sh
python3 tools/fsa/view.py path/to/animation.fsa
python3 tools/fsa/view.py path/to/animation.fsa --extract output
python3 tools/fsa/view.py path/to/frame.bci --extract output
```

The listing includes container and entry headers as hex, offsets and sizes.
Extraction writes each original entry and a PNG when Pillow can decode it.
BCI PNGs use a grayscale index palette by default, not the game's colours.
Pass `--transparent-index 0` if that suits the asset you are inspecting.

For Python projects, add this directory to `sys.path` and use `FsaFile.open`,
`Entry.image`, or `read_bci`. `BciImage.to_image` accepts a 16-colour RGB/RGBA
palette. The API retains the original bytes and headers for formats it does
not interpret. It does not recreate animation timing or game palette state.

```python
from tools.fsa.fsa import FsaFile, read_bci

asset = FsaFile.open('animation.fsa')
for entry in asset.entries:
    print(entry.name, entry.offset, entry.size)
    if entry.data.startswith(b'BCI '):
        frame = read_bci(entry.data)
        frame.to_image().save(entry.name + '.png')
```
