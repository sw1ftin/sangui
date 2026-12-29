# Wallpaper gallery

Static images and local videos have separate tabs in a continuously scrolling gallery, with a slim scroll indicator when content overflows. Local thumbnails use bounded, format-specific PNG, JPEG, BMP and WebP decoders (the installed WebP loader is optional); unsupported or malformed files stay unavailable. Pick the folder, target display and fit, then select and apply a file. Palette source is a separate explicit choice. Live output selection requires a named connected display and a supported video backend. Applying a file does not enable wallpaper ownership automatically.

Wallhaven is optional. Open its tab and enable it for the current visit. Typing does not transmit a search: submit explicitly using Search or Enter. Only SFW results from the public API are accepted, and only visible results request thumbnails. Load more appends up to five bounded pages. There is no account, API key, automatic refresh or background fetching after leaving the view.

Save downloads only the selected wallpaper to the Sangui user data directory (`sangui/wallpapers/wallhaven`); Apply downloads that file and sets it for the selected display. Downloads accept only structurally checked JPEG/PNG bytes with explicit typed decoders and dimensions supported by the renderer (up to 16,777,216 pixels, 32 MiB), fixed HTTPS hosts and canonical paths. The dedicated local store holds at most 64 images and 512 MiB, never overwrites existing files, and does not remove user files to make room. Wallhaven access requires `curl` with HTTPS support. Previews are held in a bounded in-memory cache.

## Verification

The normal release binary can exercise `tests/mock_wallpaper_gallery.py` without reaching the provider. The full remote-flow fixture is built separately with `SANGUI_WALLHAVEN_UI_TEST` defined in the native compiler and output named `wallhaven-ui-fixture`; run `tests/mock_wallhaven_ui.py` against that binary. It refuses to run with a normal release binary. The fixture uses an isolated local responder, never the public service. The test-only override is excluded from release builds.
