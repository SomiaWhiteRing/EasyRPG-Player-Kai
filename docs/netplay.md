# Game-owned netplay transport

For rooms with multiple players, see [Party commands for the stock editor](netplay-party.md).
The original two-seat interface below keeps its existing handshake and recording format.

Place the declaration in the project root next to RPG_RT.ldb.

```ini
[Netplay]
Enabled=1
```

Netplay-enabled projects default to running when focus is lost. An explicit
`Pause when focus lost` setting still takes precedence.

The game uses regular RPG Maker comment commands for room controls. Initialize
the availability variable to zero in a regular event command before querying
it so players that ignore these comments follow the offline event path.

## Game-owned session data

Vendor a release of `resources/netplay/session.js` in the game repository
(current SDK 2.1.0, session wire version 2). Load that copy before the project
adapter at startup. `KaiSession(adapter)` provides helpers for recording,
spectator input, terminal checks and rollback. Each adapter supplies a
stable `id`, `valid(initialState)`, `projected(start)`, `legacy(start)`,
`result(observed)` and `winner(result)`. Keep the transport independent of
character IDs, maps, menu layout, loadouts, versions and scoring rules.

- Before the live start, call `begin(initialState)`. Both seats must serialize
  the same JSON in the same order. The optional `start.session` string holds
  `{version:2, game, initialState}` in at most 4096 UTF-8 bytes. The enclosing
  recording remains v1. Seed, map and random state still belong to the engine.
- In the final simulation frame call `finish(result)` before `@netplay stop`.
  The frame owns the outcome through rollback. Its optional string is
  `{version:2, winner, result}` in at most 512 UTF-8 bytes. Winner 0 means a
  draw, 1 and 2 refer to the seats. `terminal[0]` remains the last frame.
- A new title can use `@netplay start ID SEED continue_rng BUFFER stall_exit finish_sync`
  and `@netplay stop` without score or loadout variables. To keep older builds
  playable, existing titles still supply their original start arguments and
  two result variables. Treat a missing extension as legacy data and reject
  conflicting projections. Only the decoded value `undefined` marks failure,
  so `false`, `0` and `null` are available when allowed by the adapter.
  With no positional projection, both peers must opt into game-defined results.
  Compare those results with `matches(data, {frame, result})`. With a legacy
  projection, both peers confirm the same two scores, higher wins, equal draws,
  and the result array is the two scores. Keep the input repair payload separate
  from the result. The WebSocket finish message limit is 2048 bytes including
  its prefix and JSON escaping. The host relays a bounded envelope and never
  evaluates game scripts. The same adapter handles live viewing and replays.
- For mutable simulation data, initialize `save(value)` before frame zero of
  each live, viewer or replay run. `load()` reads a fresh JSON value. The
  underlying `rm2k3.netplayState([text])` stores at most 65536 UTF-8 bytes,
  including in worker seek checkpoints. On older engines use RPG variables
  and strings. UI, networking and the rest of the JavaScript heap are outside
  rollback. No additional game logic runs during snapshot capture or restore.

## Room commands

- `@netplay available V`\
  Set variable V to 1 when the Web host supplies a relay, or 0 otherwise. Append
  `local` to opt the same event into Windows LAN support.
- `@netplay open V`\
  Open the room numbered by V. Valid room numbers range from 1 to 999999.
- `@netplay create V`\
  Open a new room numbered by V. An occupied room is rejected.
- `@netplay join V [T]`\
  Join an existing room numbered by V, optionally using the password in Maniac
  string T. Admission is checked before occupying a seat.
- `@netplay rooms T`\
  Read the latest room directory into Maniac string T. Each row has a numeric
  `id`, a `players` array with `name` and `avatar` fields, and an optional
  `locked` flag.
- `@netplay room_settings T`\
  Read the latest private room settings into Maniac string T. The password
  settings are `{enabled, code}`. An empty string clears the settings when
  leaving.
- `@netplay password V T`\
  Ask the room service to set password enforcement from V and use the password
  in Maniac string T. Only the current host can change it. Wait for the room
  settings snapshot before updating the display.
- `@netplay identity T`\
  Read the local directory profile as a JSON object with `name` and `avatar`
  fields.
- `@netplay online V`\
  Read the current number of directory sessions, or -1 if unavailable. The room
  list request opens the directory subscription.
- `@netplay stop_directory`\
  Stop receiving directory updates when leaving the online menu.
- `@netplay fade_transfer OUT IN [DELAY]`\
  Set the fade durations and an optional black-screen delay before the next
  map's fade-in, in frames. A screen already erased starts with the delay and
  reveal.
- `@netplay state V`\
  Read the connection state into V. Values are 0 idle, 1 connecting, 2 waiting,
  3 first seat paired, 4 second seat paired, and -1 disconnected.
- `@netplay join_result V`\
  Read the last join failure. Values are 0 unspecified, 1 room full, 2 room
  closed, 3 transport unavailable, 4 password required, and 5 incorrect
  password.
- `@netplay seat V`\
  Read the local seat as 1 or 2 when paired, or 0 outside a pair.
- `@netplay send V`\
  Send V to the other seat when paired.
- `@netplay receive V R`\
  Consume one message and set V to its value and R to 1. When the inbox is
  empty, set only R to 0.
- `@netplay close`\
  Leave the current room and discard pending messages.

V and R are database variable IDs. Values travel in order as signed 32-bit
integers. The game chooses its own value ranges within its variable limits.
The remaining seat returns to waiting when its peer leaves. A room closes
when its last seat leaves. A room service can keep a join pending while it
compares
transports. The Player measures each path and adopts the confirmed selection
before it reports a paired state.

## Game-owned presentation

With netplay enabled, a Maniac JavaScript event can register
`rm2k3.setNetplayOverlay(draw)`. The callback receives the canvas, its width,
its height, and the current monotonic time in milliseconds. Pass null when
leaving the online flow. Keep event and simulation updates in event commands.
The overlay normally draws below native windows, so the RPG Maker number-input
event can appear over a room menu. `rm2k3.setNetplayOverlay(draw, true)` draws
in
two passes. The callback receives a fifth argument of `false` before native
windows and `true` after them. A result screen can restore its arena snapshot in
the first pass and draw its dimming and result panel in the second pass.

Before that event, `rm2k3.setNextNumberInput(value)` optionally supplies its
initial
number. The value is captured by the next native number-input event, clamped to
its digit count, and consumed once. Other number-input events still start at
zero.
This scripting API is also available without netplay enabled.

### Canvas methods

- `fill(x, y, width, height, rgba)`\
  Blend a rectangle using a packed `0xRRGGBBAA` color.
- `textWidth(value)`\
  Measure the default font in pixels.
- `text(value, x, y, rgba, scale)`\
  Draw with the default font at scale 1 or 2.
- `picture(file, sx, sy, sw, sh, x, y, w, h, opacity, flip)`\
  Draw a project picture using a source rectangle and a destination rectangle.
  Use zero source dimensions for the whole image and 1 to flip horizontally.
- `capture()` and `restore()`\
  Save the current frame for reuse as the overlay backdrop.
- `avatar(path, x, y, w, h)`\
  Draw an avatar supplied by the Web room directory once it has loaded.
- `peerLatency(probe, reset)`\
  Read the latest peer round-trip time in milliseconds. Pass true to probe or
  reset. A missing sample returns -1.

`rm2k3.netplayTime()` reads the same monotonic clock during event processing.
`rm2k3.netplayButtons(repeat)` returns input edges or, when passed true, the
engine's repeated buttons. Down, left, right, up, decision, cancel, and shift
use bits 1 through 7. An Escape edge uses bit 8 and the digit buttons use bits
10 through 19. `rm2k3.netplayFade(frames, show)` starts a fade with an explicit
duration. Omit both arguments to read its state as 0 visible, 1 transitioning,
or 2 erased.

The input timeline predicts missing remote frames by holding the latest known
buttons. The confirmed one-frame event signal (bit 7) is never repeated by
prediction. Actual inputs and confirmation-required replay retain their original
meaning. INP1 sends each new input immediately, carrying an acknowledgement
of the contiguous remote prefix. Copies on different paths share one pending
ACK. If no outgoing packet carries it within 20 ms, the client sends a separate
ACK, including when the remote retries a lost final acknowledgement.

When both clients advertise `routeInputAssist=1`, a compatible automatic
relay can keep a connected direct path for redundant input while retaining
WebSocket control. Three delivery gaps of at least 100 ms within five seconds
of the first gap request an independent TURN association on UDP 443. Only
the direction toward the reporting client stripes input histories across
the two available TURN associations. WebSocket still carries every packet.
No extra path gates the start or the result. The original peer probe remains
unchanged. Diagnostics separately report the ACK time for the newest
acknowledged input, first-arrival frame counts, delivery gaps and host-to-worker
RTC handoff time.

The Web player also drains browser events between live simulation ticks when
a catch-up batch has already consumed two frame periods. This does not wait
for a new display refresh, skip a simulation step, or force another draw.
Offline input streams keep their normal playback schedule.

The first local button change in a batch marks its actual queued frame.
When projection reaches that frame and one game tick of wall time has
already elapsed, the player can finish the batch with a normal draw.
The next callback keeps the remaining time. Holding the same direction
or sending the confirmation-only event bit does not trigger extra draws.

For a new remote history, compare the acknowledgement with the newest input
in that packet. A positive difference is a lower bound on how far we are
ahead, measured in input frames, without subtracting clocks on different
machines. The leading player reduces its clock rate by 1% per frame above
two, capped at 6%. A sample older than 250 ms does not affect the clock.
This changes when the next local tick runs, never the frame numbers or the
result. The diagnostic field `inputPeerBuffered` reports the sampled difference.

During a live Web simulation, a returning Maniac common event can leave its
command list with the match for the next invocation. This avoids copying
every command's parameters on each game tick. Only the list is reusable.
Call frames, arguments, variables, waits and rollback snapshots stay separate.
A recursive call with no spare list takes a fresh copy from the database.
The lists are released with the match. Offline playback does not use them.

## Synchronized map events

Both games enter the same match map, finish setup, and run
`@netplay start ID SEED`. The two database variables hold a fresh positive
match number and the same random seed. The player begins frame zero after
both seats announce the match.

`@netplay seed V` seeds the game RNG before entering the synchronized map.
Run `@netplay prepare MAP FADE [SEED]` before a map transfer to use the
synchronized
map's update path during its local opening sequence. MAP is the destination
map variable. The optional positive FADE duration reveals the map after its
first update. Otherwise the project controls the reveal. The opening's
tracked pictures remain visible while the first confirmed frames collect.
An optional SEED variable applies on the destination map before the first
opening update.
After `prepare`, `@netplay track` can set live picture transforms on the
destination map. These transforms carry into `start`; confirmed capture
begins when the game registers its tracks in synchronized simulation.
When both seats run the same seeded setup, `@netplay start ID SEED continue_rng`
continues the random sequence produced by that setup. The two-argument start
seeds the RNG at frame zero.

An optional variable after the RNG mode sets the confirmed presentation
buffer in frames. For example, `@netplay start ID SEED continue_rng BUFFER`
lets a game choose how many confirmed frames to collect before playback
starts or resumes. The default is one frame.

### Synchronized commands

- `@netplay active V`\
  Set V to 1 during synchronized simulation and 0 in regular play.
- `@netplay input A B`\
  Read the input bitmasks for seats A and B into the two variables, in the same
  order on either machine. Left, right, up, down, decision, cancel, and shift
  use bits 0 through 6. A confirmed event signal uses bit 7.
- `@netplay frame V`\
  Read the zero-based simulation frame.
- `@netplay known V`\
  Read whether both inputs and their history are known. A call on a predicted
  frame requests replay once the inputs arrive, even when the prediction
  matches.
- `@netplay signal V`\
  If V is nonzero, put a one-frame pulse in the local seat's next outgoing input
  after this frame is confirmed.
- `@netplay present V`\
  Display the resource or baked text picture whose ID is stored in V from the
  confirmed frame stream. The setting belongs to the picture slot.
- `@netplay live V`\
  Restore immediate drawing for the picture slot whose ID is stored in V.
- `@netplay birth V`\
  Start a new presentation lifetime for the picture slot whose ID is stored in
  V.
- `@netplay retire V`\
  Hide the current lifetime of picture V from the immediate view when this frame
  is presented. A later birth in the same slot can draw immediately.
- `@netplay track A B FLAGS [X [Y [U [V]]]]`\
  Set the view of an inclusive picture slot range stored in A and B. Add 1 for
  confirmed drawing or 8 to use the confirmed picture only when the immediate
  picture is invisible. Add 16 to capture confirmed poses while drawing
  immediately so later switches can use the already buffered poses. Add 32 to
  retain the view with the captured pose across slot reuse. Add 64 to also
  retain the view and use a confirmed birth only when no immediate picture is
  visible and that birth has not already been previewed. Add 2 for horizontal
  reflection or 4 to reflect the position only. X and Y give offsets before
  reflection. U and V add offsets when using the fallback.
- `@netplay sample V COUNT`\
  Attach a range of variables to the current frame for presentation.
- `@netplay motion V`\
  Mark this frame as part of a run of interchangeable poses. Zero or an omitted
  command protects the frame. Equal nonzero values allow confirmed poses to be
  coalesced. Only group 1 also allows a position preview of up to two frames.
- `@netplay shown V D COUNT`\
  Copy the most recently presented samples starting at V into variables starting
  at D. Missing samples read as zero.
- `@netplay upcoming V D R U`\
  Find the first queued confirmed frame where sample V is nonzero. Write its
  playback distance to D and sample R from that frame to U. Both outputs are
  zero when no frame matches.
- `@netplay drawn P X Y`\
  Read the last drawn coordinates of the picture slot stored in P, after offsets
  and before reflection. Missing coordinates read as zero.
- `@netplay stop`\
  End the synchronized map after this frame is confirmed. The next map tick
  resumes regular event processing at the confirmed state.

Parallel map and common events advance on the synchronized clock. Use the
synchronized input variables for rules. Fast-forward is suspended during
a synchronized match. The snapshot covers map events,
switches, variables, strings, self variables, seeded randomness, both mutable
tile layers, weather particles, registered script state and resource pictures. Transitions,
foreground events, interactive messages, save I/O, and mutable images belong
outside the synchronized map. Play BGM, fade BGM and play sound event commands
are published once from confirmed frames in simulation order. A picture can
be tracked before it appears. Reserve the immediate track for effects whose
speculative positions and lifetimes the game can safely expose.
Use displayed samples and coordinates only for presentation decisions.

Motion groups apply to live matches. Protect attack startup, changes of
direction that matter for dodging, contact and other timing cues. The player
keeps sounds, signals, explicit picture births and retirements, results and
stops in order. It can pass over an intermediate pose only within a group,
when its following pose uses the same visible slots, lifetimes and resources.
The catch-up rate decreases as the queue approaches its recent jitter margin.
If confirmed playback runs short, a preview borrows only coordinates from
the current branch for existing pictures without a game projection. It does
not change the confirmed samples or publish effects. Local input playback
and replay seeking continue to consume every frame supplied by the driver.

When a live client has been fully confirmed with the next remote input in
hand for 24 consecutive ticks, it may recover one logical tick on a light
draw. The current and following presentation groups must match and be
nonzero. Each tick still samples, sends and simulates its own input. This
adjustment never runs during replay or when another catch-up tick already
ran on the same draw.

Web clients request diagnostics with `diagnostics=1`. A compatible room service
replies with `room:diagnostics:1` and accepts bounded JSON messages prefixed by
`room:diagnostic:`. Actual input waits lasting at least 100 ms produce start
and end events. Shorter waits contribute to the per-match counters. Five-second
samples include simulation, confirmation, replay and received-input frames,
unacknowledged inputs, repeated frame transmissions, channel queues, visibility,
pause state and host/worker scheduling gaps. Match IDs, per-client sequence
numbers and monotonic durations correlate both seats. Client wall-clock times
remain subject to device clock differences. The client retains up to 32 pending
events during control reconnection and reports the number discarded.

Clients advertise automatic-route ICE diagnostics with `routeIceDiagnostics=1`.
The room service enables snapshots by setting `diagnostics` on its `start`
message. Each RTC candidate reports at 2 and 6 seconds,
on selection, and before failure/disposal. Snapshots retain candidate IP
addresses,
ports, related addresses, IPv6 scope, STUN server/error summaries, timed
milestones,
candidate-pair checks and both data-channel states. Full SDP and TURN
credentials
are excluded. Snapshots are scoped by the selection round and path; discarded
candidates can finish reporting after another path is committed. Collection is
bounded to 250 ms at disposal and does not hold up selection or gameplay. The
worker retains the reporting port for up to 500 ms. A closed control connection
can prevent delivery; an absent final snapshot is not proof of an ICE failure.

Diagnostic snapshots also carry a per-peer `connectionId`, snapshot `sequence`,
stable candidate-pair numbers and counter deltas for increasing statistics
timestamps. State changes are coalesced over 100 ms and emit at most twelve
`state` snapshots per connection; final/failure snapshots retain their existing
bounded cleanup. STUN/TURN endpoint summaries include the scheme, host, port and
transport when the browser provides the source URL, including Hong Kong IPv4
and IPv6 literals. Configured servers are listed separately from observed
candidate sources; credentials and full SDP are not included.

Before closing an available control socket, the worker sends a diagnostic
`room:leaving:REASON:ROUND` marker. Local leave, replacement and transport end
have distinct reasons. This adds no acknowledgement or wait to room departure;
an unavailable control socket cannot deliver the marker. Candidate disposal
also records selection/replacement/peer-departure reasons where its final
snapshot can still be delivered. Absence of a marker is not proof of a network
failure. Room services derive observed connection stages, not NAT or carrier
fault diagnoses, from the filtered snapshots.

During a synchronized map tick, `rm2k3.netplayContinuePicture(id)` captures
the slot's final pose for an immediate drawing when the native picture is
absent. `netplayContinuePicture(id, x, y, angle)` updates its position and
rotation, and `netplayContinuePicture(id, null)` removes it. The copy follows
rollback snapshots and stops drawing when its birth is retired on the
confirmed presentation timeline or replaced by a newer picture.

`rm2k3.setNetplayProjection(callback)` runs a drawing-only callback after
prediction and replay, once per synchronized map tick. It receives the
zero-based seat and whether the match is stopping. The callback can read
`netplaySample(variable, shown)`, `netplayUpcoming(variable, related)` and
`netplayPosition(picture, source)`. Position sources 0, 1 and 2 read the
immediate, confirmed and last drawn coordinates respectively.
`netplayProject(first, last, source, x, y, shownX, shownY)` selects a drawing
source for an already tracked slot range and adds offsets. Source 0 keeps
the track's current policy, 1 selects immediate drawing and 2 selects
confirmed drawing. The last two arguments are optional extra offsets for
the confirmed drawing. These overrides do not change simulation or capture.


## Live spectators (Web)

Projects opt in with `rm2k3.netplayWatch?.({op: 'enable'})` when entering
the directory. The game can offer a spectator seat for rooms advertising a
`watch` instance. Use the existing admission path to play. Use
`{op: 'join', id, instance, code}` to watch, `{op: 'exit'}` to stop watching,
and the regular Join command to take an empty seat while watching. Playing
members submit `{op: 'setup', stage, format, ready}` in the waiting room and
can request `{op: 'bench'}` while unprepared. The relay confirms the roster
before character selection. Legacy pairs keep their original readiness
messages.

Poll `rm2k3.netplayWatch()` for changes. An update contains `room` (null
outside the room, seat 0 for an observer, 1 or 2 for players), an optional
`rejected` reason and an optional `stream`. A stream identifies the match,
provides `start` and `players` once, appends packed `frames` in original seat
order, and ends with an agreed `terminal` or an `aborted` flag. A temporary
absence of frames is not a terminal. Release a consumed stream with
`{op: 'played', match}`. Directory input delivery, reconnect and a slow
observer's send queue are independent of the seat transport. No spectator
can acknowledge or repair a player's inputs.

Use `prepare_local`, `start_local` and the replay frame driver. Set
`live: true` for forward-only playback. Return an empty batch to wait,
`silent: true` with a bounded batch to catch up, or `close: true` with a
map transfer to return. The next callback's frame index is authoritative
because the engine may stop a batch early. Live catch-up omits rewind
checkpoints and intermediate picture presentation. Ordinary replay seeks
and the video export worker keep their original paths.

## Windows LAN and game files

Windows discovers rooms over IPv4 UDP port 39219 and joins with a TCP
connection on a port selected by the host. A room is listed for projects with
the same compatibility version. The game sets that version and the local
display profile before it opens the directory.

For extracted games, Maniac JavaScript can use the following interfaces.

### File and replay APIs

- `rm2k3.netplayFiles.read(path, binary = false)`\
  Returns a UTF-8 string or, with `binary`, an ArrayBuffer. Returns undefined
  when the file cannot be read.
- `rm2k3.netplayFiles.write(path, data)`\
  Writes a UTF-8 string or an ArrayBuffer and returns success. Creates parent
  directories when needed.
- `rm2k3.netplayFiles.list(path)`\
  Returns the filenames of regular files in the directory, or an empty array.
- `rm2k3.setNetplayProfile(version, name, avatar)`\
  Sets the game's compatibility version and the local display profile. Pass
  `default` or a hex-encoded PNG up to 256 by 256 pixels and 64 KiB.
- `rm2k3.takeNetplayReplay()`\
  Returns a completed match as JSON once both peers agree on the terminal frame
  and score. Returns undefined when there is no completed match to take.

File paths are relative to `Netplay/` under the game directory and use
forward slashes. Each file may be up to 8 MiB. Games choose how to name and
store player files and completed replays. For playback, the same
`rm2k3.setInputFrameDriver`, `@netplay prepare_local` and
`@netplay start_local` interface is available on Windows.
