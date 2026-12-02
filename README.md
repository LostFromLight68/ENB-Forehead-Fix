# Fateless - ENB Eyebrow Fix

**Experimental version 0.2.0 (candidate for Nexus 1.1) | Skyrim SE/AE 1.7.104 | GPL-3.0-or-later**

A native SKSE plugin that fixes unwanted dark or grey shading around the eyebrows and forehead associated with ENB subsurface scattering.

The plugin corrects affected shader flags at runtime without replacing meshes, modifying ENB settings, editing saves or generating FaceGen files.

## Requirements

- Skyrim SE/AE 1.7.104.0 (Steam)
- [SKSE 2.3.1](https://skse.silverlock.org/)
- [Address Library for SKSE Plugins v13](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
- Microsoft Visual C++ Redistributable (x64)

## Experimental hairline update

The original 0.1.0 DLL was successfully tested in Skyrim. The separate mesh-based
hairline correction has now been visually tested on vanilla Delphine and a
High Poly Head Lydia replacer. The new 0.2.0 DLL implements that correction at
runtime; its policy tests pass, but the new DLL still needs Windows compilation
and in-game testing. Do not publish this candidate as a tested release yet.

## Installation

For this test only, download the compiled ZIP from the successful GitHub Actions
build and install it using your preferred mod manager. Disable the old DLL and
both individual hairline test patches before starting Skyrim. Keep your regular
NPC replacers and ENB settings enabled.

Launch Skyrim through SKSE.

No additional configuration, mesh replacements or external patchers are required.

**Do not install the GitHub source archive through your mod manager.**

## Compatibility and testing

The original 0.1.0 release was successfully tested in-game with:

- Vanilla character heads
- High Poly Head
- Ultimate Body Enhancer (UBE 2.0)
- High Poly Head NPC replacers

The initial successful test recorded 25 shader-property corrections.

Other Skyrim runtime versions are not currently supported. Compatibility with every possible character or graphics modification is not guaranteed.

## Technical details

The plugin uses CommonLibSSE-NG and Address Library relocations to hook NiStream and BSStream mesh loading.

It identifies affected brow and hairline geometry using Hair Tint materials and alpha properties, then adds the missing Vertex Alpha and ZBuffer Write shader flags while preserving other flags.

For the experimental hairline update, recognized hairline geometry and scalp-named
geometry using a hairline texture receive the correction only when both Decal and
Dynamic Decal flags are present, in addition to the existing Hair Tint and alpha
property checks. The two decal flags are cleared on eligible properties, retaining
other flags. Ordinary hair does not qualify merely because it uses a hairline
texture. The existing additive brow correction is unchanged.

Shader properties shared with non-target geometry in the same loaded stream are
skipped. A property shared with recognized brow geometry retains its decal flags.
The code does not establish that properties cannot be shared across streams.

The correction is applied during mesh loading rather than on every rendered frame. No modified meshes are written to disk.

## Building from source

Requirements:

- Git
- Visual Studio 2022 with Desktop development with C++
- Windows SDK
- CMake

Run Build.ps1 using PowerShell or use the included GitHub Actions build workflow.

The build downloads pinned dependencies, compiles the plugin, runs the included tests and packages the resulting DLL.

The original tested release was built from [commit 2d748d1](https://github.com/LostFromLight68/ENB-Forehead-Fix/tree/2d748d1).

## Troubleshooting

The plugin log can be found at:

Documents/My Games/Skyrim Special Edition/SKSE/ENBBrowRuntime.log

Please include your Skyrim runtime version and the plugin log when reporting issues.

## Credits

- Fateless - Project direction, in-game testing and maintenance.
- ChatGPT - Code generation and development assistance.
- [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG) and its contributors.
- The SKSE development team.

## License

GPL-3.0-or-later.

See LICENSE.txt for the full license.
