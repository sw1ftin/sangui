# Per-output panel view

The existing single compositor event connection owns canonical client,
workspace and monitor snapshots. Hyprland's JSON monitor, workspace and
client responses supply the numeric monitor ID, connector name, per-output
active workspace and client workspace ID; monitor add/remove and workspace
events refresh these once through the existing coalesced event path. No
panel-specific request or polling loop is created.

Before a panel or panel-owned popup is drawn, sized, hit-tested or handles
input, select its physical output connector with
`ipc_view_output(connector)`. It copies the connector name and returns
1 only for a known Hyprland output. This is a UI-thread scoped selection:
switch it before the next panel or its popup performs any such work and
use `ipc_view_output(NULL)` for global operations.

* `ipc_count(), ipc_active(), ipc_label(), ipc_focus()` refer to the current
  output's workspace view. The globally focused output's title/layout is
  returned only on that output, avoiding a misleading secondary-panel state.
* `ipc_task_count(), ipc_task_index(), ipc_task_address()` and other IPC
  client metadata retain canonical indices. `ipc_task_on_output()` and
  `ipc_task_active_on_output()` test membership and local active state
  against the selected output. The view revision tracks snapshot/context
  changes; it is not an output ID.
* `taskbar_count/find/key/token/address/member_title/windows/active/attention`
  and activation/icon routines use view-local group and member indices.
  All regular mapped non-hidden clients on the selected monitor participate
  across its workspaces, not just its active workspace.
* Pins remain visible on every output, group token identity and ordering
  remain shared, and reordering visible keys applies to the canonical list.
  A pinned app without a window on this monitor launches normally rather
  than focusing a remote group member.
* Unknown connector, unavailable monitor inventory or Niri uses the old
  global compatibility view. Missing per-client ownership falls back to
  the workspace owner and otherwise remains visible to prevent losing an
  accessible window. Ambiguous active client state is displayed only on the
  monitor reported globally focused. A known monitor lacking its active
  workspace metadata draws no active workspace highlight.
* Callers carrying a taskbar member index across an event or output change
  must instead retain the stable group token/key and exact member address,
  and revalidate the selected output/context before dispatch.

The explicit C fixture uses synthetic JSON and temporary pins, no compositor
connection or user windows:
```sh
cc tests/output_view_test.c native/{taskbar,config,icons}.c $(pkg-config --cflags --libs json-c gio-unix-2.0 cairo gdk-pixbuf-2.0) -lm -o output-view-test
./output-view-test
```
Physical Wayland output discovery, panel creation and popup affinity belong
to the panel coordinator; this module does not change host or main lifecycle.
