# Live shell comparison

Standalone Linux sampler, not part of the shell runtime. It compares named baseline and target
implementations without assuming the command line, keyboard shortcuts, or process layout of
either. It reports real process-tree memory/CPU during user-verified Wayland workloads, not
headless PNG render timings. Blood performs sampling orchestration, time normalization,
aggregation, and reporting; the small C boundary reads Linux procfs and checks process identity.
No Python, additional runtime libraries, privileged operations or third-party source code are
required. Source licensed under the repository WTFPL.

## Build and validate

With Blood 0.0.28, clang/lld, and a C compiler:

```sh
cd benchmarks/live-compare
blood check
blood test
blood lint
cc -std=c17 -Wall -Wextra -Werror -DBENCH_TEST proc.c -o /tmp/live-compare-fixtures
/tmp/live-compare-fixtures
blood build --release -o /tmp/live-compare
```

This separate package does not alter the main shell binary or its dependencies.

## Make the comparison fair

Use one real Hyprland session on the same laptop, with the same compositor version, power
profile, monitor count, logical/pixel resolution, refresh rate, scale, adaptive sync,
animation rules, static wallpaper and same wallpaper backend (if included in the shell's
process tree, note that). Use AC power, consistent temperatures, no background compilation
or downloads. Leave compositor settings and system services unchanged throughout. Record
`uname -r`, `hyprctl version`, `hyprctl monitors -j`, firmware/CPU/GPU, shell versions/commit IDs
and release build flags, matched enabled modules and update intervals in a local experiment
log. Do not publish personal monitor serial numbers or unrelated process details.

Use the same panel dimensions, app catalog, enabled workspaces/clock/language/taskbar
modules, tray icons, same visible application windows and same search query. Disable
unmatched extras for a common-feature run, then optionally measure the normal full
configurations separately and label them as such. Avoid publishing cross-feature comparisons
as like-for-like. Use each shell's documented normal launch/exit procedure **yourself**;
the sampler never starts or stops any process. Verify the other shell's panel and helpers
are absent before testing one shell. Do not run both shells simultaneously.

Record a compositor-only baseline with neither shell running and the same static wallpaper
and visible windows. Then measure each shell and, in separate repetitions of the same
scenario, the compositor. Report compositor costs in a separate row; do not subtract a
compositor-only PSS from shell PSS or conflate renderer CPU with shell CPU. Use an
alternating baseline, target, target, baseline block order across repeated sessions to limit
drift. If a separate wallpaper process is common to both, report it separately in every block.

## Run

Select the exact live root PID(s) from the process list. Verify identities yourself, and
include independent long-lived helper PIDs only when they are part of the measured shell.
The sampler follows descendants recursively and deduplicates overlapping roots. Do not pass
your session manager, terminal, or entire user process group. For example, with
manual launch of a single foreground binary in another terminal, pass its actual PID:

```sh
# Replace these values with the PID(s) of the shell you started and inspected.
shell_pid=12345
/tmp/live-compare live 15 3 5 "$shell_pid" > target-idle.tsv

# If the shell has an independent helper, include its actual PID too.
helper_pid=23456
/tmp/live-compare live 15 3 5 "$shell_pid" "$helper_pid" > target-idle-with-helper.tsv

# Separate compositor trial, same scenario, actual compositor PID.
compositor_pid=34567
/tmp/live-compare live 15 3 5 "$compositor_pid" > target-compositor-idle.tsv
```

Arguments: mode, seconds per trial (3–120), warmup seconds (1–120), repeated trials
(3–30), one or more root PIDs. Use `live` in Wayland only. The `fixture` mode allows
headless collector verification; its output is explicitly marked and must not be used
as live shell evidence. For release comparisons use at least 5 trials × 15 seconds per
scenario, ideally repeated in multiple alternating blocks. Warmup excludes first-use
catalog/font/cache initialization from steady-state measurements; keep separate cold-start
measurements rather than mixing them with these trials.

Redirect stdout to a TSV file named with shell/scenario/block, e.g.
`baseline-runner-input-A.tsv`. Warmup/sampling cues go to stderr. For static scenarios
set the state before warmup, let it settle, and leave the state unchanged until all
trials end. For dynamic scenarios repeat a fixed action at the same cadence during
each warmup and trial (e.g. use a separate stopwatch), **do not** launch a result.

| Scenario | Identical workload during each sample window |
|---|---|
| Idle | Panel visible, all popups closed, same windows and pointer location |
| Start open | Same app catalog and visible page, panel + launcher open, no typing |
| Runner input | Runner open; type the same fixed query, clear it, repeat once every 2 seconds, no launch |
| Tray (optional) | Same number/types of persistent tray clients; open equivalent tray menu; no actions |
| Media (optional) | Same local audio playback, same update interval; equivalent media widget visible |
| Resource monitor (optional) | Same fixed background workload and same refresh interval, resource widget open |

If a scenario is unsupported, report N/A, not zero. Keep tray/media helper applications
outside the shell process tree (measure those separately if included in a shell-specific
full-config test). Manually verify the actual shell state maps in every trial. This
tool never claims a requested popup actually appeared.

## Interpret the TSV

- RSS: aggregate process KiB from smaps_rollup `Rss:` (falls back to `VmRSS` if
  inaccessible); includes shared pages repeatedly. PSS: aggregate process KiB from
  smaps_rollup `Pss:`, proportionally divided shared pages. Neither includes all GPU or
  compositor-owned allocations; not a whole-system RAM total. PSS is preferable for
  comparison. Zero is a valid measurement; `NA` means unavailable.
- At each one-second interval the tool enumerates visible procfs process identities
  (PID + start time), recurses through parent PIDs, and checks selected identities again
  after reading memory. Exact root identity must remain present, or the run exits nonzero.
  Descendant changes/races are reported. Missing metric values count as missing
  process-samples, never silently zero. A memory sample is included only when every
  selected member's metric is readable. Only entirely complete trial medians are
  included in the aggregate. `valid` in a trial memory row counts complete samples;
  in aggregate rows it counts complete trials. Compare only fully valid runs.
- CPU uses the difference of user + system ticks (including threads in the process stat)
  across measured monotonic elapsed time (not nominal duration), converted with
  `sysconf(_SC_CLK_TCK)`. CPU is milli-percent of one logical core: divide by 1000
  for percent (e.g. 1250 = 1.25%, 200000 = two cores). A trial's CPU is NA if the
  observed member identities change, counters regress, or a selected process vanishes
  while being read. Workers that spawn and terminate entirely between samples, detached
  or reparented helpers not explicitly listed, and descendants hidden by procfs
  permissions may be missed: CPU is not a complete accounting for those workloads.
  Pick stable, observable process groups or mark results inconclusive.
- Compare aggregate median and observed min–max (error span), report valid trial count,
  repeat blocks if ranges overlap or results vary materially. Min–max is not a confidence
  interval. CPU of the sampler itself and compositor are excluded from shell process
  totals, but its procfs reads do have some system overhead; same sampling interval for
  both implementations. Report complete raw TSVs plus metadata; never infer actual
  compositor presentation latency from these metrics.

Headless smoke validation can use an inert test process without a compositor:

```sh
sleep 20 &
fixture_pid=$!
/tmp/live-compare fixture 3 1 3 "$fixture_pid"
wait "$fixture_pid"
```

The above is a collector test only. Use the existing headless renderer benchmarks for
render regressions. Real live cross-shell measurements require running the protocol on
your actual machine.
