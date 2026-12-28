# Taskbar preview diagnostics

When the grouped window preview is already visible, press and hold an application icon, drag it horizontally to another icon and release in the taskbar. Repeat after hovering a preview card, then returning to its original taskbar icon. The preview should close as the application icon is pressed, the application should move on drop, and no application should be activated by the drag. Releasing outside the taskbar cancels the reorder.

If the issue persists on a real compositor, stop the existing Sangui instance and run the same build from a terminal with the opt-in geometry trace:

```sh
sangui stop
SANGUI_TASKBAR_TRACE=1 sangui 2>&1 | grep --line-buffered '^sangui-taskbar:'
```

Reproduce the sequence once, then stop the foreground process and restart normally. The filtered lines include logical surface geometry, relative pointer coordinates, press/drag decisions and monotonic timestamps. They contain no window titles, application names, window IDs, clipboard contents, or keyboard text. Do not share unfiltered output. The trace is disabled by default.

`sh tests/taskbar_preview_transport.sh` checks two independent actual Wayland client connections, a mapped preview and panel, pointer handoff, press, movement and release through a synthetic compositor. It also checks the no-focus-grab contract and intentional nonoverlap of the layer-shell geometry. That fixture does not establish how a real Hyprland installation routes pointer events.
