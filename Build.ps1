# Developer only: compiles the plugin and outputs an installable mod-manager ZIP.
# Does not access or install into Skyrim, MO2, Windows registry, or saves.
[CmdletBinding()]
param()
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
function Run([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Exe failed (exit $LASTEXITCODE)." }
}
$commonCommit = "2dde70e8bdf9890bbd5e648966c7d2c24e83092f"
$vcpkgCommit = "ee12231b20c95013c6638d845d04c91559a1d1ff"
Get-Command git, cmake -ErrorAction Stop | Out-Null
New-Item -ItemType Directory -Force deps | Out-Null
if (!(Test-Path "deps/CommonLibSSE-NG/.git")) {
    Run git @("clone","--depth","1","--branch","v7.1.0","--recurse-submodules",
              "https://github.com/alandtse/CommonLibSSE-NG.git","deps/CommonLibSSE-NG")
}
$actual = (& git -C deps/CommonLibSSE-NG rev-parse HEAD).Trim()
if ($actual -ne $commonCommit) { throw "Unexpected CommonLib revision: $actual" }
if (!(Test-Path "deps/vcpkg/.git")) {
    Run git @("clone","--filter=blob:none","--no-checkout","https://github.com/microsoft/vcpkg.git","deps/vcpkg")
    Run git @("-C","deps/vcpkg","checkout","--detach",$vcpkgCommit)
}
$actual = (& git -C deps/vcpkg rev-parse HEAD).Trim()
if ($actual -ne $vcpkgCommit) { throw "Unexpected vcpkg revision: $actual" }
Run "$PSScriptRoot/deps/vcpkg/bootstrap-vcpkg.bat" @("-disableMetrics")
$env:VCPKG_DISABLE_METRICS = "1"
$env:VCPKG_ROOT = "$PSScriptRoot/deps/vcpkg"
Run cmake @("-S",".","-B","build","-G","Visual Studio 17 2022","-A","x64",
    "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake",
    "-DVCPKG_TARGET_TRIPLET=x64-windows-static-md")
Run cmake @("--build","build","--config","Release","--target","BrowPolicyTests")
Run ctest @("--test-dir","build","-C","Release","--output-on-failure")
Run cmake @("--build","build","--config","Release","--target","ENBBrowRuntime","--parallel","2")
$dll = "build/package/SKSE/Plugins/ENBBrowRuntime.dll"
if (!(Test-Path $dll)) { throw "No plugin DLL was produced." }
$stream = [IO.File]::OpenRead((Resolve-Path $dll).Path)
try {
    $reader = [IO.BinaryReader]::new($stream)
    if ($reader.ReadUInt16() -ne 0x5A4D) { throw "Missing MZ header" }
    $stream.Position = 0x3c
    $offset = $reader.ReadUInt32()
    $stream.Position = $offset
    if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) {
        throw "Not an x64 Windows PE image"
    }
} finally { $stream.Dispose() }
Copy-Item LICENSE.txt build/package/LICENSE.txt
Copy-Item INSTALL.txt build/package/README.txt
New-Item -ItemType Directory -Force dist | Out-Null
Compress-Archive -Path build/package/* -DestinationPath dist/ENB_Brow_Runtime_0.1.0_1.7.104.zip -Force
Get-FileHash dist/ENB_Brow_Runtime_0.1.0_1.7.104.zip -Algorithm SHA256
Write-Host "Built TEST VERSION, not yet verified in Skyrim: dist/ENB_Brow_Runtime_0.1.0_1.7.104.zip"
