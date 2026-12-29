# Media visualization capability

The Media panel/desktop/popup currently uses event-driven MPRIS metadata and controls. The `pactl`/`wpctl` integration supplies configured volume and mute, not real-time amplitude. There is deliberately no simulated visualizer or placeholder toggle.

A future opt-in **peak meter** can use a server-side PulseAudio peak stream rather than recording PCM. The official [volume-control UI guidance](https://www.freedesktop.org/projects/pulseaudio/Documentation/Developer/Clients/WritingVolumeControlUIs/) describes `PA_STREAM_PEAK_DETECT`, and the [stream API](https://freedesktop.org/software/pulseaudio/doxygen/stream_8h.html) documents binding a recording monitor to a specific playback stream using `pa_stream_set_monitor_stream()` before connecting it. A peak stream is not a frequency spectrum; do not label it as such.

Requirements before shipping:

- Explicitly enabled per widget, active only while a visible widget is displaying the playing media player. Pause/disappearance, disable, backend owner loss and shutdown must release the stream immediately.
- Resolve the selected MPRIS bus owner's process identity to exactly one currently playing sink input, then positively verify that input and its corresponding output monitor. Ambiguous/missing matches or backend reassignment remain unavailable. Never fall back to a general output monitor or microphone.
- Require real server-side peak capability and exact per-stream binding. Reduce peaks to bounded display values in memory, discard the input immediately, no audio storage, network transfer or raw PCM pipeline. Neither `parec` nor an arbitrary external visualizer helper is a substitute: the existing CLI outputs recording data rather than peak-only values.
- Keep the audio backend optional, with no new mandatory dependency or capture permission. A missing or incompatible library/backend must leave the feature unavailable.
- Verify lifecycle, denied/removed/reassigned streams and target isolation on actual PulseAudio and PipeWire-Pulse sessions before exposing the setting. Native mock tests alone are insufficient to establish server behavior.

No local playback session or isolated sound server was available during the current development checkpoint; the feature remains unimplemented/unavailable until those checks can be performed.
