# Concert recording — soak protocol and switch gate

Goal: prove that the studio's **native recorder** ([`STUDIO_SPEC.md` §3.10](STUDIO_SPEC.md#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open))
can hold a real concert: 18–32 channels, multi-hour, 48 kHz / 24-bit, on the same machine, cable and
interface as the show — and that the resulting session is **byte-clean by `cm-record`'s own rules**.

**Status: not yet run.** The recorder side of stage **R2-A** is delivered (2026-12-06 … 2026-12-08:
journal + flush ≤2 s, preallocation/disk guard, device-loss auto-stop, equal channel lengths, RF64
repair), but **no soak has been executed**, and one of the criteria below is **blocked**: re-opening
a crashed session cannot yet finalise channels from `journal.jsonl` — the journal is written but
never replayed (FR-CAP-14 «partial», [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §4.2 п. 1). The gate is
[D31](STUDIO_SPEC.md#12-decisions-baseline-adr-style-table), reasoned in
[ADR 0005](adr/0005-recorder-switch-gate.md). Until the sign-off table below is green, **live
concerts are recorded with `cm-record`** and the studio records training sessions only (double path).

---

## 1. What is being proven

| Claim | Evidence |
|-------|----------|
| The capture path never drops frames under concert load | 0 `xrun` events, 0 lost frames, equal frame counts across channels |
| The session is a valid `cm` session | `cm-record verify <session>` exit 0, `cm-record repair --dry-run` clean |
| The writer survives a crash | `kill -9` drill: re-open finalises from `journal.jsonl` with no external tools — **blocked until journal replay exists** (FR-CAP-14) |
| Long sessions are trustworthy | ≥ 9 h RF64 drill (separate — see §5) |
| The UI does not starve the writer | meters at 32 channels, waveform/peak scan running, 60 fps timeline during the run |

Not proven here: mixing/mastering quality, A/B loudness (that is stage R6), overdub/punch-in (out of
scope, NG14).

---

## 2. Prepare

```bash
# A fresh session root; one directory per run so runs never mix
~/concerts/soak/soak-18ch-2h        # Soak A
~/concerts/soak/soak-32ch-3h        # Soak B
```

- [ ] The **same** interface, USB port, cable and buffer size as the concert (buffer documented in
      the report).
- [ ] **18 physical inputs** for Soak A; **32** for Soak B. Where the interface has fewer, use a
      generator/loopback and record the substitution in the report — the run is about the *writer*,
      not the presets.
- [ ] Channel **preset** applied (`band-18` or the 32-channel equivalent); roles reviewed, because
      they name the files (`audiofiles/NN_<role>.wav`).
- [ ] **Free space**: ≈ 0.46 GiB per channel-hour (24-bit/48 kHz mono) ⇒ Soak A ≈ **17 GiB**,
      Soak B ≈ **44 GiB**; leave ≥ 100 GiB free. Confirm the actual figure in the report.
- [ ] Monitoring enabled (the engineer must hear the inputs — FR-CAP-19); a quiet headphone check is
      part of the run.
- [ ] Tools: `cm-record` CLI available on the machine (for `verify`/`repair`), plus `df -h`,
      `iostat` (Linux) / `iostat -w 60` (macOS), and a thermometer read-out
      (`sensors` on Linux, `powermetrics` on macOS).
- [ ] Record the build: `raw-radio-studio --version`, git describe, interface name, buffer, OS.

---

## 3. Run

1. Open a **new session** in the soak directory; apply the preset; arm all channels; verify the
   free-space ETA shown in the record panel.
2. Note `t0`; start `iostat`/temperature sampling every 15 min; start the capture.
3. Play the programme (backing track or live band) at concert levels for the **full duration**
   (2 h for A, 3 h for B). Do not touch the device, the buffer or the session while rolling.
4. During the run, open the mixer/meters and let waveform peaks generate — the point is that UI work
   and peak scanning **must not** disturb capture.
5. Every 15 min record: xrun counter, dropped frames, `df -h`, temperature, process RSS.
6. At the end: stop, wait for finalisation, note `t1` and the exact duration.
7. **Verify with the other implementation**:
   ```bash
   cm-record verify <session-root> --json   # must be exit 0
   cm-record repair <session-root> --dry-run --json   # must report nothing to fix
   ```
   Keep both JSON outputs with the run.
8. Fill the report table (§6) and save the artefacts (journal, verify JSON, logs) next to the run.

---

## 4. What to measure

| Metric | How | PASS |
|--------|-----|------|
| xruns | session counter + `journal.jsonl` (`kind:"xrun"`) | **0** for the whole run |
| Lost frames | sum of `xrun.lostFrames` | **0** |
| Channel length equality | `cm-record verify --json` (length mismatch) | none; spread ≤ 1 ms |
| Format | `cm-record verify --json` | 48 000 Hz / 24-bit / **mono**, `bext` present |
| Duration accuracy | actual `t1 − t0` vs `frames / 48000` | Δ ≤ 1 s |
| Container | verify output | `WAV` for 2 h/3 h runs; `RF64` only in the ≥ 9 h drill |
| Written size | `du -sh <session>` | matches ≈ 0.46 GiB per channel-hour ± 5 % |
| Free disk | `df -h` every 15 min | never below 15 %; disk guard never triggers |
| Journal cadence | `journal.jsonl` `frames` timestamps | gaps ≤ 2 s (FR-CAP-9) |
| Disk latency | `iostat` samples | no long stalls (note the max) |
| Temperature / throttling | `sensors` / `powermetrics` | no throttling |
| Process RSS | `ps -o rss` | stable, no monotonic growth |
| UI responsiveness | manual | meters update at 32 ch; playhead/zoom smooth; no freeze during peak scan |
| Monitoring | manual | inputs audible for the whole run, monitor level control works |
| Session readability | open the directory in the studio **and** run `cm import --recording` on a copy | both succeed |

---

## 5. `kill -9` drill (part of the gate)

1. Run a short capture (10 min, 18 channels) and, mid-roll, `kill -9` the studio process.
2. Confirm the on-disk state is a torn session: `journal.jsonl` tail may be partial.
3. Re-open the session in the studio: it must finalise every channel from the journal, discard only
   the partial tail line, and report recovered/estimated-lost frames (FR-CAP-14).
4. `cm-record verify <session>` must then agree with the studio's lengths.
5. PASS: **no** frames lost beyond the last ≤ 2 s flush window; no manual file surgery.

**RF64 drill (separate, not part of the two soaks).** Loop one channel pair for **≥ 9 h** (crosses
4 GiB per file at ≈ 8.28 h) and confirm: the writer switches to RF64 transparently, playback and
finalisation work, `cm-record verify` reports `RF64`, and `WavRepair` (FR-CAP-8) no longer reports the
file as `consistent` without examining it.

---

## 6. Report template

```markdown
### Soak <A|B> — <channels> ch × <hours> h

- build: <raw-radio-studio --version / git describe>
- interface: <name>, buffer <n> samples, sample rate 48 000, 24-bit
- started / ended / duration: <t0> / <t1> / <h:mm:ss>
- channels: <n> (preset: <name>)
- xruns: <n>      lost frames: <n>      length spread: <ms>
- journal max gap: <ms>      max iostat latency: <ms>
- size on disk: <GiB> (expected ≈ <GiB>)
- free disk min: <%>      temperature: <max>      RSS: <start> → <end>
- `cm-record verify`: exit <code>; `cm-record repair --dry-run`: <clean|findings>
- UI: meters <ok|issue>, zoom/scroll <ok|issue>, peak scan <ok|issue>
- monitoring: <ok|issue>
- verdict: PASS / FAIL — <notes>
```

---

## 7. Gate sign-off

Both soaks green **and** the `kill -9` drill green ⇒ stage R2 may record live concerts (D31). Until
then the studio is **training only** and `cm-record` carries the show.

| Run | Date | Channels | Duration | xruns | Lost frames | verify | repair | Verdict |
|-----|------|----------|----------|-------|-------------|--------|--------|---------|
| Soak A | — | 18 | 2 h | — | — | — | — | **not run** |
| Soak B | — | 32 | 3 h | — | — | — | — | **not run** |
| `kill -9` drill | — | 18 | 10 min | — | — | — | — | **not run** |
| RF64 drill (≥ 9 h) | — | 2 | 9 h+ | — | — | — | — | **not run** (not a gate item; required before long sessions) |

Reference machine and interface for all runs: the Epic 7 acceptance hardware
(`STUDIO_SPEC.md` [§4.1](STUDIO_SPEC.md#41-performance), D21) — record any deviation in the report.
