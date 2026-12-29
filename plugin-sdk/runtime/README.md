# Blood-native Plugin Host

The production-target runtime is independent of the Python development reference and uses Blood 0.0.26, the system's bubblewrap and glibc. There is no Python, libseccomp, GUI toolkit, GPU, shell, or third-party language runtime dependency in its binary. It remains a standalone package, off by default; the actual shell must not enable execution until both live isolation and sandboxed sample invocation pass on the target system.

## Build and verify

From `plugin-sdk/runtime`, use the pinned Blood compiler and trusted system Clang/LLD:

```sh
BLOOD_JOBS=1 blood check
BLOOD_JOBS=1 blood test
BLOOD_JOBS=1 blood build --release --frozen -o ./plugin-host
```

The protocol test suite covers strict JSON including duplicate keys and lone escaped surrogates, schema/version/unknown grant validation, oversize/malformed/unsolicited responses, text controls, exact digest, command selection state and explicit Quick Run activation. The Blood DOM normalizes isolated surrogate escapes, so the policy rejects them before decoding. The C transport has no JSON or permission policy. The tiny compiled fixture below exercises its private bounded process/fd lifecycle without launching third-party code.

```sh
cc -std=c17 -Wall -Wextra -Werror tests/sandbox_test.c -o /tmp/plugin-sandbox-test
/tmp/plugin-sandbox-test
```

The real isolation test executes a trusted synthetic probe through the same production sandbox launcher:

```sh
cc -std=c17 -Wall -Wextra -Werror ../tests/sandbox_probe.c -o /tmp/plugin-probe
cc -std=c17 -Wall -Wextra -Werror tests/live_sandbox.c -o /tmp/plugin-live
/tmp/plugin-live /tmp/plugin-probe
```

**Only a zero exit and `Real native sandbox isolation probe passed` are success.** In the development cloud environment this fails: distro binaries have remapped uid 65534 rather than required uid 0, and a direct bubblewrap namespace probe separately fails on NETLINK_ROUTE. We cannot claim live isolation or enable production runtime by default. No fallback is implemented.

## Invoke a previously installed bundled sample

After passing the real probe, use the explicitly trusted development installer described in the [SDK guide](../README.md) to build the sample. It creates `manifest.json`, `plugin` and `sha256` in the specified directory. Build only source you wrote/audited; installation itself is not a sandbox and the compiler never runs as part of a render.

```sh
printf '%s\n' '{"api":1,"kind":"render","settings":{"label":"Sample widget"},"input":""}' > /tmp/plugin-event.json
./plugin-host invoke "$HOME/.local/share/sangui/plugins/hello" /tmp/plugin-event.json panel.widget
```

Expect one JSON object with `kind: panel.widget` and text `Sample widget`. Without the explicit final capability this must exit nonzero before reading the executable. Non-render events additionally require `--activate`; command selection has no standalone CLI shortcut because it requires host-owned previously displayed contribution state. The CLI accepts only absolute input paths and never paths or commands from a plugin response. The shell should call the typed Blood `invoke` adapter with a manifest-reviewed grant set, activation and prior contribution owned by the UI. Each plugin remains disabled by default; grant decisions must be pinned to the reviewed manifest and binary identity and cleared after reinstall. Render only validated plain text or menu labels.

The native host validates the request before reading the binary, verifies SHA-256 over its exact bounded bytes, and passes those bytes into a sealed memfd; it never reopens an untrusted executable pathname. The C transport allows only fixed bubblewrap argv and safe system mount paths, starts a fresh process group, clears the environment, closes inherited fd handles except intentional setup handles, and uses caps on wall time, CPU, address space, output, file size and number of fds. Its seccomp program compares `AUDIT_ARCH_X86_64` before syscall matching; all syscalls outside the narrow explicit allowlist return EPERM (foreign architecture kills process). No fork/clone, network sockets, mount/device or kernel namespace operations are allowed inside the plugin. Setup errors return failure. Do not remove the positive real-isolation gate to make a demonstration work.

During development, the compiled Blood host's native policy suite passed 6/6; the bundled panel compiled separately against Blood 0.0.25 and passed setting/render/click wire fixtures. The native host was built in dev mode (774,608 bytes, only glibc and loader linked); its ungranted and sandbox-unavailable CLI cases both exited 1. This is separate from target-distro live-isolation verification.
