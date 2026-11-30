# Publishes a release of the rewrite on the public repo (OpenVSRO/OpenVSRO).
#
#   powershell -ExecutionPolicy Bypass -File Tools\Release\release.ps1 [-Version v0.0.2] [-Build] [-Clean] [-Binaries] [-DryRun]
#
# Version: -Version if given, else a vX.Y.Z tag on the private HEAD, else the highest vX.Y.Z of the public releases
# and the local tags with the patch number + 1 (v0.0.1 when there is none). The tag is set on the private HEAD and
# pushed to the private remote; the public release gets the same tag on the public default branch HEAD.
#
# Assets: none by default (GitHub adds the source archives). -Binaries attaches build\bin (exe + manifest zip, pdb
# zip). The binaries hold the constants generated from the original exes (security, certify and silk keys; see
# .gitignore), so -Binaries publishes them. -Build runs the normal (LTCG) build of the servers first, -Clean before it.
param(
    [string]$Version,
    [switch]$Build,
    [switch]$Clean,
    [switch]$Binaries,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'

$PublicRepo = 'OpenVSRO/OpenVSRO'
$PrivateRemote = 'private'
$Root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$Gh = (Get-Command gh -ErrorAction SilentlyContinue).Source
if (-not $Gh) { $Gh = 'C:\Program Files\GitHub CLI\gh.exe' }
if (-not (Test-Path $Gh)) { throw 'GitHub CLI (gh) not found' }

function Git { $ErrorActionPreference = 'Continue'; & git.exe -C $Root @args; if ($LASTEXITCODE) { throw "git $args failed" } }
function Gh { $ErrorActionPreference = 'Continue'; & $Gh @args; if ($LASTEXITCODE) { throw "gh $args failed" } }
function SemVer([string]$Tag) {
    if ($Tag -match '^v(\d+)\.(\d+)\.(\d+)$') { return [version]"$($Matches[1]).$($Matches[2]).$($Matches[3])" }
    return $null
}

# version
$Head = (Git rev-parse HEAD)
if (-not $Version) {
    $Version = Git tag --points-at HEAD | Where-Object { SemVer $_ } | Sort-Object { SemVer $_ } | Select-Object -Last 1
}
if (-not $Version) {
    $Known = @(Git tag) + @(Gh release list --repo $PublicRepo --limit 1000 --json tagName --jq '.[].tagName')
    $Last = $Known | Where-Object { SemVer $_ } | Sort-Object { SemVer $_ } | Select-Object -Last 1
    if ($Last) { $v = SemVer $Last; $Version = "v$($v.Major).$($v.Minor).$($v.Build + 1)" } else { $Version = 'v0.0.1' }
}
if (-not (SemVer $Version)) { throw "version '$Version' is not vX.Y.Z" }
& cmd /c "`"$Gh`" release view $Version --repo $PublicRepo >nul 2>&1"
if ($LASTEXITCODE -eq 0) { throw "public release $Version already exists" }
$Dirty = Git status --porcelain --untracked-files=no
Write-Host "release $Version from private $($Head.Substring(0, 8))$(if ($Dirty) { ' (working tree has changes)' })"

# build
if ($Build) {
    $Targets = 'servers gameserver'
    if ($Clean) { $Targets = "clean $Targets" }
    Write-Host "nmake $Targets"
    if (-not $DryRun) {
        & cmd /c "cd /d `"$Root`" && call toolchain\env.cmd && nmake /nologo $Targets"
        if ($LASTEXITCODE) { throw 'build failed' }
    }
}

# assets
$Assets = @()
if ($Binaries) {
    $Bin = Join-Path $Root 'build\bin'
    $Exes = @(Get-ChildItem $Bin -Filter *.exe)
    if (-not $Exes) { throw 'build\bin has no exe; use -Build' }
    $HeadTime = [DateTimeOffset]::FromUnixTimeSeconds([long](Git log -1 --format=%ct)).LocalDateTime
    $Old = $Exes | Where-Object { $_.LastWriteTime -lt $HeadTime }
    if ($Old -and -not $Build) { Write-Warning "older than HEAD: $($Old.Name -join ', ') (use -Build)" }
    $Out = Join-Path $Root "build\release\$Version"
    if (Test-Path $Out) { Remove-Item -Recurse -Force $Out }
    New-Item -ItemType Directory $Out | Out-Null
    $Zip = Join-Path $Out "OpenSro-$Version-win32.zip"
    $PdbZip = Join-Path $Out "OpenSro-$Version-pdb.zip"
    Compress-Archive -Path (@($Exes.FullName) + @(Get-ChildItem $Bin -Filter *.manifest).FullName) -DestinationPath $Zip
    Compress-Archive -Path (Get-ChildItem $Bin -Filter *.pdb).FullName -DestinationPath $PdbZip
    $Assets = @($Zip, $PdbZip)
    Write-Host "assets: $($Assets | ForEach-Object { Split-Path $_ -Leaf })"
}

if ($DryRun) { Write-Host 'dry run: no tag, no release'; return }

# tag on the private HEAD
if (-not (Git tag --points-at HEAD | Where-Object { $_ -eq $Version })) { Git tag $Version HEAD }
Git push $PrivateRemote "refs/tags/$Version"

# public release on the default branch HEAD
$Branch = Gh repo view $PublicRepo --json defaultBranchRef --jq .defaultBranchRef.name
Gh release create $Version @Assets --repo $PublicRepo --target $Branch --title $Version --generate-notes
Write-Host "https://github.com/$PublicRepo/releases/tag/$Version"
