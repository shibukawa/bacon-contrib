# Builds the docker command for bacon, with the compose and buildx plugins,
# for all platforms at once: Go compiles for other systems, without cgo.
# The command is called bacon-docker; "docker" is a link to it that is made
# where it is installed, so that it can live beside Docker's own command.
#
# Needs: Go (the version in source.json or later), git and tar. Runs in
# PowerShell 7 on Windows, Linux and macOS.
#
# Writes dist/docker-<package version>-<platform>/ and an archive of it:
# a zip for Windows, a tar.gz elsewhere.
[CmdletBinding()]
param(
    # <upstream version>-<build number>, or dev
    [string] $PackageVersion = 'dev',
    [string[]] $Platform = @('windows-x64', 'windows-arm64', 'macos-arm64', 'linux-x64', 'linux-arm64')
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $root 'build/docker'
$dist = Join-Path $root 'dist'
$source = Get-Content -Raw (Join-Path $PSScriptRoot 'source.json') | ConvertFrom-Json

$targets = @{
    'windows-x64'   = @{ os = 'windows'; arch = 'amd64'; exe = '.exe' }
    'windows-arm64' = @{ os = 'windows'; arch = 'arm64'; exe = '.exe' }
    'macos-arm64'   = @{ os = 'darwin'; arch = 'arm64'; exe = '' }
    'linux-x64'     = @{ os = 'linux'; arch = 'amd64'; exe = '' }
    'linux-arm64'   = @{ os = 'linux'; arch = 'arm64'; exe = '' }
}
$Platform = @($Platform | ForEach-Object { $_ -split ',' }) # "pwsh -File" passes a,b as one word
foreach ($p in $Platform) { if (-not $targets.ContainsKey($p)) { throw "unknown platform $p; known: $($targets.Keys -join ', ')" } }

# "docker --version" says which build of this repository it is.
$build = 'dev'
if ($PackageVersion -ne 'dev') {
    if ($PackageVersion -notmatch "^$([regex]::Escape($source.version))-(\d+)$") { throw "the package version must be $($source.version)-<number> or dev" }
    $build = $matches[1]
}
$cliVersion = "$($source.cli.version)+bacon.$build"

if (Test-Path $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Force $work, $dist | Out-Null

Write-Output '::group::Toolchain'
go version
$have = [version]((go env GOVERSION) -replace '^go', '' -replace '[^\d.].*$', '')
if ($have -lt [version]$source.go) {
    # Releases are built by the workflow, which installs the right one.
    $msg = "upstream builds with Go $($source.go); this is $have"
    if ($env:GITHUB_ACTIONS) { throw $msg }
    Write-Warning "$msg. Fine for trying, not for a release."
}
Write-Output '::endgroup::'

# Fetched by commit, so git checks what it gets.
function Get-Source([string] $name) {
    $s = $source.$name
    $dir = Join-Path $work $name
    Write-Output "  $name $($s.version) ($($s.commit))"
    git init -q $dir
    git -C $dir config core.autocrlf false
    git -C $dir fetch -q --depth 1 $s.repository $s.commit
    git -C $dir -c advice.detachedHead=false checkout -q FETCH_HEAD
    foreach ($p in Get-ChildItem (Join-Path $PSScriptRoot "patches/$name") -Filter *.patch -ErrorAction SilentlyContinue | Sort-Object Name) {
        Write-Output "    $($p.Name)"
        git -C $dir apply $p.FullName
    }
}

Write-Output '::group::Source'
'cli', 'compose', 'buildx' | ForEach-Object { Get-Source $_ }
# The CLI keeps its module file under another name, for its own build.
Copy-Item (Join-Path $work 'cli/vendor.mod') (Join-Path $work 'cli/go.mod')
Copy-Item (Join-Path $work 'cli/vendor.sum') (Join-Path $work 'cli/go.sum')
# compose has no copies of its dependencies. Fetch them once, checked against
# its go.sum, for all platforms and for their licenses.
Push-Location (Join-Path $work 'compose')
try { go mod vendor } finally { Pop-Location }
# The time of the commit, so that a build of the same sources says the same.
$env:TZ = 'UTC'
$built = git -C (Join-Path $work 'cli') log -1 --format=%cd --date=format-local:%Y-%m-%dT%H:%M:%SZ
Write-Output '::endgroup::'

$programs = @(
    @{
        name = 'cli'; main = './cmd/docker'; out = 'bacon-docker'; tags = 'grpcnotrace'
        flags = @(
            "-X github.com/docker/cli/cli/version.Version=$cliVersion",
            "-X github.com/docker/cli/cli/version.GitCommit=$($source.cli.commit.Substring(0, 7))",
            "-X github.com/docker/cli/cli/version.BuildTime=$built",
            '-X "github.com/docker/cli/cli/version.PlatformName=Docker CLI for bacon"'
        )
    },
    @{
        name = 'compose'; main = './cmd'; out = 'cli-plugins/docker-compose'; tags = ''
        flags = @("-X github.com/docker/compose/v5/internal.Version=v$($source.compose.version)")
    },
    @{
        name = 'buildx'; main = './cmd/buildx'; out = 'cli-plugins/docker-buildx'; tags = ''
        flags = @(
            "-X github.com/docker/buildx/version.Version=v$($source.buildx.version)",
            "-X github.com/docker/buildx/version.Revision=$($source.buildx.commit)",
            '-X github.com/docker/buildx/version.Package=github.com/docker/buildx'
        )
    }
)

# Copies the license and notice files of a program and of the modules in it.
function Copy-Licenses([string] $name, [string] $to) {
    $src = Join-Path $work $name
    New-Item -ItemType Directory -Force $to | Out-Null
    foreach ($f in 'LICENSE', 'NOTICE') {
        if (Test-Path (Join-Path $src $f)) { Copy-Item (Join-Path $src $f) (Join-Path $to "$f.txt") }
    }
    $vendor = Join-Path $src 'vendor'
    $n = 0
    foreach ($f in Get-ChildItem $vendor -Recurse -File | Where-Object { $_.Name -match '^(LICEN[SC]E|COPYING|NOTICE|PATENTS)([.-].*)?$' }) {
        $rel = [IO.Path]::GetRelativePath($vendor, $f.DirectoryName)
        $d = Join-Path $to "modules/$rel"
        New-Item -ItemType Directory -Force $d | Out-Null
        Copy-Item $f.FullName (Join-Path $d $f.Name)
        $n++
    }
    if ($n -lt 20) { throw "only $n license files of modules in $name" }
}

$env:CGO_ENABLED = '0'
$env:GOFLAGS = '-mod=vendor'
$env:GOTOOLCHAIN = 'local' # never another Go than the one that was checked
$host_ = "$(go env GOHOSTOS)/$(go env GOHOSTARCH)"
foreach ($p in $Platform) {
    $t = $targets[$p]
    $name = "docker-$PackageVersion-$p"
    $pkg = Join-Path $dist $name
    if (Test-Path $pkg) { Remove-Item -Recurse -Force $pkg }
    New-Item -ItemType Directory -Force (Join-Path $pkg 'cli-plugins') | Out-Null

    Write-Output "::group::Build ($p)"
    $env:GOOS = $t.os
    $env:GOARCH = $t.arch
    foreach ($g in $programs) {
        $out = Join-Path $pkg "$($g.out)$($t.exe)"
        Push-Location (Join-Path $work $g.name)
        try {
            go build -trimpath -buildvcs=false -tags $g.tags -ldflags "-s -w $($g.flags -join ' ')" -o $out $g.main
        } finally { Pop-Location }
        Write-Output ("  {0,-28} {1,6:N1} MB" -f "$($g.out)$($t.exe)", ((Get-Item $out).Length / 1MB))
    }
    Write-Output '::endgroup::'

    if ("$($t.os)/$($t.arch)" -eq $host_) {
        Write-Output "::group::Check ($p)"
        # In a configuration of its own: the plugins are found beside the
        # command, and nothing of the user's is read.
        $env:DOCKER_CONFIG = Join-Path $work 'config'
        $env:DOCKER_HOST = $null
        $env:DOCKER_CONTEXT = $null
        $docker = Join-Path $pkg "bacon-docker$($t.exe)"
        $version = & $docker --version
        Write-Output $version
        if ($version -notlike "*$cliVersion*") { throw "docker --version does not say $cliVersion" }
        $help = (& $docker --help) -join "`n"
        if ($help -notlike '*built for bacon*') { throw 'docker --help does not say whose build this is' }
        if ($help -match '(?m)^\s+(swarm|service|stack|node|secret|config|plugin|checkpoint)\*?\s') { throw "docker --help lists a command that should be left out: $($matches[1])" }
        foreach ($c in 'run', 'ps', 'images', 'compose', 'buildx', 'context', 'volume', 'network') {
            if ($help -notmatch "(?m)^\s+$c\*?\s") { throw "docker --help does not list $c" }
        }
        $endpoint = & $docker context inspect default --format '{{.Endpoints.docker.Host}}'
        if ($endpoint -ne 'tcp://127.0.0.1:2375') { throw "the default host is $endpoint" }
        & $docker compose version
        & $docker buildx version
        $drivers = (& $docker buildx create --help) -join ' '
        if ($drivers -match 'kubernetes') { throw 'buildx still has the kubernetes driver' }
        if (((& $docker buildx --help) -join "`n") -match '(?m)^\s+policy\s') { throw 'buildx still has the policy commands' }
        $build = (& $docker buildx build --help) -join ' '
        foreach ($o in '--attest', '--provenance', '--sbom', '--policy') {
            if ($build -notlike "*$o *") { throw "buildx build has no $o" }
        }
        $PSNativeCommandUseErrorActionPreference = $false
        & $docker swarm init *> $null
        if ($LASTEXITCODE -eq 0) { throw 'docker swarm still exists' }
        # Without bacon serve, as on the machines that build releases, the
        # command says what it is and what to start.
        $said = (& $docker ps 2>&1 | Out-String)
        if ($LASTEXITCODE -ne 0) {
            if ($said -notlike '*build for bacon*bacon serve*') { throw "docker ps without bacon serve says only: $said" }
            Write-Output ($said.Trim() -split '\r?\n' | Select-Object -Skip 1 | ForEach-Object { "  $_" })
        }
        $PSNativeCommandUseErrorActionPreference = $true
        # As "docker", through a link beside it: the way it is installed.
        $link = Join-Path $pkg "docker$($t.exe)"
        New-Item -ItemType HardLink -Path $link -Target $docker | Out-Null
        try {
            if ((& $link --version) -ne $version) { throw 'the link named docker is another program' }
            & $link compose version | Out-Null
        } finally { Remove-Item $link }
        Remove-Item Env:DOCKER_CONFIG
        Write-Output '::endgroup::'
    }

    $licenses = Join-Path $pkg 'licenses'
    foreach ($g in $programs) { Copy-Licenses $g.name (Join-Path $licenses $g.name) }
    Copy-Item (Join-Path $root 'LICENSE') (Join-Path $licenses 'patches-LICENSE.txt')
    Copy-Item (Join-Path $PSScriptRoot 'NOTICE') (Join-Path $licenses 'NOTICE.txt')
    if ($t.os -eq 'windows') {
        Compress-Archive -Force -Path (Join-Path $pkg '*') -DestinationPath (Join-Path $dist "$name.zip")
    } else {
        # tar keeps the mark that a file is a program; a zip made here would not.
        tar -czf (Join-Path $dist "$name.tar.gz") -C $pkg .
    }
}
Remove-Item Env:GOOS, Env:GOARCH
Get-ChildItem $dist -File -Filter "docker-$PackageVersion-*" | Get-FileHash | Format-Table @{ n = 'File'; e = { Split-Path -Leaf $_.Path } }, Hash
