# Skyrim Together Reborn — 1.0.0 Enhanced (Preview)

Unofficial Windows-only fork of TiltedEvolution. This is a preliminary release, not an upstream release or a claim that every multiplayer scenario is fixed.

## Verified build

- Source commit: 0a754cd7b8887a704aa2968e5388e5d4c7513973.
- GitHub Actions run 47510908287 completed successfully for both Windows x64 variants.
- Each passed 3033 assertions in 14 TPTests cases, package checks and ZIP integrity checks.
- Initial gameplay success was reported for 0.9.1; detailed gameplay validation of this exact release is pending.

## Downloads

- SkyrimTogether-Enhanced-1.0.0-windows-x64.zip: Skyrim SE 1.7.104.0.
- SkyrimTogether-Enhanced-1.0.0-windows-x64-sse1.6.1170.zip: Steam 1.6.1170.0 / GOG 1.6.1179.0.
- debug-symbols archives: diagnostic symbols only.
- Corresponding source archive: exact checked-out source, including Git submodules.
- SHA256SUMS.txt: verify downloaded assets before installation.

The executable build identity still corresponds to the original validated RC commit, not a new game runtime or protocol number. Client and server must come from matching builds. Installation instructions and GPL-3.0-or-later license are included in both playable ZIPs. See FORK_INSTALL_RU.md and FORK_RELEASE_NOTES.md inside the SkyrimTogetherReborn directory.

## Changes

Movement and ownership ordering, animation replay and handoffs, equipment stack tracking, quest lifecycle deduplication, party weather and calendar, reconnect cleanup and party membership fixes. Optional lock retention remains off by default.

## Limitations

Not all NPC poses, quests, scripted scenes, equipment/torch visuals or mods are guaranteed to synchronize. No full campaign or disk persistence. No Linux fork build validated. No measured FPS or memory improvements claimed. Use a separate test profile and disposable saves. Detailed two-player results for F01–F08 are still required before describing this build as stable.

Upstream credits and license remain unchanged. Source: https://github.com/roxas458/TiltedEvolution/tree/0a754cd7b8887a704aa2968e5388e5d4c7513973

This is a draft for review. Review third-party redistribution notices and actual multiplayer test outcomes before publishing.
