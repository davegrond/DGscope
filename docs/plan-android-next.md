# Plan: the next ten steps for the DGscope phone app

Status: proposal, 2026-12-11. The list orders the work by value for someone at
the bench, not by effort. The front panel stays: the app is the meter in the
hand, not a generic dashboard. Every step keeps the Dutch labels, the black
screen and the direct controls. Sizes: S is under a day, M is one to three
days, L is a week or more, for one developer.

| # | Step | Value | Effort | Needs protocol work |
| --- | --- | --- | --- | --- |
| 1 | Markers by hand | Measure any two points, not only one period | S | no |
| 2 | Capture, annotate, share | A result leaves the bench as a file | M | no |
| 3 | New look and a layout that fits | Works on a tablet and in landscape | M | no |
| 4 | DMM and generator screens | The meter's other modes stop being dead ends | M | yes |
| 5 | Spectrum and math on the phone | Analysis without the PC | M | no |
| 6 | Presets and quick keys | Repeated measurements take one tap | S | no |
| 7 | Every measurement the meter sends | More numbers, no extra traffic | S | no |
| 8 | One smooth screen | 40 frames look like 40 frames | S | no |
| 9 | Monitor mode with an alarm | Catch a fault while doing something else | M | no |
| 10 | Widget and Quick Settings tile | Reach the function without the app | M | no |

Version 1.50 already made the first move: the rate line shows what the meter
makes and what the app receives, and the stream closes when the app leaves the
screen.

Version 1.51 puts points 1, 4 and 5 in the app: A and B drag and snap by hand,
the DMM and generator have their own screens, and the FFT and math views run on
the phone from the frame that is already there. Version 1.52 makes the dashed
marker line the drag handle, keeps the FFT on a readable range around the peak
and adds a DMM key that switches the meter. The remaining points stay as
written below.

Version 1.53 gives RMS in place of V/div in the corner readout and keeps Vpp,
frequency and RMS of CH1 in the left corner. 1.54 adds three things outside
this list, because they change what a user can see at the bench: **persist**
(the last sweeps as fading lines), **average** (an exponential average over 4,
16 or 64 sweeps) and **history** (drag back through the last 80 frames).
The same version adds a **version check**: the app asks GitHub for the newest
release, shows one line in the strip and opens the release page from its card.

Version 1.55 turns every label of the phone app into English, makes MENU into
**SETTINGS** and gives that screen one block per subject. It ships five colour
themes - Night, Amber, Green, Ocean and Mono - with the look of 1.52 to 1.54 as
the default. A new setting is one more block in the same screen. Version 1.56
uses that room: a **BRIGHTNESS** block sets the fine grid and the centre X and
Y axis from 50% to 250% in steps of ten, so the screen suits the light of the
room. The setting works with every theme and stays after a restart.

## 1. Markers by hand

**Today.** MARKER only switches the lines on or off, and PLAATS guesses a pair
on two crossings of the trigger level. A drag on the plot moves the trace, so
there is no way to put A or B where you want them. On a noisy or non-periodic
signal the auto pair lands nowhere useful. This is the item that the user named
as broken.

**Change.** A and B are draggable. A drag on or near a line grabs that marker
over the whole height of the plot; a drag anywhere else still moves the trace.
The line snaps to a sample column and gives a short haptic tick. A and B stay
where the finger puts them while the frames run.

The marker row shows the time of A and B, `ΔT`, `1/ΔT`, and `V` at A, at B and
`ΔV` for CH1 and CH2. PLAATS keeps the auto pair as a starting point, and a
small `A`/`B` switch picks the line that the arrow keys nudge by one sample
when a finger is too coarse.

**Done when** A on one rising edge and B on the next give the same period as
the firmware readout, within one sample, on a live and on a frozen trace.

## 2. Capture, annotate, share

**Change.** A camera key freezes the frame and marks it `FREEZE`. From there:

- a PNG of the screen with grid, traces, settings and readouts, at twice the
  screen size;
- a CSV with time and both channels, one row per sample;
- the chalk layer on top of the picture when it was open.

The Android share sheet sends either file to chat or mail. A small gallery in
the app lists the captures, with open and delete. A capture keeps the frame it
was taken from, so a later frame does not change it.

**Why.** A result is shown or kept, not photographed with a second phone.

**Done when** a frozen trace with a note leaves the app as one PNG with the
same numbers as the screen, and the CSV opens in a spreadsheet with the right
time step.

## 3. New look and a layout that fits

**Change.** One layout that scales instead of a fixed portrait panel:

- phone portrait as now, but with a top bar that holds the name, the link
  lamp, the mode and the power key on one line;
- landscape and tablets put the screen on the left and the knobs and keys on
  the right, so a 10-inch tablet shows a bigger plot, not a stretched one;
- Material 3 type scale, spacing and motion, edge-to-edge with the right
  insets, and a settings sheet for app behaviour (keep alive, frame rate,
  capture folder);
- the scope screen stays black with the same colours. The chrome gets the new
  look, not the measurement.

**Why.** The app is a fixed portrait panel, and on a tablet it wastes half the
width. This is where "modernise and make it prettier" lands.

**Done when** the same build runs in portrait, in landscape and on a tablet
without a squeezed key or a hidden readout, and the system bars never cover a
control.

## 4. DMM and generator screens

**Change.** Read the mode from the welcome and the state. In DMM mode show one
large value with its unit, the mode, and hold and min/max when the meter has
them. In generator mode show waveform, frequency, amplitude, offset and the
output switch, with the same key style as the scope.

This needs new entries in the remote API: `mode` in the state, `dmm.read` and
`generator.set` in the hub, and the matching calls in `Protocol.kt`. The
desktop already models both, so the app can reuse those values.

**Why.** The meter is also a multimeter and a generator. The app is a dead end
in those modes today.

**Done when** a meter in DMM mode shows its reading on the phone within a
second, and a generator setting made on the phone shows on the meter.

## 5. Spectrum and math on the phone

**Change.** A second view of the same frame: FFT of CH1 or CH2, 256 to 2048
points, Hann, Hamming or rectangle window, linear or dB, with a peak readout.
Math traces CH1+CH2, CH1-CH2 and inverted CH1, drawn in the plot with their own
colour and V/div.

The FFT runs on the phone from the frame that already arrives. No extra meter
traffic and no firmware change.

**Why.** A spectrum is the second thing a user wants after the trace, and the
PC is not always on the bench.

**Done when** a 1 kHz sine shows its peak at 1 kHz within one bin on the
emulator (virtual meter) and on a real meter.

## 6. Presets and quick keys

**Change.** Save the whole setup (both channels, time base, trigger, chosen
channel) under a name, recall it in one tap, and overwrite or delete it with a
long press. Pin four keys to the first row, one of them AUTO for the chosen
channel only.

**Why.** The same measurement comes back every day, and a wrong key in a live
session costs time.

**Done when** a saved setup comes back byte for byte in the state, also after
an app restart.

## 7. Every measurement the meter sends

**Change.** The readout rows show every key that `meas` carries, not only Vpp,
RMS and frequency: mean, min, max, period, duty and rise and fall time when the
firmware has them. The user picks six, and a tap on a value makes it large.
Unknown values show a dash, never a zero.

**Why.** The data is already on the link; the app throws most of it away.

**Done when** every key in a live `meas` message is visible, and a missing key
shows a dash in both rows.

## 8. One smooth screen

**Change.** Read the frame in the draw phase only, keep grid and traces in one
Canvas, and stop rebuilding the text layout for every frame. Hold the last
frame when the link drops, with a `STALE` tag and its age. Cap the redraw at
the display rate.

**Why.** The app receives 40 frames per second, but Compose recomposes the
labels and the overlay on each frame. A scope must feel like glass.

**Done when** `adb shell dumpsys gfxinfo` shows no missed frames during a
10-minute live run, and a dropped link leaves the last trace on screen with a
STALE tag.

## 9. Monitor mode with an alarm

**Change.** An opt-in switch: keep the link open while the app is not visible,
with a foreground-service notification and a stop key. Set a limit on Vpp, RMS
or frequency of a channel; one notification when it is crossed, with the time
and the value. A timer (15, 30 or 60 minutes) ends the session by itself.

**Why.** This is the useful version of "keep running in the background": the
user asks for it, sees it in the notification bar, and it stops on its own.
It builds on the 1.50 background stop instead of undoing it.

**Done when** a live trace crosses the limit with the app closed and the phone
shows one notification within two seconds, and no second notification follows
until the value comes back under the limit.

## 10. Widget and Quick Settings tile

**Change.** A 2x1 home-screen widget with Vpp and frequency of CH1 and the link
state, and a Quick Settings tile for run and stop. The widget shows the last
value with its age when the app is not running.

**Why.** The two things a user does most (glance at the value, stop the trace)
should not need the app.

**Done when** the widget shows the same Vpp as the app within one second, and
the tile stops a running meter.

## Order of work

1. Markers by hand, one smooth screen, capture and share. These three make the
   app measure and share better without a protocol change.
2. New look, presets, every measurement. Small jobs that change how the app
   feels every day.
3. DMM and generator, then the spectrum. Both are new screens, and the first
   needs the remote API.
4. Monitor mode and the widget. These reach outside the app and come last.

## Not in this list

Accounts, cloud storage, a theme builder, firmware update, a browser of the
desktop screenshots, and a second app. The phone app stays one screen per job,
with no hidden behaviour.
