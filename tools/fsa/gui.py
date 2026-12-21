#!/usr/bin/env python3
"""Browse folders and preview FSA, BCI and Pillow-supported images."""
import sys
import re
import tkinter as tk
from tkinter import ttk, filedialog, messagebox, colorchooser
from pathlib import Path

try:
    from PIL import Image, ImageTk, ImageSequence
except ImportError:
    raise SystemExit('Install Pillow first: python3 -m pip install Pillow')
from fsa import BciImage, FsaFile, Entry, colourise_mask, generated_palette, read_named_colours

IMAGE_TYPES = {'.fsa', '.bci', '.png', '.jpg', '.jpeg', '.gif', '.bmp', '.tga', '.tif', '.tiff', '.webp', '.dds'}


class Viewer(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title('OpenEgg FSA viewer')
        self.geometry('1200x750')
        self.minsize(800, 500)
        self.paths = {}
        self.entries = []
        self.images = []
        self.frame_index = 0
        self.path = None
        self.zoom = 2.0
        self.pan = [0.0, 0.0]
        self.drag = None
        self.photo = None
        self.timer = None
        self.playing = False
        self.fill = (220, 190, 120)
        self.outline = (55, 40, 35)
        self.background = (68, 68, 68)
        self.named_colours = {}
        self.scheme_name = tk.StringVar()
        self.scheme_roles = ('interact_fill', 'interact_out')
        self.use_named_colours = tk.BooleanVar(value=False)
        self.apply_palette = tk.BooleanVar(value=True)
        self.speed = tk.StringVar(value='10')
        self.status = tk.StringVar(value='Choose a folder to begin.')
        self.details = tk.StringVar(value='')
        self._build()
        self.protocol('WM_DELETE_WINDOW', self.close)

    def _build(self):
        bar = ttk.Frame(self, padding=5); bar.pack(fill='x')
        ttk.Button(bar, text='Open folder', command=self.choose_folder).pack(side='left')
        ttk.Button(bar, text='Open file', command=self.choose_file).pack(side='left', padx=3)
        ttk.Button(bar, text='Export image', command=self.export).pack(side='left', padx=3)
        ttk.Button(bar, text='Export entry', command=self.export_entry).pack(side='left', padx=3)
        ttk.Checkbutton(bar, text='Apply palette', variable=self.apply_palette,
                        command=self.draw).pack(side='left', padx=10)
        self.colour_controls = ttk.Frame(self, padding=(5, 0, 5, 5))
        ttk.Checkbutton(self.colour_controls, text='Use colours.dat', variable=self.use_named_colours,
                        command=self.update_colour_controls).pack(side='left')
        self.named_controls = ttk.Frame(self.colour_controls)
        ttk.Button(self.named_controls, text='Load colours.dat', command=self.choose_colours).pack(side='left')
        ttk.Label(self.named_controls, text='Scheme:').pack(side='left', padx=(8, 2))
        self.scheme_names = ttk.Combobox(self.named_controls, textvariable=self.scheme_name, state='readonly', width=18)
        self.scheme_names.pack(side='left')
        self.scheme_names.bind('<<ComboboxSelected>>', lambda e: self.apply_scheme())
        self.manual_controls = ttk.Frame(self.colour_controls)
        for name, label in (('fill', 'Fill'), ('outline', 'Outline'), ('background', 'Background')):
            ttk.Button(self.manual_controls, text=label, command=lambda n=name: self.pick_colour(n)).pack(side='left', padx=2)
        self.manual_controls.pack(side='left', padx=4)
        panes = ttk.Panedwindow(self, orient='horizontal'); panes.pack(fill='both', expand=True, padx=5)
        self.panes = panes
        folder = ttk.Frame(panes); panes.add(folder, weight=2)
        ttk.Label(folder, text='Folders and images').pack(anchor='w')
        self.tree = ttk.Treeview(folder, show='tree', selectmode='browse')
        scroll = ttk.Scrollbar(folder, orient='vertical', command=self.tree.yview)
        self.tree.configure(yscrollcommand=scroll.set); scroll.pack(side='right', fill='y'); self.tree.pack(fill='both', expand=True)
        self.tree.bind('<<TreeviewOpen>>', self.expand_folder)
        self.tree.bind('<<TreeviewSelect>>', self.select_path)
        frames = ttk.Frame(panes); panes.add(frames, weight=1)
        ttk.Label(frames, text='Images / entries').pack(anchor='w')
        self.list = tk.Listbox(frames, exportselection=False)
        scroll = ttk.Scrollbar(frames, orient='vertical', command=self.list.yview)
        self.list.configure(yscrollcommand=scroll.set); scroll.pack(side='right', fill='y'); self.list.pack(fill='both', expand=True)
        self.list.bind('<<ListboxSelect>>', self.select_entry)
        right = ttk.Frame(panes); panes.add(right, weight=5)
        controls = ttk.Frame(right); controls.pack(fill='x')
        self.play_button = ttk.Button(controls, text='Play', command=self.toggle_play); self.play_button.pack(side='left')
        ttk.Button(controls, text='◀', width=3, command=lambda: self.step(-1)).pack(side='left')
        ttk.Button(controls, text='▶', width=3, command=lambda: self.step(1)).pack(side='left')
        ttk.Label(controls, text='FPS').pack(side='left', padx=(8, 2))
        ttk.Entry(controls, textvariable=self.speed, width=5).pack(side='left')
        ttk.Button(controls, text='−', width=3, command=lambda: self.change_zoom(1/1.25)).pack(side='left', padx=(12,0))
        ttk.Button(controls, text='+', width=3, command=lambda: self.change_zoom(1.25)).pack(side='left')
        ttk.Button(controls, text='Reset view', command=self.reset_view).pack(side='left', padx=4)
        self.canvas = tk.Canvas(right, background='#444444', highlightthickness=0)
        self.canvas.pack(fill='both', expand=True, pady=4)
        self.canvas.bind('<Configure>', lambda e: self.draw())
        self.canvas.bind('<MouseWheel>', lambda e: self.change_zoom(1.25 if e.delta > 0 else 1/1.25))
        self.canvas.bind('<Button-4>', lambda e: self.change_zoom(1.25))
        self.canvas.bind('<Button-5>', lambda e: self.change_zoom(1/1.25))
        self.canvas.bind('<ButtonPress-1>', self.start_pan); self.canvas.bind('<B1-Motion>', self.move_drag)
        self.canvas.bind('<ButtonRelease-1>', lambda e: setattr(self, 'drag', None))
        self.canvas.bind('<ButtonPress-3>', self.start_pan); self.canvas.bind('<B3-Motion>', self.move_drag)
        ttk.Label(right, text='Drag: pan · Wheel: zoom').pack(anchor='w')
        ttk.Label(right, textvariable=self.details).pack(anchor='w')
        ttk.Label(self, textvariable=self.status, relief='sunken', anchor='w').pack(fill='x', side='bottom')

    def choose_folder(self):
        folder = filedialog.askdirectory(parent=self)
        if folder: self.set_folder(Path(folder))

    def choose_file(self):
        path = filedialog.askopenfilename(parent=self, filetypes=[('Images and FSA', '*.fsa *.bci *.png *.jpg *.jpeg *.gif *.bmp *.tga *.tif *.tiff *.webp *.dds'), ('All files', '*')])
        if path: self.open_file(Path(path))

    def set_folder(self, folder):
        for parent in (folder, *folder.parents):
            candidates = (parent / 'Platformer' / 'colours.dat', parent / 'colours.dat')
            found = next((candidate for candidate in candidates if candidate.is_file()), None)
            if found:
                self.load_named_colours(found)
                break
        self.tree.delete(*self.tree.get_children()); self.paths.clear()
        node = self.tree.insert('', 'end', text=folder.name or str(folder), open=False)
        self.paths[node] = folder; self.tree.insert(node, 'end', text='Loading…')
        self.tree.item(node, open=True); self.populate(node)
        self.status.set(str(folder))

    def populate(self, node):
        path = self.paths.get(node)
        if not path or not path.is_dir(): return
        self.tree.delete(*self.tree.get_children(node))
        try:
            children = sorted(path.iterdir(), key=lambda p: (not p.is_dir(), p.name.casefold()))
            for child in children:
                if child.is_dir() or child.suffix.lower() in IMAGE_TYPES:
                    item = self.tree.insert(node, 'end', text=child.name); self.paths[item] = child
                    if child.is_dir(): self.tree.insert(item, 'end', text='Loading…')
        except OSError as error: self.status.set(str(error))

    def expand_folder(self, event):
        node = self.tree.focus()
        if node in self.paths: self.populate(node)

    def select_path(self, event):
        selected = self.tree.selection()
        if selected:
            path = self.paths.get(selected[0])
            if path and path.is_file(): self.open_file(path)

    def open_file(self, path):
        try:
            data = path.read_bytes()
            if data[:4] == b'\xa7\xf5\xbf\x00':
                entries = list(FsaFile.from_bytes(data).entries)
            else: entries = [Entry(path.name, 0, len(data), b'', data)]
        except (OSError, ValueError) as error:
            self.status.set(f'{path.name}: {error}'); return
        self.stop_play(); self.path = path; self.entries = entries; self.images = []
        self.scheme_roles = self.find_scheme_roles(path)
        if self.use_named_colours.get(): self.apply_scheme(redraw=False)
        self.list.delete(0, 'end')
        for i, entry in enumerate(entries):
            self.list.insert('end', f'{i+1:04d}  {entry.name}  ({entry.size:,} bytes)')
            try:
                image = entry.image(palette=generated_palette(self.fill, self.outline))
                for frame in ImageSequence.Iterator(image):
                    self.images.append((i, frame.copy()))
            except (ValueError, OSError, ImportError, SyntaxError): pass
        self.frame_index = 0
        if self.images:
            self.list.selection_set(self.images[0][0]); self.list.see(self.images[0][0])
        self.status.set(f'{path.name}: {len(entries)} entries, {len(self.images)} viewable images')
        self.draw()

    def current_image(self):
        if not self.images: return None
        entry_index, image = self.images[self.frame_index]
        entry = self.entries[entry_index]
        is_bci = entry.data.startswith(b'BCI ')
        indexed = image.mode == 'P' and image.getextrema()[1] <= 15
        if not self.apply_palette.get():
            if is_bci:
                return entry.image(transparent_index=0).convert('RGBA')
            return image.convert('RGBA')
        if is_bci or indexed:
            palette = generated_palette(self.fill, self.outline)
            if is_bci: return entry.image(palette=palette).convert('RGBA')
            indexed = BciImage(image.width, image.height, 0, image.tobytes(), b'')
            return indexed.to_image(palette=palette).convert('RGBA')
        return colourise_mask(image, self.fill, self.outline)

    def select_entry(self, event):
        selection = self.list.curselection()
        if not selection: return
        for i, (entry_index, _) in enumerate(self.images):
            if entry_index == selection[0]: self.frame_index = i; self.draw(); return
        self.details.set('Entry is not a supported image.'); self.canvas.delete('all')
        self.colour_controls.pack_forget()

    def draw(self):
        self.canvas.delete('all')
        try: image = self.current_image()
        except (ValueError, OSError) as error: self.status.set(str(error)); return
        if image is None:
            self.colour_controls.pack_forget()
            self.details.set('No image selected'); return
        width, height = max(1, round(image.width*self.zoom)), max(1, round(image.height*self.zoom))
        if width*height > 64_000_000: self.status.set('Zoom too large to display'); return
        self.photo = ImageTk.PhotoImage(image.resize((width, height), Image.Resampling.NEAREST))
        left = (self.canvas.winfo_width() - width)/2 + self.pan[0]
        top = (self.canvas.winfo_height() - height)/2 + self.pan[1]
        self.canvas.create_image(left, top, image=self.photo, anchor='nw')
        idx = self.images[self.frame_index][0]
        palette_used = self.apply_palette.get()
        palette_info = 'palette applied' if palette_used else 'original image colours'
        if palette_used:
            if not self.colour_controls.winfo_ismapped():
                self.colour_controls.pack(fill='x', before=self.panes)
        else:
            self.colour_controls.pack_forget()
        self.canvas.configure(background='#%02x%02x%02x' % self.background)
        self.details.set(f'{self.entries[idx].name} · {image.width} × {image.height} · image {self.frame_index+1}/{len(self.images)} · {self.zoom*100:.0f}% · {palette_info}')

    def change_zoom(self, factor): self.zoom = max(.05, min(32, self.zoom*factor)); self.draw()
    def reset_view(self): self.zoom = 2; self.pan = [0,0]; self.draw()
    def start_pan(self, event): self.drag = (event.x, event.y, self.pan[:])
    def move_drag(self, event):
        if not self.drag: return
        x, y, initial = self.drag
        self.pan = [initial[0] + event.x-x, initial[1] + event.y-y]
        self.draw()

    def step(self, amount):
        if not self.images: return
        self.frame_index = (self.frame_index + amount) % len(self.images)
        index = self.images[self.frame_index][0]
        self.list.selection_clear(0, 'end'); self.list.selection_set(index); self.list.see(index); self.draw()
    def toggle_play(self):
        if self.playing: self.stop_play(); return
        if not self.images: return
        self.playing = True; self.play_button.configure(text='Pause'); self.tick()
    def tick(self):
        if not self.playing: return
        try: fps = max(1.0, min(60.0, float(self.speed.get())))
        except ValueError: fps = 10
        self.step(1); self.timer = self.after(round(1000/fps), self.tick)
    def stop_play(self):
        self.playing = False; self.play_button.configure(text='Play')
        if self.timer is not None: self.after_cancel(self.timer); self.timer = None
    def close(self): self.stop_play(); self.destroy()
    def pick_colour(self, which):
        current = getattr(self, which)
        colour, _ = colorchooser.askcolor(color='#%02x%02x%02x' % current, parent=self)
        if colour:
            setattr(self, which, tuple(round(c) for c in colour)); self.draw()

    def update_colour_controls(self):
        if self.use_named_colours.get():
            self.manual_controls.pack_forget()
            self.named_controls.pack(side='left', padx=4)
            self.apply_scheme(redraw=False)
        else:
            self.named_controls.pack_forget()
            self.manual_controls.pack(side='left', padx=4)
        self.draw()

    def choose_colours(self):
        path = filedialog.askopenfilename(parent=self, filetypes=[('Game colours', '*.dat'), ('All files', '*')])
        if path: self.load_named_colours(Path(path))

    def load_named_colours(self, path):
        try:
            colours = read_named_colours(path)
            if not colours: raise ValueError('No named RGB colours found')
            self.named_colours = colours
            schemes = sorted({int(match.group(1)) for key in colours
                              if (match := re.match(r'^s(\d+)_', key))})
            self.scheme_names.configure(values=[str(number) for number in schemes])
            if schemes and self.scheme_name.get() not in {str(number) for number in schemes}:
                self.scheme_name.set('152' if 152 in schemes else str(schemes[0]))
            if self.use_named_colours.get(): self.apply_scheme()
            self.status.set(f'Loaded {len(schemes)} schemes from {path}')
        except (OSError, UnicodeError, ValueError) as error:
            messagebox.showerror('Game colours', str(error), parent=self)

    def apply_scheme(self, redraw=True):
        scheme = self.scheme_name.get()
        if not scheme: return
        for target, role in (('fill', self.scheme_roles[0]), ('outline', self.scheme_roles[1]), ('background', 'bg_fill')):
            colour = self.named_colours.get(f's{scheme}_{role}', self.named_colours.get(role))
            if colour is not None: setattr(self, target, colour)
        if redraw: self.draw()

    @staticmethod
    def find_scheme_roles(path):
        # Most matching entity scripts name their animation and colour roles in
        # the same table. Assets without such a script use the common roles.
        if path.suffix.lower() != '.fsa': return ('interact_fill', 'interact_out')
        try:
            for script in path.parent.glob('*.gm'):
                text = script.read_text(encoding='utf-8', errors='replace')
                for block in re.findall(r'\{([^{}]*)\}', text, re.DOTALL):
                    if not re.search(r'filename\s*=\s*["\'][^"\']*/' + re.escape(path.name) + r'["\']', block, re.IGNORECASE): continue
                    first = re.search(r'colour1\s*=\s*["\']([^"\']+)', block)
                    second = re.search(r'colour2\s*=\s*["\']([^"\']+)', block)
                    if first and second: return (second.group(1), first.group(1))
        except OSError: pass
        return ('interact_fill', 'interact_out')
    def export(self):
        image = self.current_image()
        if image is None: return
        target = filedialog.asksaveasfilename(parent=self, defaultextension='.png', filetypes=[('PNG', '*.png')])
        if target:
            try: image.save(target); self.status.set(f'Saved {target}')
            except OSError as error: messagebox.showerror('Export', str(error), parent=self)

    def export_entry(self):
        selection = self.list.curselection()
        if not selection: return
        entry = self.entries[selection[0]]
        name = Path(entry.name.replace('\\', '/')).name or 'entry.bin'
        target = filedialog.asksaveasfilename(parent=self, initialfile=name)
        if target:
            try: Path(target).write_bytes(entry.data); self.status.set(f'Saved {target}')
            except OSError as error: messagebox.showerror('Export', str(error), parent=self)


if __name__ == '__main__':
    app = Viewer()
    if len(sys.argv) > 1:
        path = Path(sys.argv[1])
        if path.is_dir(): app.set_folder(path)
        else: app.open_file(path)
    app.mainloop()
