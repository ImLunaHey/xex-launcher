$ErrorActionPreference = "SilentlyContinue"

$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$outputDirectory = Join-Path $projectRoot "build"
$outputPath = Join-Path $outputDirectory "windows-toolchain-audit.json"
New-Item -ItemType Directory -Force -Path $outputDirectory | Out-Null

function Resolve-Executable([string] $name) {
    $command = Get-Command $name -ErrorAction SilentlyContinue
    if ($null -ne $command) { return $command.Source }
    return $null
}

function Resolve-XdkExecutable([string] $name, [string[]] $roots) {
    foreach ($root in $roots) {
        $match = Get-ChildItem -LiteralPath $root -Filter $name -File -Recurse -ErrorAction SilentlyContinue |
            Select-Object -First 1 -ExpandProperty FullName
        if ($match) { return $match }
    }
    return $null
}

$commonSdkRoots = @(
    $env:XEDK,
    $env:XDK,
    "C:\Program Files (x86)\Microsoft Xbox 360 SDK",
    "C:\Program Files\Microsoft Xbox 360 SDK",
    "C:\Program Files (x86)\Microsoft Xbox 360 SDK\bin\win32",
    "C:\Program Files\Microsoft Xbox 360 SDK\bin\win32"
) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -Unique

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$visualStudio = @()
if (Test-Path $vswhere) {
    $visualStudio = & $vswhere -all -products * -format json | ConvertFrom-Json
}

$registryMatches = @()
$registryRoots = @(
    "HKLM:\SOFTWARE\Microsoft\Xbox",
    "HKLM:\SOFTWARE\WOW6432Node\Microsoft\Xbox",
    "HKLM:\SOFTWARE\Microsoft\Microsoft SDKs\Xbox",
    "HKLM:\SOFTWARE\WOW6432Node\Microsoft\Microsoft SDKs\Xbox"
)
foreach ($registryRoot in $registryRoots) {
    if (Test-Path $registryRoot) {
        $registryMatches += Get-ItemProperty $registryRoot | Select-Object PSPath, InstallPath, ProductVersion
    }
}

$result = [ordered]@{
    timestamp = (Get-Date).ToString("o")
    computer = $env:COMPUTERNAME
    architecture = $env:PROCESSOR_ARCHITECTURE
    projectRoot = $projectRoot
    sdkRoots = @($commonSdkRoots)
    registry = @($registryMatches)
    executables = [ordered]@{
        msbuild = Resolve-Executable "msbuild.exe"
        devenv = Resolve-Executable "devenv.exe"
        cl = Resolve-Executable "cl.exe"
        imagexex = Resolve-Executable "imagexex.exe"
        xextool = Resolve-Executable "xextool.exe"
        xbcp = Resolve-Executable "xbcp.exe"
    }
    xdkExecutables = [ordered]@{
        cl = Resolve-XdkExecutable "cl.exe" $commonSdkRoots
        link = Resolve-XdkExecutable "link.exe" $commonSdkRoots
        imagexex = Resolve-XdkExecutable "imagexex.exe" $commonSdkRoots
        xbcp = Resolve-XdkExecutable "xbcp.exe" $commonSdkRoots
    }
    setupScripts = @($commonSdkRoots | ForEach-Object {
        Get-ChildItem -LiteralPath $_ -File -Recurse -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -match '(?i)(setenv|xdk).*\.(cmd|bat)$' } |
            Select-Object -ExpandProperty FullName
    } | Select-Object -Unique)
    visualStudio = @($visualStudio | Select-Object displayName, installationPath, installationVersion)
}

$result | ConvertTo-Json -Depth 6 | Set-Content -Encoding UTF8 $outputPath
Write-Host "Audit written to $outputPath"
