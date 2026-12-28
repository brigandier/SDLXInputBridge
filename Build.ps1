[CmdletBinding()]
param(
    [ValidateSet('x86', 'x64')][string]$Architecture = 'x86',
    [ValidateSet('1.3', '1.4', '9.1.0')][string]$XInputVersion = '1.3',
    [string]$SdlSource,
    [string]$BuildDirectory,
    [switch]$Persona5Royal,
    [switch]$Transformed,
    [switch]$OrdinalOnly,
    [switch]$DualSenseRumble,
    [string]$ProductVersion = '1.0.3-beta.1',
    [switch]$Persona5AutoFind,
    [string]$MinHookSource,
    [Alias('Profile')][ValidateNotNullOrEmpty()][string]$GameProfile
)

$ErrorActionPreference = 'Stop'

$personaAutoFindExplicit = $PSBoundParameters.ContainsKey('Persona5AutoFind')
$legacyProfile = if ($Transformed) { 'transformed' }
if ($Persona5Royal -or ($Persona5AutoFind -and !$GameProfile)) {
    if ($legacyProfile) { throw 'Select one profile shortcut to choose the target ABI.' }
    $legacyProfile = 'persona5-royal'
}
if ($GameProfile) { $GameProfile = $GameProfile.ToLowerInvariant() }
if ($GameProfile -and $legacyProfile -and $GameProfile -ne $legacyProfile) {
    throw 'Select one profile shortcut to choose the target ABI.'
}
if (!$GameProfile) {
    $GameProfile = if ($legacyProfile) { $legacyProfile } else { 'auto' }
}

$profiles = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'src/profiles/profiles.json') -Raw |
    ConvertFrom-Json
if ($GameProfile -notin @('auto', 'generic')) {
    $definition = $profiles.PSObject.Properties[$GameProfile]
    if (!$definition) {
        $available = $profiles.PSObject.Properties.Name -join ', '
        throw "Unknown profile '$GameProfile'. Choose auto, generic, $available."
    }
    $required = $definition.Value
    if (($PSBoundParameters.ContainsKey('Architecture') -and $Architecture -ne $required.architecture) -or
        ($PSBoundParameters.ContainsKey('XInputVersion') -and $XInputVersion -ne $required.xinput)) {
        throw "Profile '$GameProfile' requires Windows $($required.architecture) and XInput $($required.xinput)."
    }
    $Architecture = $required.architecture
    $XInputVersion = $required.xinput
}

$personaTarget = $profiles.'persona5-royal'
$Persona5Royal = $GameProfile -ne 'generic' -and
    $Architecture -eq $personaTarget.architecture -and $XInputVersion -eq $personaTarget.xinput
if ($Persona5AutoFind -and !$Persona5Royal) {
    throw 'Persona Auto Find requires a build that includes the Persona profile.'
}
if ($GameProfile -in @('a-way-out', 'transformed')) {
    $OrdinalOnly = $true
}

if ($OrdinalOnly -and ($XInputVersion -eq '9.1.0' -or ($XInputVersion -eq '1.4' -and $Architecture -ne 'x64'))) {
    throw 'Ordinal-only exports support XInput 1.3 x86/x64 and 1.4 x64.'
}

function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Program exited with code $LASTEXITCODE."
    }
}

$cmake = (Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $cmake = & $vswhere -latest -products '*' -version '[17.0,18.0)' -find 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
    }
}
if (-not $cmake) {
    throw 'Install CMake or the CMake component of Visual Studio Build Tools 2022.'
}

if (-not $BuildDirectory) {
    $outputName = if ($XInputVersion -eq '1.3') { $Architecture } else { "$Architecture-$XInputVersion" }
    if ($GameProfile -ne 'auto') { $outputName += "-$GameProfile" }
    if ($Persona5AutoFind -and $personaAutoFindExplicit) { $outputName += '-auto-find' }
    if ($OrdinalOnly) { $outputName += '-ordinal-only' }
    if ($DualSenseRumble -or $GameProfile -eq 'transformed') { $outputName += '-dualsense-rumble' }
    $BuildDirectory = Join-Path $PSScriptRoot "build/$outputName"
}
$build = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($BuildDirectory)
$platform = if ($Architecture -eq 'x86') { 'Win32' } else { 'x64' }
$sdlTree = if ($SdlSource) { (Resolve-Path -LiteralPath $SdlSource).ProviderPath } else { '' }
$minHookTree = if ($MinHookSource) { (Resolve-Path -LiteralPath $MinHookSource).ProviderPath } else { '' }
$autoFindOption = 'AUTO'
if ($personaAutoFindExplicit) {
    $autoFindOption = if ($Persona5AutoFind) { 'ON' } else { 'OFF' }
}
$ordinalOption = if ($OrdinalOnly) { 'ON' } else { 'OFF' }
$dualSenseRumbleOption = if ($DualSenseRumble) { 'ON' } else { 'OFF' }
$dllName = 'xinput' + $XInputVersion.Replace('.', '_') + '.dll'
Invoke-Checked $cmake @(
    '-S', $PSScriptRoot, '-B', $build, '-G', 'Visual Studio 17 2022', '-A', $platform,
    "-DSDL_SOURCE_DIR=$sdlTree",
    "-DXINPUT_BRIDGE_VERSION=$XInputVersion", "-DXINPUT_BRIDGE_PROFILE=$GameProfile",
    "-DXINPUT_BRIDGE_ORDINAL_ONLY=$ordinalOption", "-DXINPUT_BRIDGE_DUALSENSE_RUMBLE=$dualSenseRumbleOption",
    "-DXINPUT_BRIDGE_PRODUCT_VERSION=$ProductVersion", "-DXINPUT_BRIDGE_PERSONA5_AUTOFIND=$autoFindOption",
    "-DMINHOOK_SOURCE_DIR=$minHookTree",
    '-DXINPUT_BRIDGE_PERSONA5_ROYAL=OFF', '-DXINPUT_BRIDGE_TRANSFORMED=OFF'
)
Invoke-Checked $cmake @('--build', $build, '--config', 'Release', '--parallel', '4')

$release = Join-Path $build 'Release'
$dll = Join-Path $release $dllName

Get-FileHash -LiteralPath $dll -Algorithm SHA256
