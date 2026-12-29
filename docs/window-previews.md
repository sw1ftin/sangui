# Taskbar preview availability

Real window thumbnails use the compositor's advertised Hyprland toplevel mapping and export interfaces (export version 2) with the wlroots foreign-toplevel list. Sangui checks all required globals before starting a capture. If they are absent, it opens the compact window list immediately without a capture worker. It never substitutes a screen screenshot or fabricated thumbnail.

The continuously scrolling viewport captures at most five visible cards, including partially visible ones. Captures start only after the new viewport is presented. Scrolling retains overlapping thumbnails, cancels out-of-view work, releases obsolete cache entries and ignores late stale results. Finger/continuous input moves directly in logical pixels; discrete wheels use compositor-paced easing and stop requesting frames at the settled offset. The fixed card geometry remains stable when some captures fail; unavailable cards remain selectable and closeable. A failed window does not suppress working thumbnails or start an endless retry. Each request retains the existing bounded native copy timeout.

Some compositors do not export every window (for example a fully off-monitor scrolling-layout window); a capture failure is shown as unavailable, not represented as a successful screenshot. See [Hyprland's toplevel export protocol](https://github.com/hyprwm/hyprland-protocols/blob/main/protocols/hyprland-toplevel-export-v1.xml).

The private Wayland fixture tests real mapping, shared-memory pixel copy, actual thumbnail identity after scrolling, a canceled completed old result, absent globals, and later mixed successful/failed captures without a physical compositor.
