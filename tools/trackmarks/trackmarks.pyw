"""Ermittelt die TrackMark-Werte für ART.INI aus den Grafiken der Einheiten.

Ohne Option öffnet sich das Fenster. Auf der Kommandozeile:
    python trackmarks.pyw SPIELORDNER --list
    python trackmarks.pyw SPIELORDNER --unit REAPER HMEC
    python trackmarks.pyw SPIELORDNER --all [--missing]

Die Texte stehen in lang/*.json, siehe i18n.py.
"""
import argparse
import json
import os
import queue
import sys
import threading

import i18n
from i18n import Message, ToolError, tr

CONFIG = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'settings.json')


def load_settings():
    try:
        with open(CONFIG, encoding='utf-8') as file:
            settings = json.load(file)
        return settings if isinstance(settings, dict) else {}
    except (OSError, ValueError):
        return {}


def save_settings(**values):
    settings = load_settings()
    settings.update(values)
    try:
        with open(CONFIG, 'w', encoding='utf-8') as file:
            json.dump(settings, file, ensure_ascii=False, indent=2)
    except OSError:
        pass                    # Dann wird eben nichts gemerkt.


i18n.set_language(load_settings().get('language'))

try:
    from gamedata import GameFiles, load_units
    from measure import load_model, measure
    from output import WalkPreview, draw_vehicle, existing_block, format_block, read_block
except ImportError as error:
    if error.name not in ('numpy', 'PIL'):
        raise
    text = tr('missing_packages') + '\n\npython -m pip install numpy pillow'
    if sys.stderr:
        print(text, file=sys.stderr)
    else:
        import tkinter.messagebox
        tkinter.messagebox.showerror('TrackMarks', text)
    sys.exit(1)


class Project:
    """Spielordner samt Ergebnissen, die schon gemessen sind."""

    def __init__(self, folder):
        self.files = GameFiles(folder)
        self.units, self.sources = load_units(self.files)
        if not self.units:
            raise ToolError('error.no_units')
        self.results = {}
        self.lock = threading.Lock()

    def measure(self, unit):
        """(Ergebnis oder None, Modell oder None, Herkunft oder Fehlertext)"""
        with self.lock:
            if unit.image not in self.results:
                model = None
                try:
                    if unit.kind not in ('track', 'walker'):
                        raise ToolError(unit.kind.key, **unit.kind.values)
                    model, source = load_model(unit, self.files)
                    self.results[unit.image] = measure(unit, model), model, source
                except Exception as error:      # Eine kaputte Datei darf die anderen nicht aufhalten.
                    self.results[unit.image] = None, model, error if str(error) else type(error).__name__
            return self.results[unit.image]

    def measurable(self, missing_only=False):
        seen = set()
        for unit in self.units:
            if unit.kind in ('track', 'walker') and unit.image not in seen and not (missing_only and unit.has_marks):
                seen.add(unit.image)
                yield unit


def export(project, units):
    blocks = []
    for unit in units:
        result, _, info = project.measure(unit)
        if result is None:
            blocks.append('; %s (%s): %s\n' % (unit.image, unit.name or unit.id, info))
        elif result.flat:
            blocks.append('; %s (%s): %s\n' % (unit.image, unit.name or unit.id, tr('export.flat')))
        else:
            notes = ''.join('; %s\n' % note for note in result.notes)
            blocks.append('; %s\n%s%s' % (unit.name or unit.id, notes, format_block(unit, result)))
    return '\n'.join(blocks)


def describe(unit, result=None):
    if unit.kind == 'track':
        return tr('kind.vehicle' if result is None else 'kind.treads' if result.treads else 'kind.wheels')
    if unit.kind == 'walker':
        return tr('kind.walker' if result is None else 'kind.feet' if result.kind == 'feet' else 'kind.legs')
    return str(unit.kind)


def run_gui(folder):
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    from PIL import ImageTk

    class App(tk.Tk):
        def __init__(self):
            super().__init__()
            self.labels = []            # (Widget, Schlüssel)
            self.status_text = self.note_text = ''
            self.geometry('1240x800')
            self.project = self.unit = self.model = self.walk = self.photo = self.values = None
            self.frame = 0
            self.tasks = queue.Queue()

            self.language = tk.StringVar(value=i18n.current)
            menu = tk.Menu(self, tearoff=False)
            self.language_menu = tk.Menu(menu, tearoff=False)
            for code in i18n.LANGUAGES:
                self.language_menu.add_radiobutton(label=i18n.language_name(code), value=code, variable=self.language,
                                                   command=self.change_language)
            menu.add_cascade(menu=self.language_menu)
            self['menu'] = self.menu = menu

            top = ttk.Frame(self, padding=6)
            top.pack(fill='x')
            self.label(ttk.Button(top, command=self.choose), 'button.folder').pack(side='left')
            self.folder_label = ttk.Label(top, text='')
            self.folder_label.pack(side='left', padx=8)
            self.missing = tk.BooleanVar(value=False)
            self.label(ttk.Checkbutton(top, variable=self.missing, command=self.fill), 'check.missing').pack(side='right')
            self.other = tk.BooleanVar(value=False)
            self.label(ttk.Checkbutton(top, variable=self.other, command=self.fill), 'check.other').pack(side='right', padx=8)

            self.status = ttk.Label(self, padding=6, text='')
            self.status.pack(side='bottom', fill='x')
            panes = ttk.Panedwindow(self, orient='horizontal')
            panes.pack(fill='both', expand=True, padx=6)

            left = ttk.Frame(panes)
            columns = (('id', 90), ('name', 150), ('image', 90), ('kind', 90), ('marks', 70))
            self.tree = ttk.Treeview(left, columns=[c[0] for c in columns], show='headings', selectmode='browse')
            for key, width in columns:
                self.tree.column(key, width=width)
            bar = ttk.Scrollbar(left, command=self.tree.yview)
            self.tree.configure(yscrollcommand=bar.set)
            bar.pack(side='right', fill='y')
            self.tree.pack(fill='both', expand=True)
            self.tree.bind('<<TreeviewSelect>>', lambda _: self.select())
            panes.add(left, weight=2)

            right = ttk.Frame(panes, padding=(8, 0))
            buttons = ttk.Frame(right)
            buttons.pack(side='bottom', fill='x', pady=6)
            self.label(ttk.Button(buttons, command=self.copy), 'button.copy').pack(side='left')
            self.label(ttk.Button(buttons, command=self.show_measured), 'button.measured').pack(side='left', padx=4)
            self.existing = self.label(ttk.Button(buttons, command=self.show_existing), 'button.existing')
            self.existing.pack(side='left')
            self.all_button = self.label(ttk.Button(buttons, command=self.copy_all), 'button.copy_all')
            self.all_button.pack(side='right')
            self.text = tk.Text(right, height=15, font=('Consolas', 10), undo=True)
            self.text.pack(side='bottom', fill='x')
            self.text.bind('<KeyRelease>', lambda _: self.update_values())
            self.note = ttk.Label(right, wraplength=680, foreground='#a04000')
            self.note.pack(side='bottom', fill='x', pady=4)
            self.canvas = tk.Label(right, background='white')
            self.canvas.pack(fill='both', expand=True)
            panes.add(right, weight=3)

            self.translate()
            self.after(50, self.poll)
            self.after(80, self.animate)
            if folder:
                self.open(folder)
            else:
                self.set_status(Message('status.choose'))

        # -- Sprache
        def label(self, widget, key):
            self.labels.append((widget, key))
            return widget

        def translate(self):
            self.title(tr('title'))
            self.menu.entryconfigure(0, label=tr('menu.language') if tr('menu.language') == 'Language'
                                     else tr('menu.language') + ' / Language')
            for widget, key in self.labels:
                widget['text'] = tr(key)
            for key in self.tree['columns']:
                self.tree.heading(key, text=tr('column.' + key))
            self.status['text'] = str(self.status_text)
            self.note['text'] = '\n'.join(map(str, self.note_text)) if isinstance(self.note_text, list) else str(self.note_text)

        def change_language(self):
            i18n.set_language(self.language.get())
            save_settings(language=i18n.current)
            self.translate()
            if self.project:
                for item in self.tree.get_children():
                    self.tree.item(item, values=self.row(self.project.units[int(item)]))
            self.update_values()        # Nur die Vorschau; ein geänderter Block bleibt stehen.

        def set_status(self, text):
            self.status_text = text
            self.status['text'] = str(text)

        def set_note(self, text):
            self.note_text = text
            self.note['text'] = '\n'.join(map(str, text)) if isinstance(text, list) else str(text)

        # -- Hintergrundarbeit: Tk darf nur im Hauptthread benutzt werden.
        def background(self, work, done):
            def run():
                try:
                    value = work()
                except Exception as error:
                    self.tasks.put((self.failed, error))
                else:
                    self.tasks.put((done, value))
            threading.Thread(target=run, daemon=True).start()

        def failed(self, error):
            self.all_button['state'] = 'normal'
            self.set_status(Message('status.error', error=error))
            messagebox.showerror('TrackMarks', str(error))

        def poll(self):
            while not self.tasks.empty():
                action, value = self.tasks.get()
                action(value)
            self.after(50, self.poll)

        # -- Ordner und Liste
        def choose(self):
            path = filedialog.askdirectory(title=tr('dialog.folder'), initialdir=self.folder_label['text'] or None)
            if path:
                self.open(path)

        def open(self, path):
            self.set_status(Message('status.reading'))
            self.background(lambda: (path, Project(path)), self.opened)

        def opened(self, value):
            path, self.project = value
            self.folder_label['text'] = path
            save_settings(folder=path)
            self.fill()
            files = ', '.join(self.project.sources)
            self.set_status(Message('status.opened', count=len(self.project.units), files=files))
            if self.project.files.encrypted:
                self.set_note(Message('status.encrypted', files=', '.join(self.project.files.encrypted)))

        def fill(self):
            if not self.project:
                return
            self.tree.delete(*self.tree.get_children())
            for index, unit in enumerate(self.project.units):
                usable = unit.kind in ('track', 'walker')
                if (not usable and not self.other.get()) or (self.missing.get() and unit.has_marks):
                    continue
                self.tree.insert('', 'end', iid=str(index), values=self.row(unit))

        def row(self, unit):
            result = self.project.results.get(unit.image, (None,))[0]
            return unit.id, unit.name, unit.image, describe(unit, result), tr('yes') if unit.has_marks else ''

        # -- Auswahl
        def select(self):
            chosen = self.tree.selection()
            if not chosen:
                return
            unit, project = self.project.units[int(chosen[0])], self.project
            self.unit = unit
            self.model = self.walk = self.values = None
            self.canvas['image'] = ''
            self.text.delete('1.0', 'end')
            self.set_note('')
            self.set_status(Message('status.measuring', image=unit.image))
            self.background(lambda: (unit, project.measure(unit)), self.measured)

        def measured(self, value):
            unit, (result, model, info) = value
            for item in self.tree.get_children():
                if self.project.units[int(item)].image == unit.image:
                    self.tree.item(item, values=self.row(self.project.units[int(item)]))
            if unit is not self.unit:
                return
            self.model = model
            self.walk = WalkPreview(unit, model) if model is not None and not unit.voxel else None
            self.existing['state'] = 'normal' if unit.has_marks else 'disabled'
            if result is None:
                self.set_status(Message('status.failed', image=unit.image))
                self.set_note(info)
                if unit.has_marks and model is not None:
                    self.show_existing()
                return
            self.set_status(Message('status.measured', image=unit.image, source=info))
            self.show_measured()

        def show(self, block, note=''):
            self.text.delete('1.0', 'end')
            self.text.insert('1.0', block)
            self.set_note(note)
            self.update_values()

        def show_measured(self):
            result = self.project.measure(self.unit)[0] if self.unit and self.model is not None else None
            if result:
                self.show(format_block(self.unit, result), result.notes)

        def show_existing(self):
            if self.unit and self.unit.has_marks:
                self.show(existing_block(self.unit), Message('note.existing'))

        # -- Vorschau
        def update_values(self):
            if not self.unit or self.model is None:
                return
            self.values = read_block(self.unit, self.text.get('1.0', 'end'))
            if not self.walk:
                self.picture(draw_vehicle(self.model, self.values))

        def picture(self, image):
            limit = (max(200, self.canvas.winfo_width()), max(200, self.canvas.winfo_height()))
            image.thumbnail(limit)
            self.photo = ImageTk.PhotoImage(image)
            self.canvas['image'] = self.photo

        def animate(self):
            delay = 90
            if self.walk and self.values:
                self.frame += 1
                self.picture(self.walk.draw(self.values, self.frame))
                delay = max(60, min(200, self.unit.walk_rate * 33))
            self.after(delay, self.animate)

        # -- Kopieren
        def clip(self, text, message):
            self.clipboard_clear()
            self.clipboard_append(text)
            self.set_status(message)

        def copy(self):
            text = self.text.get('1.0', 'end').strip()
            if text:
                self.clip(text + '\n', Message('status.copied', image=self.unit.image))

        def copy_all(self):
            if not self.project:
                return
            project, missing = self.project, self.missing.get()
            units = list(project.measurable(missing))
            self.all_button['state'] = 'disabled'
            self.set_status(Message('status.measuring_all', count=len(units)))
            self.background(lambda: export(project, units), lambda text: self.copied_all(text, len(units)))

        def copied_all(self, text, count):
            self.all_button['state'] = 'normal'
            self.fill()
            self.clip(text, Message('status.copied_all', count=count))

    return App()


def main():
    for stream in (sys.stdout, sys.stderr):
        if stream:              # Unter pythonw gibt es keine Konsole.
            stream.reconfigure(encoding='utf-8')
    parser = argparse.ArgumentParser(description=tr('cli.description'))
    parser.add_argument('folder', nargs='?', help=tr('cli.folder'))
    parser.add_argument('--list', action='store_true', help=tr('cli.list'))
    parser.add_argument('--unit', nargs='+', help=tr('cli.unit'))
    parser.add_argument('--all', action='store_true', help=tr('cli.all'))
    parser.add_argument('--missing', action='store_true', help=tr('cli.missing'))
    parser.add_argument('--lang', choices=sorted(i18n.LANGUAGES), help=tr('cli.lang'))
    options = parser.parse_args()
    if options.lang:
        i18n.set_language(options.lang)
    folder = options.folder
    if not folder:
        folder = load_settings().get('folder')
        folder = folder if folder and os.path.isdir(folder) else None

    if not (options.list or options.unit or options.all):
        run_gui(folder).mainloop()
        return
    if not folder:
        parser.error(tr('cli.no_folder'))
    try:
        project = Project(folder)
    except ValueError as error:
        sys.exit(str(error))
    if options.list:
        for unit in project.units:
            print('%-16s %-16s %-28s %-24s %s' % (unit.id, unit.image, unit.name[:28], describe(unit), tr('yes') if unit.has_marks else ''))
    if options.unit:
        wanted = {name.upper() for name in options.unit}
        units = {unit.image: unit for unit in reversed(project.units) if {unit.id.upper(), unit.image} & wanted}
        known = {name for unit in units.values() for name in (unit.id.upper(), unit.image)}
        for name in sorted(wanted - known):
            print('; ' + tr('cli.unknown', name=name))
        print(export(project, units.values()))
    elif options.all:
        print(export(project, project.measurable(options.missing)))


if __name__ == '__main__':
    main()
