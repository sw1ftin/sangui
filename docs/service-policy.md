# Native services boundary

The active Linux shell retains C for native file descriptors, JSON-C/GIO
objects, Cairo surfaces, process lifetime, D-Bus ownership and protocol
callbacks. Blood owns the deterministic service policies behind these APIs:

- `service_policy.blood`: Hyprland event classes, exact hexadecimal window
  address/urgency checks, stable prior task ordering, output visibility and
  active-state fallback, MPRIS player selection and permitted actions, control
  center action validation, notification identity, muted-key and privacy gates
- `resource_parse.blood`: bounded CPU, RAM, network and GPU counter parsing;
  negative or overflowing unsigned counters are rejected instead of wrapping
- `tray_policy.blood`: validated ARGB premultiplication, generic Electron ID
  filtering, registration spans (GIO validates caller and name/path), stable
  visible/hidden rank ordering, drag permutation and bounded retry decisions
- `icon_policy.blood`: strict selected PNG structure, embedded alpha RLE,
  bounded transparency check; Cairo/GdkPixbuf remain the native decoders,
  surface and pixel-memory owners. Bulk GdkPixbuf premultiplication remains C
  because measured Blood conversion was 2.5–2.7× slower on 64–1024² buffers
- `agent_transport_policy.blood`: bounded Unicode normalization for strict
  JSON-C parsing, JSON-RPC envelope shape and local profile argument validation;
  native subprocess and credential/permission boundaries remain unchanged
- `clipboard_policy.blood`: painted-row hit tests, stable reorder origins,
  cubic animation progress and action planning; `clipboard_ui.blood` composes
  the complete native panel, including row feedback and labels, from scalar
  metadata. Raw clipboard payload, secure memory clearing, thumbnails, text
  rasterization, transport and explicit actions stay in C
- `semantic_settings_policy.blood` and `semantic_settings_paint.blood` own
  the icon Settings viewport, scroll, dropdown, focus, typed actions and
  complete page composition. Native keeps icon cache and persistence

C callers use bounded borrowed slices or scalar snapshots, not copies of
clipboard contents or extra process polling. Strict transport validation,
limits and owner checks remain at the native boundaries. No new runtime
library or renderer is needed.

## Verification

```sh
blood check
blood test
blood lint
blood build --release -o sangui
sh tests/service_policy_native.sh
python3 tests/semantic_icons_visual.py ./sangui
python3 tests/clipboard_preview.py ./sangui
sh tests/blood_cli_fixtures.sh ./sangui
python3 tests/tray_visual.py ./sangui
python3 tests/agent_hub.py ./sangui
# A private disposable bus only, when the kernel permits AF_UNIX bind:
sh tests/service_policy_native.sh --session
```

The native tests link the actual Blood policy library, not duplicated C
versions. The deterministic visual matrix compares real compiled PNG output
against the previous revision; live Hyprland, real MPRIS and plugin services
still require separate target-machine testing.
