# ENB Brow Runtime 0.1.0 (prototype source, not a mod-manager archive)

This is an experimental native SKSE plugin for Skyrim AE 1.7.104.0.
It recreates the two confirmed working edits in the earlier NIF shader patcher:
Hair Tint geometry with a NiAlphaProperty and a brow/hairline match receives
Vertex Alpha and ZBuffer Write, with other flags preserved. It does not replace
meshes, change ENB settings, edit saves, or generate FaceGen. This is intended
to work with the winning NIFs in the user's actual game instead of replacing
NPC faces with pre-generated files.

**Status:** the portable matching/flag tests passed on Linux. The full native
plugin has not been compiled or loaded in Skyrim in this environment.
No DLL is present in this archive. Do not install the source ZIP in MO2.

## Build for yourself as the mod author

The easiest route, if you already have Git and Visual Studio 2022 Desktop
development with C++ (including the Windows SDK and CMake), is to unzip this
source into its own folder outside Skyrim and run Build.ps1 in PowerShell.
Build.cmd is a convenience wrapper. The build downloads pinned dependencies
from their official repositories, compiles the policy tests and DLL, checks
the PE x64 header, and emits an ordinary ZIP in dist/. It does not install
anything in Skyrim or MO2. No administrator privileges should be necessary.
You may need to allow script execution for this reviewed script per your
local PowerShell policy; do not globally disable security restrictions.

Alternative: put the contents (including .github) in a private GitHub repo
and use Actions > Build experimental SKSE DLL > Run workflow. After a
successful build, download the artifact, unzip it once and use the nested
ENB_Brow_Runtime_0.1.0_1.7.104.zip as the test mod. Windows runner and build
dependencies are selected by the workflow. No repository is created for you.
Only the author needs to do this; eventual users get the finished binary ZIP.

## Architecture and safety

- Pinned alandtse/CommonLibSSE-NG v7.1.0
  (2dde70e8bdf9890bbd5e648966c7d2c24e83092f), which supports Skyrim 1.7.x.
- Version gate: refuses an executable other than 1.7.104.0.
- Uses the version-aware Address Library vtable relocations for NiStream and
  BSStream, LoadStream virtual slot 0x0F, patches successfully loaded NIFs in
  memory after linking, preserves original handler. No arbitrary byte-pattern
  scan and no hard-coded executable address.
- Checks actual BSLightingShaderProperty, Hair Tint material and alpha property.
  Matches brow or hairline geometry names, brow diffuse filenames, or a standalone
  brow NIF filename, using the original patcher's matching rules. Does not
  match scalp hair merely for sharing a hairline texture.
- Groups all visible geometry in a loaded stream by shader property and skips
  properties also used by a non-target shape. This does not prove properties
  cannot be shared across independently loaded streams.
- Uses the engine's SetFlags operation on missing bits only. Runs on load
  rather than every rendered frame. Logs initial loads and changes.
- The hook call path, timing relative to render pass setup and actual visual
  behavior MUST be validated in game. If a game path bypasses this virtual
  function or reconstructs the shader later, that path may not be corrected.
- This cannot guarantee that every future custom brow or ENB bug is covered.

## Test and release

Follow INSTALL.txt. Get a successful build and then reproduce our existing
before/after tests with the NIF overrides disabled. Do not distribute the
prototype as a universally working fix without screenshots and game testing.
If you distribute the DLL, publish the exact corresponding source, build
recipe, and license, including the CommonLibSSE-NG dependency source or a
compliant source offer. This source is GPL-3.0-or-later.

## References

CommonLib source:
https://github.com/alandtse/CommonLibSSE-NG/tree/v7.1.0
Specifically NiStream.h, BSStream.h, BSGeometry.h,
BSShaderProperty.h/.cpp, BSLightingShaderMaterialBase.h, BSTextureSet.h,
and cmake/CommonLibSSE.cmake.

Policy tests:
`g++ -std=c++20 -Wall -Wextra -Werror tests/policy.cpp -o policy && ./policy`
These are not engine tests.
