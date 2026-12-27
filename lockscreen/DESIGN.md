# Pulse Lock

Approved direction: independent Blood-first shell locker with native Cairo drawing and Wayland ext-session-lock-v1 only. Minimal wall-clock/date, one password field, stable status line, optional left/center/right alignment. Read shared Sangui theme, wallpaper and palette; read only `[lockscreen]` settings (`clock`, `date`, `alignment`, `background`, `dim`, `blur`, `motion`). Never sample desktop pixels, expose notification content, or use layer-shell as a lock substitute. Opaque frame, safe solid fallback and contrast-safe colors. Keep credential bytes in a small native secret buffer, never pass them into Blood, command lines or logs. An established system PAM service and a compositor-supported secure lock are prerequisites. No installation of PAM policy or live lock in tests; unsupported/auth failures must not unlock.

## Implementation plan

- [x] Create Blood layout & state functions; failing model unit tests for center/left/right, narrow, hidden clock/date, lock/auth outcome gate, reduced motion; implement and retest.
- [x] Build C ABI native image primitives and read-only config; render Blood layout to real Cairo PNG, test output size, opacity, contrast, wallpaper/solid and states on 1x/2x/narrow.
- [x] Connect real ext-session-lock-v1 using official protocol, per-output buffers and xkb inputs, fixed-size secret and independent PAM worker. Exercise lifecycle on a fake Wayland server with no real auth/lock; no PAM installation. if the necessary system policy/backend or verification is unavailable, gate real lock and document fallback to the system's installed secure locker.
- [x] Verify `blood check`, `blood test`, native strict compile, PNG test and system entry point; inspect previews, document evidence and limitations. Commit only lockscreen paths.
