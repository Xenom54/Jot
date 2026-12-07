# Jot

![Jot marking up a report](docs/screenshot.png)

Draw on, highlight, and mark up PDFs. Open a PDF and start editing — a pen, a
highlighter, text, and an eraser, with undo, zoom, and page navigation. Your
originals are never touched: saving writes an annotated copy beside the
original, atomically.

Built the Omarchy way: one window, one job, driven from the keyboard, dressed
by the Omarchy theme (accent and window rounding follow it live) and speaking
the desktop's language.

## Use

Open a PDF with `Ctrl+O`, drop one onto the window, or launch `jot file.pdf`.
Marks go exactly where you draw them; the first `Ctrl+S` asks where to save
the copy (it suggests `name-annotated.pdf`), and after that `Ctrl+S` updates
the same copy.

- **Pen** — freehand ink, smoothed as you draw.
- **Highlighter** — a marker that keeps the text under it dark.
- **Text** — click, type, `Ctrl+Enter` (or click away) to place.
- **Eraser** — sweep over strokes and text to remove them; one drag is one
  undo step.
- **Undo / redo** — full history, `Ctrl+Z` / `Ctrl+Shift+Z`. Undoing back to
  the last save clears the unsaved dot in the title.
- **Zoom** — fit the width by default; `+`, `−`, `Ctrl+0`, or `Ctrl+scroll`.
- **Pages** — `←` `→`, `Space`, or the bar at the bottom.

Every shortcut is on one card under `?`; `Q` quits, asking first when there
are unsaved marks.

## Shortcuts

| Keys | What they do |
| --- | --- |
| `P` `H` `T` `E` | Pen, highlighter, text, eraser |
| `1` – `6` | Color for the active tool |
| `[` / `]` | Stroke and text size down / up |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo and redo |
| `Ctrl+O` | Open a PDF |
| `Ctrl+S` | Save a copy |
| `Ctrl+Shift+S` | Save a copy somewhere else |
| `+` `−` `Ctrl+0` | Zoom in, out, fit the width |
| `←` `→` `Space` | Previous page, next page |
| `B` | Show and hide the tool bars (tools and shortcuts keep working) |
| `?` | Show and hide the shortcut card |
| `Q` | Quit |

## Save format

A saved copy keeps every page of the original rendered at 216 DPI as its
background, with the marks painted over it: ink and highlights as vector
paths, text as real, selectable text. Pages render on screen from the same
QtPdf engine, so what you see is what you save. Encrypted PDFs open as an
error rather than a broken copy.

## Build, test, install

```sh
bin/build      # qmake6 + make into build/jot
bin/test       # Qt Test suite, offscreen
bin/install    # makepkg -fsi, so jot lands in the launcher
```

Dependencies: `qt6-base`, `qt6-declarative`, `qt6-wayland`, `qt6-webengine`
(for QtPdf), `xdg-desktop-portal` — all part of Omarchy.

## Layout

```text
jot.pro               qmake project
bin/build test install
src/backend.*         the open PDF, the marks, undo/redo, saving
src/pageprovider.*    page renders off the GUI thread (QtPdf)
src/annotationpainter one painter for screen and saved file
src/annotationitem    the marks of one page, painted on screen
src/exporter.*        the annotated copy, written atomically
src/textlayout.*      text measured and painted once, in PDF points
src/portalfilepicker* open/save through the xdg-desktop-portal
src/theme.* translator*  Omarchy accent, rounding, and language, live
src/Main.qml …        window, toolbar, pages, overlays
tests/                Qt Test suite
```

## Roadmap

- Keep the original page content vector in saved copies (needs libqpdf).
- More translations beyond the built-in English fallback.

## License

MIT — see [LICENSE](LICENSE). The portal file picker, text layout, theme
watching, and button components are adapted from Omacut, Monologue, and
Signed (MIT, David Heinemeier Hansson).
