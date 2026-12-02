# Fateless - ENB Eyebrow and Hairline Fix

**Experimental runtime 0.3.0 (candidate for Nexus 1.2) | Skyrim SE/AE 1.7.104.0 | GPL-3.0-or-later**

A native SKSE plugin for unwanted dark or grey facepart shading associated with ENB subsurface scattering. It corrects targeted shader flags in memory, without replacing meshes, modifying ENB settings, editing saves or generating FaceGen files.

## Experimental v1.2 update

The previous v1.1 release was tested in-game with vanilla heads, UBE eyebrows, and a High Poly Head NPC replacer. The new beard, scar and male eyebrow decal correction was visually confirmed using a temporary mesh override on vanilla Skaggi Scar-Face.

The new DLL implements those corrections at mesh load time. Policy tests pass, including the exact shader flags from the confirmed mesh override, but the new DLL still needs Windows compilation and in-game validation. Do not publish this candidate as a tested release yet.

- Preserve the original eyebrow and hairline corrections.
- On explicitly male brows with both decal bits, remove those bits in addition to the existing correction.
- Recognize paired-decal beard overlays, excluding 1bit beard mesh names.
- Recognize identified facial scar and gash overlays using Skin Tint and alpha properties.
- Retain the prior additive-only treatment for female or ambiguously named brows.
- Leave unrelated meshes and shared non-target shader properties unchanged.

## Requirements

- Skyrim SE/AE 1.7.104.0 (Steam)
- [SKSE 2.3.1](https://skse.silverlock.org/)
- [Address Library for SKSE Plugins v13](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
- Microsoft Visual C++ Redistributable (x64)

## Installation and testing

Download the compiled ZIP from the GitHub Actions build for this testing branch. Disable v1.1 and all standalone Fateless diagnostic mesh patches. Install the nested 0.3.0 binary ZIP through your mod manager, then launch Skyrim through SKSE.

Test Skaggi, Alvor, a male player with a beard and visible scars, a female player, Delphine and your High Poly Head Lydia replacer. With ENB subsurface scattering enabled, inspect the affected shading and confirm the actual facial hair, eyebrows and scars remain intact. Compare against v1.1 in the same lighting. Exit Skyrim and inspect the log.

Do not install the GitHub source archive through a mod manager.

## Technical details and limitations

Uses the existing NiStream / BSStream mesh-load hooks with CommonLibSSE-NG and Address Library relocations. The plugin recognizes Hair Tint or, for suitable scars, Skin Tint material features with alpha properties. The original additive vertex-alpha and depth-write corrections are retained. The paired Decal and Dynamic Decal flags are removed only from eligible properties.

Matching is based on geometry, texture and mesh-path evidence rather than actor identity, so it can apply to players and NPCs using matching meshes, including custom head types. The new beard, scar and male brow fixes have not yet been validated across HPH, UBE, or all possible custom headparts. Generic scar masks lacking a recognizable scar identifier are intentionally left unchanged and may need further investigation. The same-stream shared-property safeguard is retained; sharing across independently loaded streams has not been ruled out.

## Building from source

Requirements: Git, Visual Studio 2022 with Desktop development with C++, Windows SDK, and CMake 3.25 or newer.

Run Build.ps1 using PowerShell or use the existing GitHub Actions build workflow. The build downloads pinned dependencies, runs policy tests, and packages the compiled DLL. The original v1.0 tested release was built from [commit 2d748d1](https://github.com/LostFromLight68/ENB-Forehead-Fix/tree/2d748d1).

## Troubleshooting

Log: Documents/My Games/Skyrim Special Edition/SKSE/ENBBrowRuntime.log

Look for runtime version 0.3.0, installed hooks, and Beard / Scar / Male brow / Hairline decal fix messages. Unmodified ambiguous scar mask entries are informational and indicate a mask that needs further investigation.

Report any unexpected visuals with your game version, relevant character mods and the log. Disable the test DLL and fully restart to revert its in-memory changes.

## Credits

- Fateless - Project direction, in-game testing and maintenance.
- ChatGPT - Code generation and development assistance.
- [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG) and its contributors.
- The SKSE development team.
- The Skyrim modding community for feedback and bug reports.

## License

GPL-3.0-or-later. See LICENSE.txt for the full license.
