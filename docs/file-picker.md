# File chooser provider

Sangui uses the desktop's configured **XDG Desktop Portal FileChooser** by default. This is not a request to open the default file manager and never spawns a shell or file opener. The adapter issues `OpenFile` or `SaveFile` asynchronously on the session D-Bus. Folder-only requests set `directory=true`; image, video, PNG, avatar, plugin and icon requests supply typed filters. SaveFile requests supply the starting folder and basename when available. An empty parent identifier is valid for an unexported layer-shell surface; a host with an exported Wayland handle may pass it instead.

## Host API

`native/file_chooser.h` exposes `file_chooser_begin(kind,current,title,parent)`, `file_chooser_state`, `file_chooser_path`, `file_chooser_cancel`, `file_chooser_free` and `file_chooser_pending`. Each surface holds its own opaque chooser and destination identity. Create it only from an explicit Browse or Save As action. Poll its state from the host event loop. Selected paths live until `free`; apply them through the consumer's existing validator, never directly through a shell. Cancellation, invalid values and unavailable portals leave the previous path unchanged. Cancel before closing a surface or changing a form's destination (e.g. output, profile, semantic role). The response cannot be routed to a different form. Ensure `file_chooser_pending` includes GLib's default main context in host `poll`; `file_chooser_dispatch` provides bounded nonblocking integration and changes its revision only when a request starts or completes. It does not poll the filesystem.

The portal result accepts **one local file URI** only. Remote schemes/hosts, invalid percent escapes, embedded controls, oversized/non-UTF-8 paths, wrong file types and unavailable paths are rejected. The adapter never decodes an image or executes/opens the selected file. Existing regular readable files are accepted through `stat`; the avatar, local semantic icon, Agent Hub, wallpaper, Places and shortcut consumers retain their own stricter validation, bounds and symlink policies. SaveFile validation checks the writable directory and rejects a direct target symlink or special file, but does not reserve, truncate or create a file. The consumer must securely validate again, confirm overwrite when applicable, and write only after explicit user action.

A portal denial/error is explicit. User cancellation must not pop a second chooser. Native fallback may be selected in the provider setting or offered explicitly after the portal is unavailable, rather than silently replacing the configured desktop backend.

## Tests

Compile both tests with the existing `gio-2.0` dependency. `tests/file_chooser_test.c` validates local URI conversion, typed options and SaveFile non-mutation. `tests/file_chooser_portal_test.c` uses a **private synthetic D-Bus** and tests fast Response-before-method-reply, cancel/late response, directory and SaveFile, remote URI rejection and an unavailable service. It requires AF_UNIX sockets and a local `dbus-daemon`; a restricted headless sandbox may block it. No actual user files, portal or desktop are touched by these fixtures.

## Optional local Sangui picker

`file_chooser_begin_native` creates the optional native view using the same result/cancel/free contract. It does not activate the portal or GLib pending wake. Choose this provider explicitly; never auto-open on cancellation. Render with `file_chooser_native_draw` (logical rect at least 300×300; 520×430 recommended; theme colors surface/card/border/text/muted/accent/on-accent/hover). Route absolute pointer clicks with `file_chooser_native_click`, use `file_chooser_native_hit` for cursor roles and `file_chooser_native_input` for the typed actions enumerated in the header. `FILE_PICK_TEXT` inserts bounded UTF-8 at the caret; arrows, select-all, backspace, tab and enter work without interpreting any shell syntax. Draw only the picker while it is modal, or preserve the underlying page with input disabled. On close or destination change, cancel it and free it. The native chooser returns the same Selected/Cancelled state as the system provider and never writes an output file.

The native overlay enumerates only the explicitly opened directory (maximum 4096 inspected entries, maximum 512 visible matching rows), directory-first sorting, hidden toggle and file-type filters. It makes no recursive or background scan, no thumbnail decode, no remote URL fetch, no executable launch. Directory and file metadata is checked only on explicit navigation/selection; plain path entry remains available even when a large directory is truncated. `tests/file_picker_native_test.c` uses synthetic files only, exercises file/directory selection, hidden filter, navigation, text/cancel, Save As non-mutation, the bounded row limit and actual Cairo rendering at 1×/2× with dark/light theme colors.

Implemented consumers: profile avatar, static wallpaper, video file and poster, menu background, screenshot preference directory, Places directory and optional icon, Start and Quick Run shortcut icons, and Agent Hub project directory. Shortcut icon selection only edits the local field; Save field remains explicit. Agent Hub only updates the editable profile field after selection; Save profile remains explicit. Choose the provider in Settings → Tools & Services → Services. Save As and semantic icon import consumers use this same contract in future checkpoints. `FILE_CHOOSE_PNG` is intentionally distinct from the general app/Places icon filter, and the semantic slot importer still enforces stricter size/dimension/symlink rules.

The runtime extension table, URI/token grammar, keyboard dispatch, UTF-8 byte caret/edit planning, row reveal, scroll and hit geometry are implemented in `src/chooser/chooser_policy.blood`; all picker painting composition uses `src/chooser/chooser_paint.blood`. The C adapter owns filesystem checks, GIO/portal lifetimes, UTF-8 validation and Cairo primitives. Standalone native fixtures link the real Blood policy:

```sh
sh tests/build_blood_test_abi.sh /tmp/sangui-chooser-policy.a "$PWD/src/chooser/chooser_policy.blood" "$PWD/src/chooser/chooser_paint.blood"
cc -std=c17 -O2 -Inative tests/file_picker_native_test.c \
  native/file_chooser.c native/file_picker.c native/ui.c native/typeface.c /tmp/sangui-chooser-policy.a \
  $(pkg-config --cflags --libs gio-unix-2.0 gdk-pixbuf-2.0 cairo) -lm -pthread -ldl -o /tmp/file-picker-test
/tmp/file-picker-test
```

No new toolkit/dependency.
