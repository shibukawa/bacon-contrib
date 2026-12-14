# Builds virglrenderer.dll with only the Venus (Vulkan) renderer, served in
# the calling process, for Windows on x64 or arm64 (the machine it runs on).
#
# Needs: Visual Studio's C++ build tools, LLVM (clang-cl, lld-link) and
# Python 3.13. The Vulkan SDK is not needed: the headers are in virglrenderer,
# and the import library for vulkan-1.dll is made from them.
#
# Writes dist\virglrenderer-<package version>-windows-<arch>\ and a zip of it.
[CmdletBinding()]
param([string] $PackageVersion = 'dev')

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $root 'build\virglrenderer'
$src = Join-Path $work 'src'
$out = Join-Path $work 'out'
$source = Get-Content -Raw (Join-Path $PSScriptRoot 'source.json') | ConvertFrom-Json

$arch = switch ([Runtime.InteropServices.RuntimeInformation]::OSArchitecture) {
    'X64' { @{ name = 'x64'; vcvars = 'vcvars64.bat'; component = 'VC.Tools.x86.x64'; machine = 'x64' } }
    'Arm64' { @{ name = 'arm64'; vcvars = 'vcvarsarm64.bat'; component = 'VC.Tools.ARM64'; machine = 'arm64' } }
    default { throw "unsupported architecture: $_" }
}

if (Test-Path $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Force $work | Out-Null

Write-Output "::group::Toolchain ($($arch.name))"
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires "Microsoft.VisualStudio.Component.$($arch.component)" -property installationPath
if (-not $vs) { throw "Visual Studio's $($arch.name) C++ tools are not installed" }
cmd /c "`"$vs\VC\Auxiliary\Build\$($arch.vcvars)`" >nul && set" | ForEach-Object {
    if ($_ -match '^([^=]+)=(.*)$') { Set-Item -Path "env:$($matches[1])" -Value $matches[2] }
}
# clang-cl, not cl: the sources use GCC's builtins and attributes.
$tools = @{}
foreach ($t in 'clang-cl', 'lld-link', 'llvm-lib', 'llvm-readobj') {
    $c = Get-Command "$t.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
    $p = if ($c) { $c.Source } else { "$env:ProgramFiles\LLVM\bin\$t.exe" }
    if (-not (Test-Path $p)) { throw "$t.exe is not installed (LLVM)" }
    $tools[$t] = $p -replace '\\', '/'
}
& $tools['clang-cl'] --version
python -m venv (Join-Path $work 'venv')
$scripts = Join-Path $work 'venv\Scripts'
& "$scripts\python.exe" -m pip install --quiet --disable-pip-version-check --require-hashes --only-binary :all: -r (Join-Path $PSScriptRoot 'requirements.txt')
# meson looks for "python3", a name a Windows venv does not have.
Copy-Item "$scripts\python.exe" "$scripts\python3.exe"
$env:PATH = "$scripts;$env:PATH"
Write-Output '::endgroup::'

Write-Output "::group::Source ($($source.commit))"
# Fetched by commit, so git checks what it gets.
function Get-Source([string] $repository, [string] $commit, [string] $dir) {
    git init -q $dir
    git -C $dir config core.autocrlf false
    git -C $dir fetch -q --depth 1 $repository $commit
    git -C $dir -c advice.detachedHead=false checkout -q FETCH_HEAD
}
Get-Source $source.repository $source.commit $src
# meson would fetch this one by tag.
$protocol = Join-Path $src "subprojects\$($source.venus_protocol.directory)"
Get-Source $source.venus_protocol.repository $source.venus_protocol.commit $protocol
foreach ($p in Get-ChildItem (Join-Path $PSScriptRoot 'patches') -Filter *.patch | Sort-Object Name) {
    Write-Output "  $($p.Name)"
    git -C $src apply $p.FullName
}
Write-Output '::endgroup::'

Write-Output '::group::Vulkan import library'
# Laid out as the Vulkan SDK, which meson finds through VULKAN_SDK.
$sdk = Join-Path $work 'vulkan-sdk'
New-Item -ItemType Directory -Force "$sdk\Include", "$sdk\Lib" | Out-Null
Copy-Item -Recurse "$src\include\vulkan", "$src\include\vk_video" "$sdk\Include"
$names = Select-String -Path "$sdk\Include\vulkan\vulkan_core.h" -Pattern 'VKAPI_ATTR\s+\S+\s+VKAPI_CALL\s+(vk\w+)\s*\(' |
    ForEach-Object { $_.Matches[0].Groups[1].Value } | Sort-Object -Unique
@('LIBRARY vulkan-1.dll', 'EXPORTS') + $names | Set-Content -Encoding ascii "$sdk\Lib\vulkan-1.def"
& $tools['llvm-lib'] /nologo "/machine:$($arch.machine)" "/def:$sdk\Lib\vulkan-1.def" "/out:$sdk\Lib\vulkan-1.lib"
$env:VULKAN_SDK = $sdk
Write-Output "  $($names.Count) names"
Write-Output '::endgroup::'

Write-Output '::group::Build'
@"
[binaries]
c = '$($tools['clang-cl'])'
c_ld = '$($tools['lld-link'])'
ar = '$($tools['llvm-lib'])'
"@ | Set-Content -Encoding ascii "$work\native.ini"
# The C runtime is linked in (b_vscrt=mt), so the DLL needs only Windows and
# vulkan-1.dll, which comes with the GPU driver.
meson setup $out $src --native-file "$work\native.ini" --wrap-mode nodownload --buildtype release `
    -Dvenus=true -Dvrend=false -Drender-server-mode=none -Dvulkan-dload=false -Dplatforms= `
    -Ddefault_library=shared -Db_vscrt=mt '-Dc_link_args=/Brepro'
meson compile -C $out
Write-Output '::endgroup::'

$dlls = @(Get-ChildItem $out -Recurse -Filter 'virglrenderer*.dll')
if ($dlls.Count -ne 1) { throw "expected one DLL, found: $dlls" }

Write-Output '::group::Check'
$exports = & $tools['llvm-readobj'] --coff-exports $dlls[0].FullName | Select-String 'Name: (virgl_\w+)' | ForEach-Object { $_.Matches[0].Groups[1].Value }
$imports = & $tools['llvm-readobj'] --coff-imports $dlls[0].FullName | Select-String '^\s+Name: (\S+)' | ForEach-Object { $_.Matches[0].Groups[1].Value }
Write-Output "imports: $imports" "exports: $($exports.Count) functions"
foreach ($n in 'init', 'context_create_with_flags', 'submit_cmd', 'resource_create_blob', 'resource_map', 'context_create_fence', 'set_blob_gone_callback') {
    if ("virgl_renderer_$n" -notin $exports) { throw "virgl_renderer_$n is not exported" }
}
if ($imports -notcontains 'vulkan-1.dll') { throw 'the DLL does not use vulkan-1.dll: no Venus?' }
Write-Output '::endgroup::'

$name = "virglrenderer-$PackageVersion-windows-$($arch.name)"
$dist = Join-Path $root 'dist'
$pkg = Join-Path $dist $name
if (Test-Path $pkg) { Remove-Item -Recurse -Force $pkg }
New-Item -ItemType Directory -Force "$pkg\licenses" | Out-Null
Copy-Item $dlls[0].FullName "$pkg\virglrenderer.dll"
Copy-Item "$src\COPYING" "$pkg\licenses\virglrenderer-COPYING.txt"
Copy-Item (Join-Path $root 'LICENSE') "$pkg\licenses\patches-LICENSE.txt"
Copy-Item (Join-Path $PSScriptRoot 'NOTICE') "$pkg\licenses\NOTICE.txt"
Compress-Archive -Force -Path "$pkg\*" -DestinationPath "$dist\$name.zip"
Get-FileHash "$pkg\virglrenderer.dll", "$dist\$name.zip" | Format-List Path, Hash
