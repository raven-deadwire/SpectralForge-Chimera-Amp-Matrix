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

## Monitoring the output

- LIMITER and CEILING share the output processor and its automation with
  Dynamics. LIVE shows the sample ceiling in dBFS. STUDIO shows the true
  peak ceiling in dBTP. The caption follows the mode actually in use.
- GR shows current limiter gain reduction in dB. SHORT and INT show
  short-term and integrated loudness in LUFS. MAX holds the maximum true
  peak in dBTP. RESET restarts the shared measurement without editing gain.
- CLEAR SOLO releases solo on active rigs only, preserving mutes and the
  solo state of rigs hidden by the current mode.
- In Classic the mic blend is available only with both mics and the cabinet
  active. In Matrix the LOW room send follows the amp branch. Direct-only
  operation disables that send without overwriting the saved amount.
