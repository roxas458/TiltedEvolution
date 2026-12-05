# Skyrim Together Reborn — 0.9.4 Release Candidate

Unofficial TiltedEvolution fork milestone. Not an upstream release. Original project credits, GPL-3.0-or-later license and build identity are preserved.

## Changes since the upstream dev baseline

- Movement state is ordered within ownership generations; stale owner packets are rejected.
- Reliable animation events carry ownership generations, canceled actions are excluded from replay, and queues are reset on handoff.
- Equipment snapshots match distinct inventory stacks and preserve item counts. Magic equipment is included in snapshot comparison.
- Party quest lifecycle deduplicates repeated start, stage and stop events; NPC dialogue relays have eligibility checks.
- Calendar minute conversion and reconnect baselines are corrected. Party weather authority follows the leader.
- Reconnect cleanup clears stale actor/object mappings and invitations. Optional in-memory lock retention is disabled by default.
- Disconnect-before-assignment, ownership exclusion cleanup and party membership edge cases are addressed.
- Windows packages require TPTests, required-file checks and archive integrity checks; the package records the source commit.

## Verified baseline

0.9.3 at d076b3cacedfb264f05abbf0525e32ecb92cf15c: GitHub Actions run 47509863253, both Windows x64 variants built and packaged; 3033 assertions in 14 test cases passed in each. Initial gameplay success was reported for 0.9.1, not a complete scenario-by-scenario 0.9.3/0.9.4 retest. RC builds must pass their own CI.

## Known limitations

No complete animation graph or quest campaign synchronization, no disk persistence, no guaranteed torch lighting fix. Not all Skyrim quests, mods and scripted scenes are supported. Reconnect does not restore authenticated party membership. Experimental lock retention should remain off during initial tests. No measured FPS or memory improvement. Linux builds have not been validated for this fork milestone.

## Release gate

- [ ] Both RC Windows variants compile and pass TPTests.
- [ ] Package content, integrity and build manifest checks pass.
- [ ] Two matching clients connect to the matching server and pass F01–F08 in FORK_DEVELOPMENT.md.
- [ ] Record runtime, exact commit and individual results; retest reconnect, party changes, NPC handoffs and equipment visibility.
- [ ] Check the corresponding source distribution and license notices before public binary publication.
- [ ] Review remaining known issues and approve publication separately.

No GitHub Release or version tag is created by this milestone.
