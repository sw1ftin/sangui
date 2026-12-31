# Feature gallery

The gallery and README desktop composite use Sangui's production native
Blood/Cairo renderers with isolated demo data. The clipboard captures were
rendered at `b4dcd99d89285a9d324d18a45f010c69373e4658`; the other
captures were refreshed at `498dc2219605c7b5fcab58bbffd59d23afcadabc`.
They are not photographs or live compositor captures. Clipboard examples use
the actual history model, pinning, native thumbnail decode, selection and
search. The sample thumbnail is the bundled Pulse wallpaper; no real clipboard
or user data is read.

Start, panel and Quick Run use inert synthetic desktop entries with genuine
[KDE Breeze Icons](https://invent.kde.org/frameworks/breeze-icons) application
SVGs from the system icon theme (LGPL-3.0-or-later; see
[third-party notices](../../THIRD_PARTY_NOTICES.md)). No individual SVGs are
vendored. The editor runs through the existing synthetic Wayland input
fixture and captures the real committed rectangle around the center widget
zone of the native Settings surface, composited onto Pulse. The Quick Run
image crops only the unused transparent backing area.

To regenerate locally (Blood 0.0.28, native development dependencies from the
main README, Python Pillow, installed Breeze icon theme, and SVG loader), run from the repository root:

```sh
blood build --release --frozen -o ./sangui
work=$(mktemp -d)
sh tests/build_blood_test_abi.sh "$work/clipboard.a" --clipboard
cc -std=c17 -O2 docs/screenshots/clipboard-demo.c \
  clipboard/native/history.c clipboard/native/wayland.c \
  clipboard/native/thumbnail.c clipboard/native/ext-data-control-v1-protocol.c \
  "$work/clipboard.a" $(pkg-config --cflags --libs glib-2.0 wayland-client cairo) \
  -lm -pthread -ldl -o "$work/clipboard-demo"
python3 docs/screenshots/render.py ./sangui "$work/clipboard-demo"
rm -rf "$work"
```

Pass `-` instead of the clipboard demo executable to refresh the other
images without rerendering clipboard history.

The preview command does not prove a feature works in a live Wayland session.
