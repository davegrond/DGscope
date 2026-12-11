# Plan: MCP server and Android remote access for DGscope

Status: approved 2026-12-09. Phases 0, 1 and 2 are implemented, and the web
client of phase 3 is served from the app, and `android/` holds the first
native app. `raw_scpi` is the only MCP item still open.

Goal: the meter stays on USB and DGscope stays the only program that talks
to it. DGscope then becomes a server with two front doors:

1. **MCP** — an AI client on the same PC (Claude Desktop, Cursor, VS Code,
   Codex, an agent framework) reads the scope and drives it with tools.
2. **Remote API** — an Android app on the same network logs in, sees the
   live traces and uses the main controls.

Both doors use one shared layer. A tool call from the AI and a slider move
from the phone take the same path.

## 1. What the tree already gives us

| Piece | Fact from the code | Use for this plan |
| --- | --- | --- |
| `ScpiClient` | Own worker thread. UI lane and pump lane. SCPI sets use coalesce keys, 1.5 s reply timeout, resync after a lost reply, pipeline depth 8. | All remote writes go through its UI lane. Nothing new talks to the port. |
| `FramePump` | One SNAP cycle in flight: `WAV:SNAP`, `WAV:SEQ?`, `WAV:PRE?`, `WAV:DATA?` per shown channel; state poll round-robin; `WAV:MEAS?` readouts; whole-record fetch while stopped. ~30 f/s cap. | Remote clients read the frames the pump already makes. No extra meter traffic. |
| `DeviceState` / `DeviceCaps` | Full model of channels, trigger, telemetry; `SYST:CAP?` capability probe. | Ready-made state snapshot for MCP and the phone. |
| `VirtualMeter` | The app runs without hardware on port `virtual` (`ScpiClient::openVirtual`). | Server and app development and tests need no meter. |
| Qt | Static Qt 6.12.1 in `/e/msys64/ucrt64/qt6-static` already contains `libQt6HttpServer.a` and `libQt6WebSockets.a` (with `.prl` files). | `QHttpServer` + `QWebSocketServer` are available. Makefile gets two more modules. |
| `QSettings` | Org `zoyi`, app `zt703s`. | Token, port, LAN toggle and client list. |
| `appshot` | Runs `MainWindow` offscreen and writes a PNG. | Same path for the MCP screenshot tool. |
| Device | `SYST:REM 1` remote lock exists; the app only reads `SYST:REM?` today. | Optional later: let a remote client lock the meter keys. Off by default. |
| Network | The app has no inbound network code today; only HTTPS clients for updates. | Nothing to keep compatible. |

## 2. Architecture

```
 Android (Kotlin)                AI client (MCP)
        |  WebSocket  /api/v1/ws        |  HTTP POST /mcp
        +---------------+  +-------------+
                        |  |
              RemoteServer  (main thread, QHttpServer + QWebSocketServer)
                        |
                    RemoteHub   (core/, no UI: ops, state JSON, frame encoding,
                        |        control lease, rate limits, client registry)
             queued signals / invokeMethod
                        |
          FramePump + ScpiClient (worker thread)
                        |
                  USB CDC  ZT703S / ZT706S
```

Rules:

- **One source of frames.** Remote clients never send `WAV:DATA?`. The hub
  copies `WaveFrame` from `FramePump::frame` and decimates it per client.
- **Newest writer wins.** `RemoteHub` holds a control lease: the last writer
  owns it for 3 s after its last write. Another client's write takes it over
  at once, so the AI and the phone can take turns without a lock. Clients
  that do not write keep reading frames and state. A client over 20 writes/s
  gets `rate_limited`.
- **Queue politeness.** Remote writes go out as UI-lane sets with a coalesce
  key per control (`remote/ch1/vdiv`, ...), at most 20 sets/s. The frame
  cycle keeps its place; a slider drag collapses to the newest value.
- **No memory growth.** Each client holds only the latest frame. A slow
  client loses frames, it never builds a backlog.
- **The server is part of the app.** Cancel, reconnect and theme logic stay
  in one process. Closing the app closes the server; say so in the UI.

New files (all plain Qt, no new libraries):

| File | Role |
| --- | --- |
| `core/remotehub.h/.cpp` | Ops, state snapshot, frame encoding, lease, client registry. UI-free, testable. |
| `core/remoteserver.h/.cpp` | `QHttpServer` routes: `/mcp`, `/api/v1/ws`, `/api/v1/info`, `/api/v1/screenshot.png`, static phone page. |
| `core/mcpserver.h/.cpp` | JSON-RPC 2.0 dispatch, tool and resource tables. Uses `RemoteHub`. |
| `ui/serverpage.*` (or a pane in the system page) | On/off, port, LAN toggle, pairing code, clients, regenerate token. |
| `tools/remote-smoke.py` | Scripted MCP + WebSocket checks against the virtual meter. |

Makefile: add `-DQT_HTTPSERVER_LIB -DQT_WEBSOCKETS_LIB`, the two include
dirs, and `Qt6HttpServer.prl` + `Qt6WebSockets.prl` to `PRL_LIBS`. Check the
first build early: `Qt6HttpServer.prl` also pulls `-lssl -lcrypto`.

## 3. MCP surface

Transport: Streamable HTTP, revision **2026-07-28** (current at the time of
writing). One endpoint, `POST http://127.0.0.1:8731/mcp`. Every request is a
JSON-RPC 2.0 message; the reply is a single JSON object. That revision dropped
the GET stream and protocol-level sessions, so the server stays stateless and
the lease is time-based.

Handshake: answer `initialize` with `protocolVersion` `2026-07-28` (echo the
client's version if it is one we know), `capabilities` with `tools` and
`resources`, and server info `DGscope <version>`. Then `notifications/initialized`,
`ping`, `tools/list`, `tools/call`, `resources/list`, `resources/templates/list`,
`resources/read`. Unknown methods and arguments return JSON-RPC errors, never
a crash.

Tools for the first version (each one maps to a `RemoteHub` op):

| Tool | Arguments | Returns |
| --- | --- | --- |
| `device_status` | – | model, firmware, mode, running/stopped, link state, sample rate, memory depth |
| `get_settings` | – | per channel: display, V/div, offset, coupling, probe; trigger: source, slope, level, sweep, noise reject; timebase s/div |
| `capture_waveform` | `channel` (1/2), `points` (default 600, max 2000) | `t0`, `dt`, `vdiv`, `offset`, `peak` (min/max pairs in V or a plain trace), sample count |
| `get_measurements` | `channel` (optional) | Vpp, Vrms, mean, min, max, frequency, period, duty, from `WAV:MEAS?` when the firmware has it |
| `screenshot` | `full` (default false) | PNG image content block (window grab or scope view) |
| `set_channel` | `channel`, `vdiv?`, `offset?`, `coupling?`, `display?` | applied values as read back |
| `set_timebase` | `s_div` | applied value; refuses values off the 1-2-5 ladder |
| `set_trigger` | `source?`, `slope?`, `level?`, `sweep?`, `nrej?` | applied values |
| `run_control` | `action`: `run`, `stop`, `single`, `autoscale`, `center` | new state |
| `generator_set` | waveform, frequency, amplitude, offset, `output` | applied values (only when the meter is in GEN mode) |
| `dmm_read` | – | value, unit, mode (only when the meter is in DMM mode) |
| `raw_scpi` | `command` | answer; writes only when "allow writes" is on, read-only queries always |

Resources (read without a tool call, so an agent can poll cheaply):

- `dgscope://status` — the `device_status` JSON.
- `dgscope://settings` — the `get_settings` JSON.
- `dgscope://waveform/1`, `dgscope://waveform/2` — last decimated frame.
- `dgscope://screenshot.png` — PNG of the scope view.

Rules that keep tool output small: 600 points by default, cap 2000; no
resource is larger than ~64 kB; the screenshot is the only image and only
when asked for. Captures while the scope is stopped come from the deep record
the pump already holds, so they do not disturb the acquisition.

`raw_scpi` is the escape hatch for the AI and the reason the tool list can
stay short. It uses `FramePump::request()` with a tag and a 1.5 s timeout, and
it is rate-limited to 5/s. Only `?` queries are allowed unless the user turns
on writes in the server page.

## 4. Remote API for Android

Same server, second endpoint. Control is JSON; live frames are JSON in v1
with a fixed column count:

- `POST /api/v1/pair` `{code}` → `{token, device:{model, fw, app}}`.
  Pairing code is six digits, shown in the app, valid 2 minutes.
- `GET /api/v1/info` → device and app info (no token needed, for discovery).
- `GET /api/v1/screenshot.png` → PNG (token needed).
- `WS /api/v1/ws` with `Authorization: Bearer <token>` →
  - client `hello {client, proto:1}` → server `welcome {device, caps, settings, streams}`
  - client `sub {streams:["frame","meas","state"], fps:10, columns:400}`
  - server `state {…}` on change, `meas {ch, values}` at 4 Hz,
    `frame {seq, t0, dt, ch:[{vdiv, offs, cols}], min:[…], max:[…]}` at the
    requested fps
  - client `cmd {id, op, args}` → server `ack {id, ok}` or `{id, error:{code, message}}`
  - server `error {code}` then close on a bad token
- Ops in v1: `channel.set`, `timebase.set`, `trigger.set`, `run`, `stop`,
  `single`, `autoscale`, `center`, `measure.get`, `state.get`, `lease.take`.
- Limits: 4 clients, 20 cmds/s per client, 40 fps max, 10 fps default, 400 columns
  default (≈8 kB per frame, ≈80 kB/s — fine on Wi-Fi).

Android app (Kotlin, minSdk 26, Jetpack Compose, OkHttp WebSocket, Canvas
plot). Screens:

1. **Connect** — saved PCs, pairing code, "same Wi-Fi" hint.
2. **Scope** — two traces with grid, trigger marker, time/div and V/div
   labels, the firmware readouts (Vpp, Vrms, freq, period, duty) under the
   plot, live/stopped chip.
3. **Controls** — run/stop/single/autoscale, V/div and offset per channel
   (stepper, not free slider), timebase, trigger level/source/slope/sweep.
4. **Meter** — read-only DMM value when the meter is in DMM mode.

Explicitly out of scope for v1: FFT, Bode, decoder, generator editing,
firmware update, screenshot browser, recording, theme editor, settings that
change the device mode. Keep one page per job and no hidden behaviour.

A 30 fps plot of 2 × 400 min/max columns is light work. Buffer the newest
frame, draw on a `Choreographer` tick, and never parse JSON on the UI thread.

## 5. Security

- Server is **off by default**. On: a Server pane shows the URL, the
  connection count and the pairing code.
- MCP binds to `127.0.0.1` only, unless the user turns on LAN access. Origin
  and Host headers are checked (DNS-rebinding guard). No token on loopback;
  token required when bound to LAN.
- Android uses pairing code → bearer token (32 random bytes, `QSettings`,
  regenerate button). Token is checked before the WebSocket upgrade and on
  every REST call. Listing connected clients with IP and a disconnect button.
- Plain HTTP/WS in v1 on the local network. Say this in the UI: not for
  public or guest networks. TLS is a later phase (self-signed certificate
  with pinning on Android, or a WireGuard/Tailscale tunnel — the tunnel is
  the cheaper option).
- The device-side `SYST:REM` lock stays off by default; it confuses a user
  who walks up to the meter.
- Every remote write is logged in the existing SCPI console lane with a
  `remote:` prefix, so a session can be replayed from the log.

## 6. Phases

Estimates for one developer, part-time; each phase ends with something that
can be shown.

**Phase 0 — foundation (done 2026-12-09).** Makefile modules (HttpServer,
WebSockets); `core/remotehub.*` with op table, state JSON, min/max frame
encoding, lease, rate limits; `checkRemoteHub` in the regression test on the
virtual meter (set V/div → the state model changes; frame encoding → fixed
column count; lease → the newest writer takes over; a write burst hits the
per-second limit). No network yet.

**Phase 1 — MCP (done 2026-12-09).** `core/mcpserver.*` (initialize, ping,
tools/list, tools/call, resources, JSON-RPC error paths) and
`core/remoteserver.*` (`POST /mcp` on 127.0.0.1:8731, Host guard, 1 MiB body
cap, 202 for notifications, `MCP-Protocol-Version` reply header). Tools:
`device_status`, `get_settings`, `capture_waveform`, `get_measurements`,
`screenshot`, `set_channel`, `set_timebase`, `set_trigger`, `run_control`;
control results carry the lease owner. Resources: status, settings,
waveform/1, waveform/2, screenshot.png. The screenshot is a cache the UI
thread refreshes once a second while the server is on, so a tool call never
waits on a window grab. `checkMcpServer` drives all of it over a real socket
against the virtual meter; the Claude Desktop config is in the README.
Still open: `raw_scpi` (it needs an asynchronous reply path).

**Phase 2 — remote API and pairing (done 2026-12-09).** `POST /api/v1/pair`
(six-digit code, two-minute life, one use), `GET /api/v1/info`,
`GET /api/v1/screenshot.png`, `WS /api/v1/ws` with hello/sub/cmd, welcome,
state, meas and frame at the requested fps and columns. Tokens are 32 random
bytes in QSettings; a LAN bind requires the bearer token on REST and on the
upgrade, and a loopback bind does not. `checkPhoneApi` pairs, reads the page,
fetches the screenshot and streams frames over a real WebSocket. The Server
page (Systeem → Server) has the switch, port, LAN toggle, pairing code, token
button and the client list.

**Phase 3 — phone client (web page done 2026-12-09; native app started
2026-12-09).** The served page at `/` (ui/phone.html) pairs, plots both
channels, shows the readouts and drives run/stop/single/autoscale/center,
V/div and the timebase, and reconnects with a saved token. That page covers
the v1 goal in any phone browser. `android/` holds the first native
Kotlin/Compose app: connect with address and code, the plot with its readouts,
and the control screen; the protocol code follows the served page. It builds
(`gradle assembleDebug`, debug APK) and ran on an Android 36 emulator against
`make mcp-stand`. The tag workflow now builds a signed release APK and puts it
in the same GitHub release as the Windows executable. Next: the DMM page, a
reconnect with backoff, and a pass on a real phone.

**Phase 4 — hardening and docs (partly done).** Rate limits (20 writes/s,
4 clients, 10 fps default, 2000 columns), the lease in every write result,
a README section with the MCP config and the pairing steps, and updated
tests. Open: a load pass with two phones plus the desktop view, a real-meter
pass, screenshots of the Server page and the phone page, and the release
note. TLS stays out of v1; the README carries the trusted-network warning.

First useful demo after Phase 1 (about a week): an AI client reads the screen
and changes V/div. Phone demo after Phase 2 with the HTML page; native app
after Phase 3.

## 7. Test plan

- No hardware needed for most of it: the virtual meter answers the same SCPI.
- `make test` additions: hub ops, frame encoding, lease, token check, JSON-RPC
  error paths (bad method, bad params, missing token, oversize request).
- `tools/remote-smoke.py`: start the app with the server on, then
  `initialize`, `tools/list`, `tools/call` capture, `/api/v1/pair`, open a WS,
  subscribe, read 5 frames, send `channel.set` and check the state event.
- Manual: MCP Inspector, one AI client, phone browser page, then the Android
  app. One real-meter pass: V/div change, trigger level, screenshot, 10 min
  live stream with no frame drop in the desktop view.
- Load: 2 clients at 10 fps + desktop view. Expect the desktop frame rate to
  stay within 10% of the current rate; if not, the JSON encode is the cost and
  the frame goes binary.

## 8. Risks and limits

| Risk | Mitigation |
| --- | --- |
| Two writers fight over the scope | Newest writer takes the lease; the other client stays read-only and streams on. |
| Serial link is already the bottleneck | Remote clients reuse pump frames; no extra `WAV:DATA?`; rate caps. |
| Static Qt link fails on new modules | Add HttpServer/WebSockets in Phase 0 and build at once; fall back to a hand-written HTTP/WS server on `QTcpServer` only if the link cannot be fixed. |
| MCP revision moves again | Pin to `2026-07-28`, negotiate, keep the transport thin. |
| Plain HTTP on Wi-Fi | Off by default, token, warning text, tunnel advice; TLS later. |
| Phone UI shows stale data after a drop | Sequence numbers, "live/stopped/stale" chip, reconnect with backoff. |
| Tool output too large for an agent | Default 600 points, hard cap 2000, one image tool. |
| AI changes state the user did not expect | Writes logged, lease chip in the desktop status bar, one-key "stop remote control". |

## 9. Decisions needed

Decided 2026-12-09:

1. **MCP reach**: loopback only in v1 (`127.0.0.1`), never LAN by default.
2. **Who wins**: newest writer wins; the lease moves to the latest client and
   the rest stay read-only.
3. **Android first form**: the served phone web page comes first (Phase 2),
   the native Kotlin app after.
4. **TLS in v1?** No. Plain LAN traffic, a clear warning and tunnel advice;
   TLS is a later phase.

## Update 1.28: the token and the pairing code are gone

The plan below still describes the bearer token and the six-digit pairing code.
Both were removed in 1.28: the server has no password at all, because the data
is not secret and the code only got in the way of measuring. `/api/v1/pair`,
`RemoteAuth` and the token checks no longer exist. A LAN bind accepts any
client that can reach the port, and LAN access stays off by default. The phone
scans a QR code (`dgscope://connect?host=<ip>&port=<port>`) from the server
dialog, or you type the address by hand.
