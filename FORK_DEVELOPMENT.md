# Skyrim Together Reborn — fork development foundation (0.1.0)

This is an unofficial development branch of TiltedEvolution. The upstream project name, GPL-3.0-or-later license, credits and original build/versioning remain unchanged. Fork milestone numbers are planning labels, not game runtime versions or network protocol IDs.

## Baseline

- Upstream branch snapshot: `dev`, commit `13ff0b5a934bf3016c8c898d9a019aa04e5c1fb0`.
- Fork development branch: `enhanced-dev`. Keep fork `dev` and `master` free of fork-specific changes; integrate upstream deliberately.
- Client: Windows x64, C++20/MSVC; xmake 3.x. Server also supports Linux. Angular UI uses pnpm.
- Runtime configurations at the baseline: `latest` (1.7.104.0), `1.6.1170` (Steam 1.6.1170.0 / GOG 1.6.1179.0). See `Code/client/main.cpp`.
- Use the exact same build for every participant and server. Upstream authenticates using BUILD_COMMIT; the milestone does not override it.

## Architecture and investigation map

| Area | Source location | Initial focus |
| --- | --- | --- |
| Actors and ownership | Code/server/Services/CharacterService.cpp; Code/client/Systems/OwnershipSystem.cpp | Ownership handoff, cell transitions, stale state |
| Movement and animation | Code/client/Systems/InterpolationSystem.cpp, AnimationSystem.cpp, PlaybackClock.cpp | Playback timing and visible divergence |
| Inventory and equipment | Code/server/Services/InventoryService.cpp; client services; Code/encoding | Equipped state and late join |
| Quest and party | Code/server/Services/QuestService.cpp, PartyService.cpp | Leader state, progression and reconnect |
| Weather and world objects | Code/server/Services/WeatherService.cpp, CalendarService.cpp, ObjectService.cpp | State convergence |
| Transport and messages | Libraries/TiltedConnect; Code/encoding | Delivery, ordering, version checks |
| Regression tests | Code/tests | Encoding and playback clock |

The existing model is client-authoritative: each actor has an owner; the server coordinates ownership and relays state. Party leader state drives shared progression. Do not replace this architecture without evidence. Prefer protocol-independent tests first; never guess engine addresses or layouts. Follow AGENTS.md.

## Windows build validation

Run in a VS 2022 developer PowerShell with Git, xmake >=3.0 and MSVC installed. The script uses the existing TPTests target and stops on a failed native command.

```powershell
git clone --branch enhanced-dev --recurse-submodules https://github.com/roxas458/TiltedEvolution.git
cd TiltedEvolution
.\Tools\Scripts\validate_fork.ps1 -SkyrimVersion latest
# Optional: compile the full native project after unit tests.
.\Tools\Scripts\validate_fork.ps1 -SkyrimVersion latest -FullBuild
```

For the older supported runtime choose `-SkyrimVersion 1.6.1170`. Use a separate working checkout or reconfigure when switching runtime. For a playable distribution, follow the existing Windows workflow (native install, server configuration, pnpm UI build, GameFiles and packaging); this script does not generate a playable archive.

The first configuration may download dependencies. The script checks submodule state and does not initialize or reset submodules for you. If needed, use `git submodule update --init --recursive` after inspecting local changes.

## Two-client baseline matrix

Run with a dedicated local server, two identical mod builds and matching game runtime, DLC/plugins and Address Library. Back up saves and use disposable test characters. Test without unrelated mods first. Record the exact commit, runtime, mod list, server settings, reproduction steps, expected vs actual, timestamps and client/server logs. Do not publish private connection details or save files.

| ID | Scenario | Expected observation |
| --- | --- | --- |
| F01 | Both clients connect, form party and enter same exterior cell | Both see each other; no crash or disconnect |
| F02 | Observe one named NPC walking, sitting and standing on both clients | Same NPC state and sensible movement on both |
| F03 | Leader leaves the cell while guest stays; leader returns | NPC remains coherent across ownership handoff |
| F04 | Equip and unequip torch, armor and a held item | Remote client sees current equipment |
| F05 | Enter and leave an interior together | Actors reappear correctly; no duplicate references |
| F06 | Complete a simple supported quest step as leader | Guest receives expected quest progress |
| F07 | Disconnect guest and reconnect to the same party/session | Shared state recovers without stale or duplicate actors |
| F08 | Observe weather, time and a door on both clients | Shared state agrees where upstream supports it |

All rows are **not run** at foundation creation. A passing build is not gameplay verification. No gameplay fix is claimed in this milestone.

## Next milestone: 0.2.0 Network Improvements

Review transport and message ownership paths, collect a reproducible baseline, then isolate one observable regression. Add a targeted test for pure protocol/timing logic when possible. Keep changes small, backwards assumptions explicit, and use matching server/client binaries.


## 0.2.0 — Network Improvements: canonical movement ordering

The original server handler accepts unreliable movement snapshots in arrival order, overwriting canonical movement and cell data even for a duplicate or an older capture tick. This can leave stale actor state for spawn, ownership transfer and other server queries.

The fork now tracks the latest accepted capture tick separately per actor and current server ownership epoch. Within an epoch, only strictly newer snapshots update canonical position, rotation, animation variables, direction and cell. A new epoch accepts its first sample even if the tick is lower. The initial server-generated spawn tick does not gate the first owner snapshot. The existing per-snapshot routing and unreliable/no-Nagle relay remain intact for client interpolation. No packet layout or engine hook is changed.

The tracker uses the server's current epoch, not an epoch sent by the packet. Existing OwnerView checks reject a different sender; a packet delayed across a transfer away and back to the same sender is not distinguishable under the current wire format. This milestone does not solve that case, packet loss recovery, reconnect or NPC AI.

Regression tests: Code/tests/movement_snapshot_order.cpp (five Catch2 sections). Run the existing TPTests target via the foundation validation script. The earlier standalone-harness result is not independently verified in this development session. Full TPTests, server/client compilation and gameplay remain unverified.

Manual follow-up: repeat F02, F03 and F05 with a jittery/reordering connection using the existing network debug simulation; compare both clients' logs and server state around a cell change or ownership handoff. Also repeat with a stable connection. Do not claim in-game improvement until both pass.


## 0.3.0 — NPC Synchronization: movement ownership generations

Movement now carries the actor's ownership epoch in both directions. The sending client stamps its LocalComponent epoch, the server validates the owner and epoch before mutating canonical state or relaying, and the receiving client only accepts movement matching its RemoteComponent epoch. Old packets after A -> B -> A cannot be mistaken for the current owner's movement. Unreliable packets arriving before a reliable ownership notification are deliberately dropped; subsequent periodic snapshots recover movement without speculative adoption. Late same-epoch snapshots still follow the 0.2.0 interpolation path.

When a spawn recovers a missed transfer, or a transfer changes the epoch of an actor without a ready local form, reset existing movement interpolation while retaining its last displayed position. Normal ready-actor ownership changes already reset interpolation upstream.

This changes the wire format: rebuild all clients and the server from the same commit, never mix with 0.2.0 or upstream binaries. No engine hook, AI routine or game address changed. Action-event epochs, complete animation reconciliation, furniture, AI and quest behavior remain separate work.

Added Catch2 round-trip tests for both movement message directions with different actor epochs, plus an equality check. These tests are written but not executed. Manual follow-up: F02/F03/F05 and A -> B -> A under reordering, with both clients observing the actor before and after each handoff. Check that the old generation cannot update the server or enter the receiver's interpolation buffer.


## 0.4.0 — Animation Overhaul: ownership-scoped reliable action batches

Reliable animation messages now carry a per-actor ownership epoch, like movement in 0.3.0. The local client stamps the batch, the server validates owner and generation before accepting or relaying events, and the receiving client only queues actions for the known remote generation. Multiple actors in a single message may have different generations.

The server replay cache now records only events accepted by its existing script checks, not canceled events. On ownership changes the client clears the previous animation queue while preserving the actor's currently displayed graph; when a newer spawn recovers a missed transfer, the new spawn's replay chain replaces the queue, including the pending 3D copy. ReplayCount is explicitly initialized.

This does not reconstruct the full animation graph on an ordinary ownership transfer. Pending actions discarded during a handoff may need canonical replay support in a later milestone. No engine hook, furniture mapping, event ID conversion, or AI behavior was changed. Do not claim that sitting/sleeping is fixed without in-game evidence.

Updated the two existing action-message round-trip cases with different actor generations and added a batch equality test. No native build or TPTests run was performed. Rebuild all clients and the server from the same commit because the action wire format changed again. Manual follow-up: compare F02/F03/F05 with a seated NPC, idle exit, sleep and furniture transitions; verify late join replay, missed-transfer spawn recovery, and A -> B -> A under latency. Check for dropped transitions as well as stale actions.


## 0.5.0 — Equipment Synchronization: canonical worn stacks

The server's Inventory::UpdateEquipment previously selected the first entry with the same base ID and overwrote its worn flags even for a second item of that ID. It now matches unused positive-count stacks using the existing extra-data comparison with worn flags cleared, splits stacks as needed, and preserves counts. It prefers a whole matching stack. Unmatched metadata is deliberately not guessed, and missing items are not fabricated; an owner inventory snapshot is still required to reconcile missing or stale extra data.

Inventory equality now includes magic equipment, and deserializing a full MagicEquipment snapshot clears absent slots. This is data-layer behavior only, not a change to the engine's SetMagicEquipment behavior. The client also avoids a null actor dereference during periodic weapon-state polling and rejects queued equipment events from a different epoch when applying pending 3D state.

No packet layout or engine hook changed in this milestone. Full game inventory snapshot repair, queued events across missed transfers, torch attachment/light rendering, armor slot conflicts and magic unequip behavior remain unverified. In particular, the network change does not guarantee torch lighting or visual attachment. Verify with two matching clients: equip/unequip torch and shield, two copies of the same item, armor, spell/shout, and late join or cell transition. Include both the visible model and inventory counts in the observations.

Added four equipment stack regression sections and one magic equality/deserialization test. Native compilation and TPTests have not been run.


## 0.6.0 — Quest & Dialogue: party lifecycle deduplication

The server keeps a per-party, per-quest relay state. Duplicate starts no longer erase the stage history, duplicate stops are suppressed, and a real stop clears history so a later run can relay stages again. A stage arriving before the start is retained. Distinct stage numbers remain valid even if they arrive in descending numeric order; the individual server quest log keeps the highest stage while the quest is active. Invalid quest IDs/statuses are ignored, and clients reject quest updates outside a party or for locally excluded quests.

Dialogue and subtitle relays now require an existing NPC with character, owner and cell components. The current owner or a nearby non-owner may speak for it, preserving the existing player-dialogue-menu behavior. This is a server-side eligibility check; no scene engine hooks, raw topic mapping or voice playback were modified.

The protocol has no quest run ID, so a delayed stop or stage from a previous run can still be ambiguous. This is not a full quest persistence or reconnect solution, and no new scene replay logic is included. Wire formats are unchanged. Added five pure lifecycle test sections to TPTests; native compilation and TPTests remain unverified. In-game follow-up: start, duplicate start, distinct stages, stop/restart, two party members progressing at once, NPC dialogue initiated by a nearby guest, and scenes with delayed lines. Use disposable saves.


## 0.7.0 — World Synchronization: calendar and party weather

Server weather changes are accepted only from the current party leader with a valid character/cell and nonempty weather ID. A leader change clears the cached weather; empty caches are not sent. Clients observe leader changes, release the previous override, and let the new leader publish fresh weather. Guests only apply notifications while the leader's player entity is loaded. Existing range routing is retained; no weather-region protocol or engine hook is added. A delayed notification from the old leader remains ambiguous because the weather message has no leader generation.

Calendar resyncs reset the client tick baseline, disconnect clears it, and backward clock jumps rebase without advancing game time. The first synchronization captures offline calendar state, subsequent resyncs preserve that baseline. Server SetTime validates hour/minute/scale before mutation and uses minutes / 60; GetTime rounds to the nearest minute with midnight normalization. The date/calendar model and join-time selection are otherwise unchanged.

Object activation and lock callbacks now guard missing object/actor/base-form pointers. This is defensive stability work only; it does not persist door positions or synchronize arbitrary levers. No wire-format changes. Added three Catch2 sections including all 1440 clock round trips. Native build, TPTests and in-game tests remain pending. Verify F05/F08, leader transfer, distant leader, map close, reconnect with clock reset, doors and chest lock changes.


## 0.8.0 — Session Persistence: bounded lock retention and reconnect cleanup

Experimental opt-in server setting `Gameplay:bRetainSessionLocks` (default false) retains changed static lock state in memory for up to ten minutes after the last player leaves a cell. It uses a bounded cache (2048 entries, oldest evicted at capacity), keyed by cell and stable reference ID rather than live entity ID. A new assignment consumes the retained entry and sends a lock correction after the normal assignment reply. Temporary references are excluded. Existing first-sender inventory handling and player-home/stash exclusions are unchanged. No inventory or save data is added to the cache, no disk writes, and no new packet layout. Server restart loses all retained state. Leave the setting off if cell reset behavior is more important than retaining locks.

Client disconnect destroys stale object mapping entities (not game references), clears deferred actor/interpolation/animation/equipment correction state and clears the party player list. Object mappings are updated by local form identity instead of relying on the last server ID. Server invitation expiry operates on actual player components; expired invitations are rejected on acceptance, consumed on join and erased before a player pointer is destroyed. Party lookup no longer creates a phantom party on a missing ID.

This does not restore membership by username or Discord ID (the existing client-supplied values are not verified identity), persist a quest campaign, restore chest contents across empty-cell unload, or serialize the world to disk. Existing auto-party-join behavior remains. The optional lock feature and cleanup require multiplayer validation. Added five cache test sections; full build and TPTests not yet run. Test disconnect/reconnect to the same and a different server, expired invites, stale IDs, and a lock reloaded before/after timeout with the setting enabled and disabled.


## 0.9.0 — Stability & Optimization: regression audit and validation gate

Avoid actor update work while disconnected. Copy remote form IDs before deleting game actors (callbacks can mutate the registry), clear early animation buffers on disconnect, initialize interpolation position, and avoid sending weather requests from teardown callbacks. Remove conflicting stale object mappings when a server ID is reused, and guard missing base forms and party encounter globals. The server now retains authorized leader weather even if it arrives before the leader's character is assigned; range broadcasts still require a valid origin. No new packet layout or engine addresses.

Catch2 v2.13.10 is explicitly requested for TPTests. The fork validation workflow triggers on pushes to enhanced-dev and uses the existing Windows packaging workflow for both supported runtime configurations. A successful TPTests run is required before packaging. The workflow does not publish releases or modify dev. GitHub Actions must be enabled for the fork; a green native build and actual multiplayer tests are still required.

Local regression smoke check at the 0.8.0 baseline: all four dependency-free headers (MovementSnapshotOrder, QuestRelayState, WorldTime, SessionStateCache) were copied and their Git blob hashes matched the repository. GCC C++20 with -Wall -Wextra -Werror -pedantic and address/undefined behavior sanitizers compiled and ran a standalone assertion harness successfully (including all 1440 minute round trips). This does not execute TPTests, compile the game client/server, or validate the changed engine-facing paths in 0.9.0. Earlier claims about standalone checks are not a substitute for this verified run.

Release gate: Windows packages built and tests passing, then two matching clients with disposable saves complete F01–F08 and the additional milestone scenarios. Confirm no crashes, correct ownership handoffs, late join, equipment and torch visuals, quest/scene progress, weather and lock retention. No measured FPS or memory improvement is claimed; profiling and long sessions are still pending. Keep the optional lock retention off until verified.

## 0.9.1 — Windows validation hotfix

The first Windows 1.6.1170 CI job reached native compilation and failed in PartyService.cpp with MSVC C2440, C2663, C3490 and C2678. TiltedPhoques::Map uses hopscotch-map iterators, whose dereference is read-only; use a non-const iterator and its mutable value() accessor (as in PlayerManager.cpp). Keep the existing missing-party checks; do not reinsert absent parties. The corrected build and full TPTests must still pass before packaging. See Actions run 47502995004, job 145620981833.


## 0.9.2 — Multiplayer alpha baseline

Windows CI run 47504730342 succeeded for both supported runtime configurations at commit 6903996e3df24bd2ca232ab469836df2eff551c9. TPTests reported 3033 assertions in 14 test cases on each build. Both playable archives were uploaded. The fork owner subsequently reported that the game works; individual F01–F08 outcomes, runtime and session duration were not supplied. Preserve this commit as the known build/initial gameplay baseline. No separate alpha code changes.

## 0.9.3 — Multiplayer Bug Fixes

Source audit identified three remaining edge cases, not bugs independently reproduced by the tester. A connection leaving before character assignment no longer treats entity zero as its player character. Disconnect cleanup also removes that player's pointer from all actor ownership exclusion lists. Party leaders can remove only members of their own party; removed members remain listed as connected players. OwnerView skips foreign-owned entities even at begin(), consistent with its increment and find operations.

No packet-format changes, new engine hooks, or gameplay tuning. The validated 0.9.1 commit remains available; this patch requires a new matching client/server build because of the existing commit handshake. The experimental lock-retention setting remains off by default. Full native builds/tests and multiplayer retest for this commit are pending. Manual checks: disconnect before spawn, repeated reconnect and NPC ownership transfer; two independent parties with auto-join disabled, then remove and reinvite a member; repeat the previous gameplay smoke test. Do not mark the release candidate validated before those checks.


## 0.9.4 — Release Candidate packaging

0.9.3 CI run 47509863253 completed successfully for both runtime variants, with 3033 assertions in 14 TPTests cases per variant. Both playable archives were uploaded (about 166 MB each). This is build validation, not a recorded two-client retest. The RC keeps all gameplay code unchanged and adds installation guidance in Russian, fork release notes, a release checklist, and package gates. The Windows packager checks expected staged files, includes the existing license and fork documentation, records exact source commit/runtime/build mode, and tests both ZIP archives with 7z before upload. SHA-256 values are printed in the job log. A fresh RC CI run is required; no release or tag is published automatically. Gameplay validation is still required on the RC commit.
