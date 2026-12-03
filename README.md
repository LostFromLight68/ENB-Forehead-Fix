# Fateless - ENB Face Shading Fix

**Experimental runtime 0.4.0 (candidate for Nexus 1.3) | Skyrim SE/AE 1.7.104.0 | GPL-3.0-or-later**

A native SKSE plugin for unwanted dark or grey facepart shading associated with ENB subsurface scattering. It corrects targeted shader flags in memory, without replacing meshes, modifying ENB settings, editing saves or generating FaceGen files.

## Experimental v1.3: Bijin investigation

The v1.2 shader fix (internal version 0.3.1) was tested successfully in Skyrim.
Bijin Warmaidens Lydia was reported to still exhibit unwanted shading. Inspection
of the supplied original NIF found a legacy Bethesda stream version 83 with
NiTriShape geometry. The same shader flag corrections used by v1.2 were applied
in a private Lydia-only mesh test, and the user confirmed the visual fix.
The supplied runtime log recorded no corrections for Lydia. This does not yet
prove why the original hook misses the geometry.

This candidate preserves the original mesh-stream classification and adds an
experimental post-FaceGen skin-setup fallback using the pinned CommonLibSSE-NG
BSFaceGenNiNode::FixSkinInstances virtual method. It checks Hair Tint geometry
with alpha properties, both decal bits, and at least one missing repair flag.
It only targets recognized brow and hairline geometry; female/ambiguous brows
retain the additive correction. Unrelated head parts, main hair, male brows,
beards, scars and already complete hairlines remain excluded from the fallback.
Existing primary beard, scar, brow and hairline behavior is unchanged.
The fallback is not a per-frame hook. Its actual invocation and effectiveness
must be tested in Skyrim.

No Bijin assets are included. No mesh replacement, plugin record edit, or
NPC-specific name or ID is required in the candidate DLL.

## Requirements

- Skyrim SE/AE 1.7.104.0 (Steam)
- [SKSE 2.3.1](https://skse.silverlock.org/)
- [Address Library for SKSE Plugins v13](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
- Microsoft Visual C++ Redistributable (x64)

## Installation and testing

Build this source on a dedicated v1.3-testing branch using the existing workflow.
Download the resulting nested 0.4.0 binary ZIP. Disable v1.2 and all standalone
Fateless diagnostic mesh patches, including Bijin Lydia Test A. Keep original
Bijin Warmaidens and ENB subsurface scattering enabled. Fully restart Skyrim.

Test Bijin Lydia and several other Bijin Warmaidens NPCs. Confirm that brows,
hairlines, facial appearance and hair colors remain correct. If successful,
regression-test previously working vanilla, HPH and UBE cases, including
Skaggi and Alvor's beards and hair. If unsuccessful, send the new log and
screenshots. Do not publish this candidate before validating the DLL in-game.

Do not install the GitHub source archive through a mod manager.

## Technical details and limitations

Uses the existing NiStream / BSStream mesh-load hooks with CommonLibSSE-NG and Address Library relocations. The plugin recognizes Hair Tint or, for suitable scars, Skin Tint material features with alpha properties. The original additive vertex-alpha and depth-write corrections are retained. The paired Decal and Dynamic Decal flags are removed only from eligible properties. Hairline and scalp candidates with both repair bits already set are treated as non-targets; a custom hairline with complete flags but remaining shading issues may need separate investigation.

Matching is based on geometry, texture and mesh-path evidence rather than actor identity, so it can apply to players and NPCs using matching meshes, including custom head types. The experimental fallback has not yet been compiled or validated in Skyrim. Universal compatibility is not claimed. Generic scar masks lacking a recognizable scar identifier are intentionally left unchanged and may need further investigation. The same-stream shared-property safeguard is retained; sharing across independently loaded streams has not been ruled out.

## Building from source

Requirements: Git, Visual Studio 2022 with Desktop development with C++, Windows SDK, and CMake 3.25 or newer.

Run Build.ps1 using PowerShell or use the existing GitHub Actions build workflow. The build downloads pinned dependencies, runs policy tests, and packages the compiled DLL. The original v1.0 tested release was built from [commit 2d748d1](https://github.com/LostFromLight68/ENB-Forehead-Fix/tree/2d748d1).

## Troubleshooting

Log: Documents/My Games/Skyrim Special Edition/SKSE/ENBBrowRuntime.log

Look for runtime version 0.4.0, installed hooks, Legacy FaceGen stream entries, and FaceGen fallback entries with geometry, candidate and correction counts. Existing beard, scar, male brow and hairline decal fix entries remain available.

Report any unexpected visuals with your game version, relevant character mods and the log. Disable the test DLL and fully restart to revert its in-memory changes.

## Credits

- Fateless - Project direction, in-game testing and maintenance.
- ChatGPT - Code generation and development assistance.
- [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG) and its contributors.
- The SKSE development team.
- The Skyrim modding community for feedback and bug reports.

## License

GPL-3.0-or-later. See LICENSE.txt for the full license.
