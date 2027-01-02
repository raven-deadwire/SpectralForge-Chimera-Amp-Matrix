# Rig mixer

**MIXER** opens a floating console and keeps the current editor page visible.
Close the window to resume editing. **Settings → Show compact layout** still
opens the earlier workspace. The studio header groups Compare, Preset and
the Classic / Dual / Matrix selector from left to right.

- INPUT and OUTPUT set the existing input and output gains.
- Each active rig has a level fader, peak meter, mute, solo, phase inversion
  and room send. Classic shows one rig, Dual two, and Matrix three.
- Faders trim each rig after its cabinet, before summing and the room send.
  Double-click a rig fader for unity. The room return is on the output strip.
- The lower controls follow the current mode and POST routing. A parallel
  rack exposes the same B contribution here and on the POST page.

Version 58 adds three automatable trims, `rigFader1` through `rigFader3`,
from −60 to +12 dB, defaulting to 0 dB for earlier sessions. The individual
rig meter taps run while the mixer window is open.

## Input buffer and full-band DI

Both the buffer and the DI start **off**, including when opening a session
saved before these controls were available.

- **IN BUFFER** applies once after the input trim, before both PRE paths.
  Select TUBE, VARI-Z or FET without occupying a pedal slot. TRIM changes
  the drive into the buffer and compensates the gain at its output. Lower
  VARI-Z percentages simulate a heavier pickup load. This control
  cannot change the input impedance of the recording interface.
- **STUDIO 4x** enables oversampling for the buffer. Leave it off for Live.
  This switch is independent of the Dynamics saturation quality setting.
- Click **DI OFF** to add the DI channel in Classic, Dual or Matrix.
  It takes the full-band PRE output after the two paths have blended,
  bypasses the heads and cabinets, and joins the rigs before the post-rig
  gate. This channel has no room send. It shares the common effects,
  POST and master processing with the rigs.
- Set **DI TRIM** first, then use the DI fader to mix against the rigs.
  The peak meter shows the DI contribution. M mutes, S solos and Ø
  reverses polarity. DI OFF retains the settings for the next activation.
- Matrix **LOW AMP** still sets the balance of the LOW band alone. When
  mixing full-band DI into Matrix, listen for low notes that build up
  or cancel and adjust the two contributions independently.

## Monitoring the output

- LIMITER and CEILING share the output processor and its automation with
  Dynamics. LIVE shows the sample ceiling in dBFS. STUDIO shows the true
  peak ceiling in dBTP. The caption follows the mode actually in use.
- GR shows current limiter gain reduction in dB. SHORT and INT show
  short-term and integrated loudness in LUFS. MAX holds the maximum true
  peak in dBTP. RESET restarts the shared measurement without editing gain.
- CLEAR SOLO releases solo on active rigs and the enabled DI, preserving
  mutes and the solo states of hidden rigs and the disabled DI.
- In Classic the mic blend is available only with both mics and the cabinet
  active. In Matrix the LOW room send follows the amp branch. Direct-only
  operation disables that send without overwriting the saved amount.

## PRE and signal alignment

In **PRE → Preamp / DI**, select **Gilded DI** for a two-stage valve
preamp with boost-only shelves at 150 Hz and 3.5 kHz and a 90 Hz low cut.
JACK VOL sets the jack level. Switching to XLR keeps the output at its
fixed level. Select **Deepstone** for a gain-dependent preamp with a
transformer output. Use GAIN to push the input and LEVEL to match the
bypassed volume. TRIM changes the drive with inverse compensation.
Both effects run at 4× and fit any owner on either row. Their outputs
feed the normal PRE path, even when MIXER DI is off.

For a direct blend, first listen to the DI solo with ROOM off. Match
its level to the rigs, release solo and raise the DI from a low level.
A sustained low note makes cancellation and polarity changes easier
to hear. Selecting XLR alone does not activate the mixer channel.

The input circuits and both PRE models share the full-band core in
`Source/AnalogEngine.h`. Each channel and pedal instance keeps its own
filter, bias and recovery state. These are voicings for evaluation.
Hardware response, input headroom and subjective matching still need
measured references. Existing three-band saturation is independent.

### Implementation and checks for [#435](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/issues/435)

- The tuner and pitch detector see the input before the buffer. The
  external key follows the additional buffer delay. Live adds no buffer
  delay. Studio reports its oversampler latency only while active.
- The DI avoids the SYNTH and CREATIVE amp-input inserts, amp and cab.
  Its delay matches the head's processing latency. The cabinet IR's own
  timing stays intact. A lone DI solo silences existing room tails while
  room processing continues. A rig and DI may be soloed together.
- Version 60 appends the two PRE banks for ten owners. Version 61
  appends the four input and six DI controls. The original parameter
  order and model numbers are stable. Both additions default to off
  for a project with no new routing fields.
- Build the engine, integrated processor, pedal board and pedal expansion
  tests. Run `ctest --test-dir build -C Release --output-on-failure -R '^Chimera(AnalogEngineTests|AnalogRoutingTests|PedalBoardTests|PedalExpansionTests)$'`.
  The routing fixture compares a full ten-slot pedalboard with the soloed
  DI in series and at three parallel blend positions. It checks the host
  bypass impulse, trim, polarity, room isolation and session recall.
