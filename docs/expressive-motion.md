# Sangui motion system

Sangui's motion foundation is an original damped oscillator, inspired by the separation of spatial movement and visual effects described in [Material Design's motion guidance](https://m3.material.io/styles/motion/overview/how-it-works). It does not import Material Components, copy shapes, use liquid glass or require a continuous rendering loop.

## Tokens

| Scheme | Spatial movement | Effects (color, opacity) |
| --- | --- | --- |
| Expressive | Slightly underdamped, limited bounce | Critically damped, monotonic |
| Standard | Critically damped; only small permitted recoil on interruption | Critically damped, monotonic |
| Reduced | Immediate | Short monotonic transition, at most 70 ms |
| Off | Immediate | Immediate |

Fast, Default and Slow use original 100/145/200 ms timing hints. Existing per-component duration overrides are bounded to 60–300 ms when applicable; the maximum lifetime is 360 ms. Expressive displacement may extend by at most 4.5% of the requested travel and 6 logical units, further restricted by the caller's limit. Standard recoil is bounded at 1.5% / 2 units. Effects are always constrained to the source and destination and may discard velocity that would reverse a color or opacity transition. Use a much smaller limit for normalized scale (e.g. 0.01 for press compression).

Every sample uses elapsed monotonic microseconds and the analytical solution from the last retarget; the path therefore does not depend on monitor refresh rate. Spatial retargeting retains the current position and velocity. At a hard spatial clamp, outward motion is stopped as the visible sample is clipped. Settle to an exact final value with zero velocity via a conservative envelope or deadline. No arrays, threads, tick loops or explicit sleeps are required; a caller schedules frames only while `spring_active` is true.

## Integration phases

1. **Press and selection feedback:** compact 0.96–1.0 visual scale and color feedback; actual hit rectangles never scale. Keep focus rings and semantic icons in the existing shape system.
2. **Surface entry/exit:** Start, Quick Run, tray, dropdowns, notification stack and agent drawer use anchored visual transition within the existing fixed surface envelope. Do not resize or remap a Wayland surface per frame. Use effect tokens for opacity and spatial tokens only where direction has meaning.
3. **Retargeted layout:** dock neighbors, folders, search results and scroll use the same timed springs; dragged item follows pointer directly, nearby items move to exact slots. Interactions and hit-testing retain logical targets.
4. **Palette, hover and clipboard:** monotonic effects and bounded transitions, no extra polling when stopped. Preserve user-selected per-component disabled values and durations. Move shared physics into an appropriate local dependency before wiring the separate lockscreen UI; keep authentication and input handling unchanged.
5. **Verification:** compare actual native frames before/after, test interruptions, mixed-scale surfaces and 60/120/180 Hz callback schedules. No visual or geometry change is assumed until native integration is independently verified.

Launcher integration: Start and Quick Run use the native frame callback with the Blood spring; Quick Run keeps the input anchored while results occupy a bounded fixed surface. Closing disables pointer and keyboard input immediately, then animates out. Select the Motion scheme in Settings → Appearance → Style, or set `[animations] scheme=expressive|standard|reduced|off`. Off disables all listed decorative component animations without changing their stored styles or durations. The text caret retains its ordinary blink as an input/accessibility indicator; the legacy global motion toggle can also disable that blink. Reduced snaps older positional popup/drag/folder/notification/agent routes and caps remaining component duration to 70 ms. Existing global motion disable and individual disabled styles remain respected. Other effects retain their existing interpolation until migrated to the shared spring.

Taskbar reflow uses the same spring model, keyed by stable application-group tokens. Dragged icon stays attached directly to the pointer, while neighbors retain position and momentum if the insertion target reverses. Per-component drag duration and enable/disable, Standard/Expressive/Reduced/Off, group boundaries, exact final slots and real hit geometry are retained. The renderer schedules frames only while a neighbor remains active and discards settled state after dropping/cancelling; idle paths do not step springs.

Start folders use an anchored spring from the clicked tile, with an independent monotonic background effect. Reversing the same folder retains spatial velocity. Hover and pointer actions follow the last painted projection; closing blocks pointer actions immediately, while keyboard navigation can reopen the folder. Reduced and Off show the final layout immediately. The native synthetic compositor test covers reversals, input mapping and idle callbacks at 1×/2× and 60/120/180 Hz; the headless Start test verifies exact settled pixels. These fixtures do not use a physical compositor or personal application data.
