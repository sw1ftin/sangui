# Semantic UI icons

All 52 semantic roles have individually editable overrides. Built-in `rail` (default), `tile` and `gear` presets supply defaults; 68 registered original static SVGs deliberately share geometry for less frequent roles. Each role can additionally use its own imported PNG mask. Shell branding and ordinary application/XDG icons are not part of this setting. Desktop app logos are separately installed: `assets/sangui-settings.svg` is the approved Rail (A) variant, `assets/ui-icons/sangui-settings-{tile,gear}.svg` optional alternatives, and `assets/sangui-agent-hub.svg` the distinct Agent Hub mark.

## Host contract

`src/semantic_icons.blood` owns validated configuration, using stable registered role/asset strings. `semantic_icon_roles` enumerates rows; `semantic_icon_choices(role)` enumerates the built-ins for the row. `semantic_icon_set_override` accepts only same-role registered IDs or `local:<same role>` after a successful import. `semantic_icon_override` returns the explicit selection or `""` (Inherited). `semantic_icon_set_pack` preserves explicit overrides. `semantic_icon_reset` removes one role and `semantic_icon_reset_all` only clears overrides. Persist `semantic_icon_encode` output as a bounded standalone value/file; `semantic_icon_decode` ignores unknown or mismatched rows and uses rail for unknown presets. The original JSON manifest and example describe the data, while the Blood model wire format is versioned tab-separated text. No raw image paths belong in this model.

Native `semantic_icons_new` owns opaque per-session state. One `semantic_icons_free` releases cache and local masks. Link `native/semantic_icons.c` with the existing Cairo dependency. During config load, call `semantic_icons_load_local` only for configured local roles using a host-opened owner-only directory, and provide `semantic_icons_has_local` to `semantic_icon_resolve_available`. Thus missing/corrupt local slots inherit the **current preset**, do not erase explicit intent, and never disable controls. `semantic_icon_resolve` is appropriate when availability is not relevant, such as displaying the explicit selection.

For drawing, determine the resolved asset and physical sizes needed when assembling the UI, after config/resize/scale changes or before showing a new view. Call `semantic_icons_prepare(ctx, role, asset, logical_size, scale)` outside animated/draw hot paths. Then use `semantic_icons_draw(ctx, cr, role, asset, x, y, logical_size, scale, color)` with the existing semantic theme color (0xRRGGBB). Cairo must already have the host's normal logical-coordinate scale applied. Color changes do not require new masks. Draw never decodes nor opens files, and returns false on a cache miss so the existing native glyph stays available. Defensive native invalid-ID resolution attempts the one registered rail default, then returns false if unavailable. Clear the cache on a config/scale change if appropriate. It holds at most 96 physical alpha masks, each at most 96×96; normalized imported masks are separately bounded to 52×96×96 and do not count as external image cache entries.

## Explicit imports

No SVG is accepted from a user selection. Runtime loads PNG only, absolute selected paths only, no scan or remote retrieval. It rejects symlinks in every directory and the final filename, nonregular files, more than 256 KiB and dimensions over 512×512 **before decode**. A whitelist rejects compressed metadata and unsupported chunks (including APNG), and only a nonempty alpha mask with some transparency is accepted. `semantic_icons_import` validates and atomically copies the exact bounded PNG into the caller-controlled private 0700 store directory using a validated role filename and 0600 permissions. Only after success should the host persist the `local:<role>` override. An invalid replacement leaves the old slot untouched. The source path is never persisted. Loading a missing, invalid or symlinked slot clears that native slot and permits the active preset fallback. Resetting the role does not remove its imported slot; replacing it reuses the bounded slot.

## Development and verification

The checked-in static SVGs are author-owned; no runtime SVG parser or new runtime dependency is used. `tests/generate_semantic_icons.py` is an offline developer tool that validates the installed source subset and rasterizes at physical sizes 16, 24, 32, 48, 64 and 96 using local Cairo/librsvg. The generated `native/semantic_icon_masks.inc` stores the resulting RLE alpha masks and stable role/asset registry. For noncanonical physical sizes the native prepare stage resamples the next larger embedded mask. No image is regenerated at paint time.

```
python3 tests/generate_semantic_icons.py
cc -std=c17 -Wall -Wextra -Werror -I native $(pkg-config --cflags cairo) \
   native/semantic_icons.c tests/semantic_icons_test.c $(pkg-config --libs cairo) -o /tmp/icon-test
/tmp/icon-test
blood test
```

The native synthetic test renders all 68 assets at logical 16/24/32/48 at 1×/2× and light/dark tint, and verifies cache capacity, exact fallback, independent persisted local masks and hostile inputs. Project artwork and code are covered by the repository's WTFPL.
