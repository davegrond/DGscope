# Plan: a full-screen generator on the phone panel

Status: built 2026-12-12. The generator screen, the virtual generator and the
probe coupling are in the tree. The real path is checked against the desktop
virtual meter; a meter at the bench is still the last check.

## 1. What the panel does today

- The top bar has a pen for the chalk note. The last key of the key pad is a
  second pen for the same note, so the function has two keys.
- The meter picks the screen. `PanelGen` in `PanelModes.kt` shows the generator
  only while the meter is in GEN mode: the wave, the frequency, `+`, `-` and
  the output. Nothing on the phone asks for GEN mode, so the only way in is the
  MODE key on the meter.
- The virtual meter has a fixed 1 kHz block on CH1 and a 500 Hz sine on CH2.
  It ignores `generator.set` and reports an empty `GeneratorState`.
- The desktop app has a Generator key that switches the meter between SCOP and
  GEN. Its generator page sets the waveform, the frequency (with a unit), the
  duty, the profile, the DAC levels, the drive, the start-up and the output,
  and shows a preview of the wave.
- The desktop virtual meter dialog couples CH1 and/or CH2 to the generator
  output. The generator then supplies the waveform, the frequency, the level
  and the output state; the manual source of the channel stays aside, so
  uncoupling restores it.

## 2. Goal

One generator screen that:

1. sets the real generator over the link and shows what the meter confirms;
2. sets the virtual generator when Virtual is on;
3. can attach the virtual generator to CH1 and/or CH2, as the desktop does.

The screen owns the whole panel body, not a card under the plot. The second
pen key becomes the GEN key.

## 3. Behaviour

| Action | Real meter | Virtual |
| --- | --- | --- |
| `GEN` key | `mode.set gen`, screen opens | screen opens, frames keep running |
| Shape, frequency, duty, output | `generator.set` | the same command to `VirtualMeter` |
| `BACK` | `mode.set scope`, scope returns | scope returns |
| CH1 / CH2 coupling | not shown | shown, sets the virtual coupling |

- The screen shows the values that the meter confirms (`state.instrument.gen`).
  Every key sends at once, like the rest of the panel. There is no draft and no
  SET key.
- On a real meter the frame stream stops in GEN mode. The screen then has no
  live trace; the preview shows the wave. This is the desktop behaviour too.
  On the virtual meter the frames keep running, so a coupled channel shows the
  result as soon as the scope returns.
- If the meter is already in GEN (the MODE key on the meter), the phone shows
  the same screen. `BACK` asks for SCOPE.
- The top bar keeps the name, the link lamp, the mode and the power key, as on
  the DMM screen. The chalk pen stays in the top bar only.

## 4. The screen

```
+--------------------------------------------------+
| DGscope   [GEN]              virtual     []  [on]|  44 dp top bar
+--------------------------------------------------+
| GENERATOR                              OUTPUT ON  |
|                                                  |
|                  1.000 kHz                       |  big, monospace
|                                                  |
|  +--------------------------------------------+  |
|  |            one period of the wave          |  |  preview, weight 1
|  +--------------------------------------------+  |
|                                                  |
|  [ SINE ] [SQUARE] [TRIANGLE]                    |
|  [ HALFSINE ] [POSITIVE] [SAWTOOTH]              |  two rows of three
|                                                  |
|  [   -   ] [   1.000 kHz   ] [   +   ]           |
|  [   -   ] [   DUTY 50 %   ] [   +   ]           |  only for SQU
|                                                  |
|  [            OUTPUT ON / OFF               ]    |
|                                                  |
|  PROBE                                           |  virtual only
|  [ CH1        ] [ CH2        ]                   |
|  A coupled channel follows the generator output. |
|                                                  |
|  message line                                    |
+--------------------------------------------------+
```

- Shapes use the meter's six commands and the desktop labels: Sine, Square,
  Triangle, Half sine, Positive sine, Sawtooth. The active one is lit.
- Frequency: `formatValue(gen.frequency, "Hz")` in the large box. `-` and `+`
  step along `GenLadder`, 0.1 Hz to 1 MHz, as the current screen does.
- Duty: only for SQU, 1 % steps between 1 % and 99 %. Hidden for the other
  shapes, as on the desktop.
- Output: one wide key, lit when the meter reports the output on.
- Preview: the existing `WavePreview`, moved to the new file, drawn from the
  confirmed shape and duty, so it also shows the wave on a real meter without
  frames.
- Coupling: a `PROBE` block with `CH1` and `CH2`, lit when coupled. Tapping a
  key couples or uncouples that channel. The block is hidden outside Virtual.
- Feedback: `state.message` or `state.notice` at the bottom, as on the DMM and
  GEN screens now.

## 5. Files

| File | Change |
| --- | --- |
| `android/panel/.../PanelGenerator.kt` | New. The screen, the shape keys, the frequency and duty keys, the output key, the coupling block and the wave preview. |
| `android/panel/.../PanelKeys.kt` | The last `✎` key becomes `GEN`, with an `onGenerator` callback. |
| `android/panel/.../PanelApp.kt` | Pass the callback; show `PanelGenerator` for `MeterMode.Gen` with `virtual`, the meter and the coupling; add the generator screen to `BackHandler`. |
| `android/panel/.../PanelModes.kt` | Remove `PanelGen`, `WavePreview` and the generator-only helpers that move to the new file. |
| `android/panel/.../VirtualMeter.kt` | Generator state, `generator.set`, coupled channels, signal and measures. |
| `android/panel/.../PanelTest.kt` | Nothing except the name; the source keeps feeding frames in Virtual. |
| `docs/beta/android-panel.png` | Regenerated by `make phone-shot`; it keeps the scope view, as before. |
| `release/1.63.md` | Short note in English. |

No change to `RemoteClient`, `PanelLink` or the shared protocol types: the
existing `GeneratorState` already carries shape, frequency, duty and output.

## 6. The virtual generator

`VirtualMeter` gets five fields:

```kotlin
private var genShape = "SIN"
private var genFrequency = 1000.0
private var genDuty = 50.0
private var genOutput = false
private var coupled = emptySet<Int>()
```

- `generator.set` checks the same arguments as `RemoteHub`: shape is one of
  `SIN`, `SQU`, `TRI`, `HALF`, `POS`, `RAMP`; frequency > 0; duty 0 to 100;
  output true or false. A bad field is ignored, as the virtual meter ignores
  unknown commands today.
- `instrument.gen` reports the four values, so the screen works from the same
  confirmation path as a real meter.
- `signal(channel, t)`: when the channel is coupled and the output is on, the
  generator supplies the wave at `genFrequency`. When the output is off, a
  coupled channel shows 0 V, as on the desktop. An uncoupled channel keeps its
  block or sine.
- Levels: 0 V low and 1 V high, the desktop LOW preset (1 Vpp). Level and
  profile keys are out of scope for the first version.
- Shapes: sine, square with duty, triangle, half sine, positive sine and
  sawtooth, with the same formulas as `PanelModes.kt` uses for the preview.
- `measures`: a coupled channel reports Vpp, RMS and frequency of the generated
  wave, not the fixed 1 kHz or 500 Hz numbers. A square of 1 Vpp has a
  different RMS than a sine, so the numbers follow the shape.
- `triggerTime()` already samples `signal()`, so the trigger follows the
  generator without extra work.
- Coupling is set from the screen with `meter.setCoupled(channel, on)`, not
  over the link. It stays while the app runs and is not saved in preferences.
- AC coupling of a channel is not modelled today; it stays out of scope.

## 7. Protocol notes

- No firmware change is needed. `generator.set` takes `shape`, `frequency`,
  `duty` and `output`; `mode.set` takes `gen` and `scope`.
- `RemoteHub` polls `SOUR:FUNC?`, `SOUR:FREQ?`, `SOUR:PULS:DCYC?` and `OUTP?`
  only while the meter is in GEN mode. The phone must switch the meter to GEN
  to show confirmed values.
- A shape change is a range change for the meter. The desktop sends 1000 Hz
  and then the wanted frequency. The phone does the same, in two calls with the
  shape first: `RemoteHub` puts `frequency` before `shape` inside one call, so
  one call would set the frequency before the new shape.
- Duty goes out only for SQU.
- In GEN mode the stream stops, so the rate line is empty and the scope keeps
  its last frame. That is expected, not an error.

## 8. Steps

1. **Rename TEST to VIRTUAL.** Done in this change: the key, the strip text,
   the header status and the comment. Internal names (`testOn`,
   `PanelTest.kt`) stay; they describe the test source, not the key.
2. **Virtual generator engine.** State, `generator.set`, coupling, signal and
   measures. Check on the emulator with a coupled square on CH1. (M)
3. **Generator screen.** New file, shape keys, frequency ladder, duty, output,
   preview. Swap the second pen for `GEN`. (M)
4. **Real path.** Mode switch, back, shape-then-frequency order. (S)
5. **Pass and release.** Emulator run, screenshot, release note 1.63, version
   bump. (S)

## 9. Done when

- The second pen is gone; `GEN` opens the generator, `BACK` returns to the
  scope, and the top bar pen still opens the chalk note.
- On the emulator in Virtual: `GEN` opens the screen; `OUTPUT ON`; `CH1`
  coupled; `BACK`; CH1 shows the chosen shape at the chosen frequency with
  1 Vpp. Uncouple restores the 1 kHz block.
- A shape change keeps the chosen frequency; duty shows only for Square.
- On a real meter: `GEN` switches the meter, a shape and a frequency show on
  its display, the reading comes back to the screen, and `BACK` returns to the
  scope.
- The TEST key reads VIRTUAL everywhere in the app.

A real-meter pass needs the meter at the bench; I can check the emulator and
the desktop server with the virtual meter, not the hardware.

## 12. Result

Checked on the emulator in Virtual: GEN opens the screen, SINE, SQUARE,
TRIANGLE and SAWTOOTH switch and keep the frequency, `+` steps 1 kHz to
2 kHz, duty steps 50 % to 51 %, OUTPUT ON, CH1 follows the square at 1 Vpp and
uncoupling brings the 1 kHz block back. The hardware BACK key and SCOPE both
return to the trace.

Checked against `mcpstand` (the desktop virtual meter) over the real phone
link: GEN switches the meter to GEN mode, the screen reads SINE at 1 kHz, a
shape and frequency change gives SQUARE at 2 kHz, OUTPUT ON comes back, and
SCOPE returns to the live frames.

## 10. Out of scope

Arbitrary waves (CSV load, sketch, replay of a capture), profile, DAC levels,
drive, start-up, Bode, generator presets, saving generator settings in the app
(the meter holds them) and coupling over the link for a real meter.

## 11. Risks

| Risk | Mitigation |
| --- | --- |
| The meter resets the frequency after a shape change | Send the shape, then the wanted frequency again, as the desktop does. |
| No frames in GEN mode on a real meter | The preview draws the confirmed shape; `BACK` returns to the scope. Say this in the screen note. |
| The virtual signal aliases at high generator frequencies | The frame already samples four points per column; keep the generator ladder and accept the same limit as the real meter. |
| The virtual generator is ideal, with no probe load | State it in the plan and the release note; the desktop simulator has the same limit. |
| Two pens confuse the user again | One pen in the top bar, `GEN` in the key pad; the key caption names the function. |
