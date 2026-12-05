# CAB timing gate — one re-measurement for descheduled callbacks

`ChimeraOriginalCabIntegrationTests` (also run as `ChimeraCabExpansionIntegrationTests`,
`ChimeraCabExtendedTimingTests` and `ChimeraCabLayoutIntegrationTests`) times
three cabinets with six mics for 1600 callbacks per route (sample rate × block
size × channels) and fails when the wall-clock p99 reaches one block period
("CAB-only p99 exceeds one block period (runner CPU gate)"). That verdict is
unchanged. What is new: a route whose failure was the test thread **not
running** measures once more, and the second measurement's verdict stands.

## Why

On 2026-11-13 the gate failed four times on shared `windows-latest` runners
(PRs #308 and #311, in three different CAB tests) and passed each time the job
was re-run, at about three hours per re-run. The test binary is built from the
CAB sources only, and neither PR touched them. The logs' paired thread clock
showed the failing callbacks had done ordinary work:

| Route | Callback | Wall time | Thread cycles |
|---|---|---|---|
| 96 kHz / 256 / mono | slowest | 228,906 µs | 1,085,387 |
| 48 kHz / 64 / stereo | slowest | 88,782 µs | 547,497 |
| 44.1 kHz / 64 / mono | p99 | 3,518 µs | 212,872 |

The median callback of those routes took 60–164 µs. A million cycles is well
under a millisecond of CPU on any current core, so for more than 99% of the
slowest callback's wall time the thread was not running.

## Rule (`cabTiming::classifyMisses`, `Tests/CabTimingDiagnostics.h`)

- A callback's own work is estimated from its thread clock relative to the
  route's median callback: work ÷ median work × median wall time. The clock is
  CPU cycles on Windows (`QueryThreadCycleTime`) and thread CPU time elsewhere.
  Cycles are only divided by cycles of the same run; no cycle rate is assumed.
- A deadline miss is **descheduled** when that estimate fits in half the block
  period.
- A route measures once more only when its p99 failed, **every** miss was
  descheduled, every callback has a valid thread clock, and the median callback
  is itself within half the block period. At most one extra measurement per
  route.
- A miss with heavy work (real CAB cost) fails at once, as before. The
  2026-10-27 failures recorded in `RECALL_CAB_READINESS_20261027.md`, where
  thread CPU p99 equalled wall p99, would not have been re-measured.

## Evidence kept

- Every measurement that fails the p99 gate prints a `GATE_CLASSIFICATION` row:
  misses, how many were descheduled, the largest estimated work, the limit and
  whether it measures again.
- The discarded attempt's rows are printed with a `DISCARDED_ATTEMPT ` prefix
  and a `TIMING_RETRY` row gives the reason (first p99, misses, estimated work,
  limit). Its CSV is saved under `cab-timing-diagnostics/<suite>-discarded/`.
- Each route therefore still has exactly one `TIMING` / `PHASE` /
  `PAIRED_TIMING` row set and one CSV at its usual path, as
  `Tools/run_cab_realtime_ci.py` requires.

## Self-test (every run, every platform)

Before the measurement that counts, the test checks the rule:

- **Classifier on synthetic callbacks:** descheduled misses qualify; heavy,
  mixed, slow-route and clockless misses do not.
- **End to end on one route (48 kHz / 64 / mono), with the platform's thread
  clock:** twenty steady callbacks of the first attempt (every 50th from 200,
  after the warm-up and the automation storm) overrun by three block periods.
  Asleep (no CPU work), the route must measure again; spinning (CPU work), it
  must fail without a retry. A wake-up on a busy runner can itself cost real
  work, so the sleeping pass measures again when at least 18 of its 20 misses
  are descheduled; the strict all-misses rule is covered by the synthetic
  check. Rows are prefixed `GATE_SELF_TEST ` and CSVs go to
  `<suite>-selftest-*`.

Measured on Linux (six runs): sleeping misses were estimated at 105–186 µs of
own work against a 667 µs limit; spinning misses at about 4,000 µs.

The first CI run (PR #313) failed this self-test once on `macos-15`: the
sleeping pass was not measured again, although its misses showed little thread
CPU (91-219 us at the p99 and slowest callbacks, limit 667 us). The log did
not say which miss was counted as work. The likely one: the pass then also
overran callbacks 5 and 65, inside the warm-up and the automation storm, where
a callback's own work is far above the median. The overruns moved to steady
callbacks, the 18-of-20 allowance followed, and the `GATE_CLASSIFICATION` row
now records the classification of every failed measurement.

## Not yet validated

The Windows and macOS thread clocks are exercised only by the self-test in CI,
not locally. Whether the rule removes the flake can only be judged over
further runner executions.

## 2026-12-04: macOS measuring thread asks for USER_INTERACTIVE

`ChimeraCabExtendedTimingTests` failed twice on `macos-15` for PR #392 (Open
Beta run 47137365337, attempts 2 and 3) and passed on attempt 4; the PR did
not touch CAB code. Attempt 3 failed one route, 96 kHz / 32 / stereo: p99
419 us against 333 us, 22 misses of 1600, none classified as descheduled
(thread CPU of the slowest callback 4.1 ms), so the retry rule did not apply.

That route has the least headroom of the thirty: its median callback is 65 us
(macOS) to 75 us (Linux) against a 333 us period. Six local Linux runs of the
unchanged test passed with p99 172-311 us and 0-12 misses on it (16 fail).

The log row `CALLER_SCHEDULING` recorded the measuring thread at QoS 17
(UTILITY), the class JUCE gives the IR worker (`Thread::Priority::low`). A
host's callback thread does not run at the worker's class, so the test now
asks for `QOS_CLASS_USER_INTERACTIVE` on the calling thread before measuring
(macOS only) and prints a second row, `CALLER_SCHEDULING phase=measurement`,
with the request's error code and the QoS observed afterwards. The wall p99
gate, its budget, the retry rule and the worker's priority are unchanged.

Not established: why the macOS misses carried thread CPU time, and whether the
raised QoS removes the failures. The second can only be judged over further
`macos-15` executions; one passing run does not show it. Earlier macOS
evidence (for example `Validation/cab-residue-bank-native-8fa4e85b.json`) was
measured at QoS 17 and is not comparable in that respect.

## 2026-12-05: any failed route measures once more (owner decision)

**This section supersedes the rule above where they differ.**

The QoS change did not remove the failures. An A/B probe on one `macos-15`
runner (run 47505167685, branch `claude/cab-qos-ab-probe`, 20 alternating
pairs of the extended test) gave:

| Arm | Caller QoS | Passed | 96 kHz / 32 / stereo misses, mean |
|---|---|---|---|
| A, inherited | 17 | 20 / 20 | 2.7 |
| B, requested | 33 | 19 / 20 | 4.75 (2.8 without the failed run) |

The one failure was in arm B: 96 kHz / 32 / stereo (p99 860 us of 333 us, 41
misses) and 96 kHz / 128 / stereo (p99 2145 us of 1333 us, 21 misses) in the
same run, every miss charged to the thread's CPU clock (`descheduled_misses=0`),
so the rule above did not measure again. A stall the runner charges to the
thread's CPU clock cannot be told from CAB work by that clock.

Told this, the owner chose to widen the rule ("재측정 규칙 넓히는 쪽으로
진행해"). The rule is now:

- A route whose first p99 fails measures once more when its median callback is
  within half the block period (`MissClassification::mayMeasureAgain`). The
  second measurement's verdict stands. At most one extra measurement per route.
- A route whose median callback is over half the block period fails at once.
- The wall p99 gate and its budget are unchanged.
- The miss classification no longer decides the retry. It is still printed
  (`GATE_CLASSIFICATION`), and `TIMING_RETRY` carries `reason=descheduled` or
  `reason=work`.

What this gives up: a route that fails a single measurement with probability
p now fails the test with about p squared. A real CAB cost that puts p99 over
the period every time still fails both measurements; a cost that does so only
sometimes is now less likely to be caught by one run. `reason=work` retries
in the logs are the place to look for that.

Self-test, changed to match: the sleeping pass (first attempt only) must
measure again with `reason=descheduled` and then pass; the spinning pass now
overruns in both attempts and must measure again once (`reason=work`) and
still fail.

Verified on Linux only (all four test configurations pass). On Windows and
macOS the changed self-test first runs in CI. Whether the failure rate on
`macos-15` drops can only be judged over further runs.

