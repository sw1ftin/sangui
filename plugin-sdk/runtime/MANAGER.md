# Local plugin manager (native)
This CLI is a standalone Settings integration target; it changes no panel IDs. It uses the SDK's Blood policy and native sandbox. All imports start OFF. It takes a dedicated, absolute, owner-only directory created by the user. It never searches HOME, downloads, compiles on discovery or executes installed plugins automatically.

```sh
cd plugin-sdk/runtime
BLOOD_JOBS=1 blood build --release --frozen -o ./plugin-host
mkdir -m 700 "$HOME/.local/share/sangui/managed-plugins"
ROOT="$HOME/.local/share/sangui/managed-plugins"
./plugin-host manager list "$ROOT"
```

Source compilation is explicit and independent of the shell. From the SDK directory use its trusted-local-source installer with pinned Blood 0.0.28 (see ../README.md). No package-provided scripts/dependencies are used. Select its completed local output directory; native import copies the manifest, exact digest-matching executable and digest into a new managed directory. It does not modify the original or run it. The trust flag confirms that the selected build was produced from reviewed trusted local source.

```sh
./plugin-host manager import "$ROOT" /absolute/reviewed/build-dir --trusted-local-build
./plugin-host manager list "$ROOT"
./plugin-host manager enable "$ROOT" hello --approve panel.widget
./plugin-host manager disable "$ROOT" hello
./plugin-host manager delete "$ROOT" hello --confirm
```

List displays validated names, declared capabilities and effective ON/OFF state. Approval grants must be an explicit, nonempty subset of the manifest's capabilities. Enable requires a **fresh positive synthetic sandbox probe** through the same actual runtime; a missing/failed probe disables all plugins and no consent is recorded. Grant records bind the manifest SHA256 and exact artifact SHA256, and validation is repeated before invocation. Grant changes invalidate previous contribution state; the typed manager invocation carries approval identity and refuses prior menu/command items from another approval. Rendering uses only the stored grant set; calling the SDK's lower-level developer CLI directly is not the manager API.

The root must be owner-only; managed entries are marked and use fd-relative regular-file reads/writes, no-follow paths and bounded bytes. Existing IDs cannot be overwritten. Delete requires explicit confirmation, removes only marked copies and only known files, refuses unexpected entries, and never recursively deletes source directories.

To verify a previously enabled plugin, use the same event JSON described in the SDK runtime guide:
```sh
./plugin-host manager invoke "$ROOT" hello /absolute/event.json
```

For non-render requests add `--activate`; commands require UI-owned previously displayed state and have no CLI shortcut. Do not execute plugin text or use plugin output as a shell command. The manager runs one event at a time; the UI should cache rendered results and avoid polling.

## Probe and verification
The embedded trusted probe is a tiny static x86_64 ELF built from `native/manager_probe.S`, not a path or code supplied by a plugin. It checks the explicit environment, synthetic host-file invisibility, absent ambient paths, denied Internet and Unix sockets/fork, and closed inherited descriptors. Regenerate:
```sh
cc -nostdlib -static -s -Wl,-z,noseparate-code -Wl,--build-id=none native/manager_probe.S -o /tmp/plugin-manager-probe
python3 -c 'from pathlib import Path; b=Path("/tmp/plugin-manager-probe").read_bytes(); Path("native/manager_probe_bytes.h").write_text("/* Generated from manager_probe.S; regenerate with documented command. */\nstatic const unsigned char probe_bytes[]={\n"+"".join("    "+",".join(f"0x{x:02x}" for x in b[i:i+16])+",\n" for i in range(0,len(b),16))+"};\n")'
```
The Python command is development-time generation only; runtime has no Python dependency. The positive probe cannot be overridden by configuration, environment, manifest, or user-passed binary. The cloud test environment cannot establish real isolation; native positive probe and sandboxed sample must still be verified on CachyOS.

```sh
BLOOD_JOBS=1 blood check
BLOOD_JOBS=1 blood test
cc -std=c17 -Wall -Wextra -Werror tests/manager_test.c -o /tmp/plugin-manager-test
/tmp/plugin-manager-test
```
