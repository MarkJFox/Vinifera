"""Texte der Oberfläche. Jede Datei lang/<Kürzel>.json ist eine Sprache und erscheint von selbst im Menü."""
import glob
import json
import locale
import os

FALLBACK = 'en'


def _load():
    languages = {}
    for path in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lang', '*.json'))):
        try:
            with open(path, encoding='utf-8-sig') as file:
                texts = json.load(file)
        except (OSError, ValueError):
            continue        # Eine kaputte Sprachdatei darf den Start nicht verhindern.
        if isinstance(texts, dict):
            languages[os.path.splitext(os.path.basename(path))[0].lower()] = texts
    return languages


LANGUAGES = _load()
current = FALLBACK


def system_language():
    try:
        import ctypes
        name = locale.windows_locale.get(ctypes.windll.kernel32.GetUserDefaultUILanguage(), '')
    except (AttributeError, ImportError):
        name = locale.getlocale()[0] or ''
    code = name[:2].lower()
    return code if code in LANGUAGES else FALLBACK


def set_language(code):
    global current
    current = code if code in LANGUAGES else system_language()


def language_name(code):
    return LANGUAGES[code].get('language', code)


def tr(key, **values):
    """Fehlt ein Text oder passt er nicht, gilt der englische, sonst der Schlüssel."""
    for code in (current, FALLBACK):
        text = LANGUAGES.get(code, {}).get(key)
        if isinstance(text, str):
            try:
                return text.format(**values)
            except (KeyError, IndexError, ValueError):
                continue
    return key


class Message:
    """Text, der erst beim Anzeigen übersetzt wird, damit er einem Sprachwechsel folgt."""

    def __init__(self, key, **values):
        self.key, self.values = key, values

    def __str__(self):
        return tr(self.key, **self.values)


class ToolError(ValueError):
    """Fehler mit übersetzbarem Text."""

    def __init__(self, key, **values):
        super().__init__(key)
        self.message = Message(key, **values)

    def __str__(self):
        return str(self.message)
