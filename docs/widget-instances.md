# Panel widget instance model

A widget type names a renderer, while a positive, monotonic instance ID names one
placement and its own configuration. Every built-in type and local declarative
`plugin:<stable-name>` may repeat. The same shared clock, compositor, tray, media,
resource sampler, notification, clipboard, and hub service supplies all instances;
combine `widget_demand()` bitmasks across connected panels. Do not initialize a
service in a widget constructor. Unknown local plugin IDs can remain in the model
but are not rendered or run until a separately validated plugin registry resolves
them. No plugin executable, command, or arbitrary format string is stored here.

## Using the designer

Settings → Panel → Designer uses one continuous scroll for the layout, library and inspector. Drag a library tile into a zone, or select its `+` button to add another independent instance; multiple spacers are supported up to the 32-widget panel limit. Click a placed widget to reveal its properties. To remove an instance, drag it below the panel layout within the designer: the drag preview changes to **Remove**. Dropping outside the window or pressing Escape cancels. Undo (or Ctrl+Z) restores the previous layout.

Up/Down navigate placed widgets and the library, Left/Right moves a selected instance between zones, Enter opens its properties or adds a library item, and Delete explicitly removes a placed instance. Page Up/Down scroll the same content as the wheel.

## Persistence and migration

`widget_encode(panel)` and `widget_decode(text)` define a bounded, versioned
TSV payload, suitable for an escaped GKeyFile string `[panel] instances-v1`.
Header: `SANGUI-WIDGETS<TAB>1<TAB>next-id<TAB>has-undo`, followed by records:

```
I<TAB>id<TAB>kind<TAB>zone<TAB>width<TAB>min-width<TAB>gap<TAB>align<TAB>option
U<TAB>id<TAB>kind<TAB>zone<TAB>width<TAB>min-width<TAB>gap<TAB>align<TAB>option
```

`I` is the current ordered list; `U` is the one-step persistent undo snapshot,
which may be empty (undo first insertion). IDs never recycle, including after
undo. The parser rejects malformed rows, invalid IDs, unknown built-in kinds,
unsafe plugin names, duplicate IDs, out-of-range values and more than 32 entries
per snapshot. The application must retain the previous known-good configuration
on parse or save failure, rather than rewriting the malformed original.

When the payload is absent, gather the old effective module sequence, zones,
widths and flags from the existing keyfile. Call `widget_migrate_gap` with the
legacy panel-wide gap. Repeated valid kinds are preserved. Each legacy entry receives its position + 1 as a stable
ID. Preserve plugin IDs by mapping them to `plugin:<id>`. Once successfully
written, use this schema rather than regenerating IDs from the old arrays.
Preserve unrelated keyfile groups. Distinguish an empty panel from absent data.
For new instances, `width=0` is automatic, `min_width=0` permits clipping;
explicit widths 32–640, minimum 0–320 (no more than explicit width), gap 0–64
logical pixels; alignment 0/1/2 is left/center/right content within its allocated
slot. The pre-existing global padding remains a renderer concern.

## Native inspector integration

The library supplies a type; selecting an existing tile supplies an instance ID.
`widget_add` always allocates a new ID, even for the same type. `widget_move` and
`widget_remove` address IDs, never type names. `before=0` appends to the target
zone; otherwise `before` must belong to that zone. A drag preview uses
`widget_drag_preview` on a copy: only a valid drop invokes `widget_move` and
saves once. Escape/cancel does not mutate or consume undo. `widget_edit` commits
multiple typed properties as one undoable operation. `widget_change` edits one
selected control; no-op edits do not consume undo. The control list from
`widget_inspector_page(instance,width,height,offset)` carries stable codes,
labels, numeric ranges and logical rectangles. Each control is a numeric entry
or a choice picker, not global click cycling. The host can page rows inside a
compact scrolling inspector; `widget_choice_label` enumerates dropdown choices.

Clock choices preserve the six legacy modes and add four-digit/two-digit year, ISO, localized dates and a custom date. See [Clock and calendar](clock.md) for per-instance format, seconds and locale settings.
Language: full name, EN/RU two-letter, flag. Media: title, artist and title,
controls only, status only. Resources: all readings, CPU and RAM, usage meters, icon only; individual metrics:
percentage or value. Other types expose common properties only; plugin authors
can add new typed, bounded option schemas later without adding shell execution.

`widget_layout` takes the ordered instances, a matching list of natural logical
widths, a panel interior width (excluding outer padding), scale, and returns
instance IDs with logical slot and aligned content bounds. Zero-width slots do
not register hit targets. No slot crosses into another zone; if natural and
minimum sizes do not fit, a slot is hidden rather than overlap its neighbour.
Draw and hit-test the same logical rectangles at 1× and 2×: the host applies
pixel scaling once. `widget_demand` reports broad service bits, not individual
subscriptions: clock 1, compositor 2, tray 4, media 8, resources 16,
control center 32, notifications 64, clipboard 128, agents 256. The renderer's
existing services can continue providing data if another window uses them.

## Native integration

The existing GKeyFile owner uses `native/widget_instance_config.inc` as a
bounded transport adapter to `config-policy/src/widget_instances.blood`. The
Blood schema validates and decodes the live payload, serializes it, and owns
constructor edits, placement, ordering, bulk option changes and undo snapshots.
The C adapter holds the GKeyFile and commits or restores bounded snapshots if
a persistent write fails; Blood owns the panel/UI drawing. The first migration interprets
legacy `[widget-width]` as a minimum, matching the old renderer's `MAX(natural,
legacy-width)` behavior. Old date choices become clock modes 4 (day/month name),
2 (numeric day/month), or 5 (US month/day); hidden dates become mode 0. Modes 1
(time with seconds) and 3 (date-only) are available per placement. The existing
notification bell follows each clock and uses the existing notification service.

Library type IDs and panel instance handles occupy disjoint numerical ranges.
Dragging from the library allocates; dragging an existing tile moves exactly
that placement. The inspector selects an instance and offers numeric controls
and dropdowns for width, minimum, gap, alignment and the applicable type mode.
Taskbar and tray are limited to one placement in this version because their
native drag ownership and hit-target registry are single-panel interaction
state; all other existing panel types can repeat, without creating additional
service instances. Plugin manager/service lifetimes are not tied to placement.

`tests/config_blood_native_test.c`, `tests/blood_config_fixture.sh`, `tests/widget_instances_ui.c`, and
`tests/widget_instances_visual.py` cover migrated preferences, persisted undo,
1×/2× native pointer add/move/cancel and independent clock rendering under
narrow overflow. The fixture tests use isolated XDG configuration directories.

The optional **Resources** panel widget groups CPU, RAM, GPU, disk usage and network download rate in one compact module. Click it for full readings, including upload speed. Each instance can use all readings, CPU and RAM only, usage meters, or an icon-only launcher. Existing individual widgets use compact natural widths; custom width and alignment are preserved. Hidden/too narrow readings do not request their sensors. Unsupported sensors show N/A.

The optional Media panel widget is hidden when no player is actively playing or holding a paused track. It subscribes to MPRIS while configured, including while hidden, so playback reappears instantly without polling. New instances show the title and artist on two lines; width follows text up to 220 logical pixels. Local PNG/JPEG artwork is decoded off the UI thread, bounded to 8 MiB inputs, 4096-pixel dimensions and one cached 192-pixel image. Remote artwork is never fetched. Click the widget for playback controls. No synthetic visualizer is displayed: MPRIS does not expose real audio samples. See the [future peak-only capability requirements](media-visualizer.md).

Panel Designer uses one continuous viewport for zones, library and inspector.
Wheel motion is eased on compositor callbacks; trackpad movement follows
logical pixel deltas immediately. Reduced and Off motion use immediate
movement. An input press freezes the last painted viewport before dragging,
and scroll input cancels an in-progress drag rather than applying a stale drop.
The native private Wayland fixture checks direct finger input, fractional wheel
settling and idle callback suppression at 60/120/180 Hz.
