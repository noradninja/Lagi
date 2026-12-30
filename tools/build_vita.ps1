[CmdletBinding()]
param(
    [switch]$Diagnostics,
    [switch]$ConfigureOnly,
    [switch]$ForbiddenZone,
    [ValidateRange(1,128)][int]$Jobs=8
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root 'cmake-build-vita-production'
$compact='ON'
if ($Diagnostics) {
    $build=Join-Path $root 'cmake-build-vita-diagnostics'
    $compact='OFF'
}
$zone='OFF'
if ($ForbiddenZone) {
    $zone='ON'
    $build+='-forbidden-zone'
}
$originalPath=$env:Path
$originalSdk=$env:VITASDK
$originalCompiler=$env:PSP2CGC
try {
    if (!$env:VITASDK) {
        foreach ($sdk in @('C:\Dev\VitaSDK','E:\dev\VitaSDK')) {
            if (Test-Path -LiteralPath "$sdk\share\vita.toolchain.cmake") {
                $env:VITASDK=$sdk
                break
            }
        }
    }
    if (!$env:PSP2CGC) {
        foreach ($compiler in @('C:\Dev\sdk\host_tools\bin\psp2cgc.exe','E:\PSVITA\sdk\host_tools\bin\psp2cgc.exe')) {
            if (Test-Path -LiteralPath $compiler -PathType Leaf) {
                $env:PSP2CGC=$compiler
                break
            }
        }
    }
    if (!$env:VITASDK -or !(Test-Path -LiteralPath "$env:VITASDK\share\vita.toolchain.cmake")) {
        throw 'Set VITASDK to the VitaSDK installation directory.'
    }
    if (!$env:PSP2CGC -or !(Test-Path -LiteralPath $env:PSP2CGC -PathType Leaf)) {
        throw 'Set PSP2CGC to the full path of psp2cgc.exe.'
    }
    $env:Path="$env:VITASDK\bin;$originalPath"
    $sdkPath=$env:VITASDK.Replace('\','/')
    $options=@('-DCMAKE_BUILD_TYPE=Release',"-DVITASDK=$sdkPath",
        "-DCMAKE_TOOLCHAIN_FILE=$sdkPath/share/vita.toolchain.cmake",
        "-DLAGI_FORBIDDEN_ZONE:BOOL=$zone",
        "-DLAGI_FIELD_COMPACT_LOG:BOOL=$compact")
    cmake -S $root -B $build -G Ninja -C "$root/cmake/LagiProduction.cmake" @options
    if ($LASTEXITCODE) { throw 'Vita configuration failed.' }
    $cache=Get-Content -LiteralPath "$build/CMakeCache.txt"
    foreach ($setting in @('NATIVE_DEFER_BASE_STREAMS','FIELD_PERSISTENT_SLOTS','FIELD_PLACEMENT_PREP',
                           'TEXT_BANK_EXCHANGE','NATIVE_CLEAR_OVERLAP','FULLRES')) {
        if ($cache -notcontains "LAGI_$($setting):BOOL=ON") { throw "Missing production option $setting" }
    }
    if ($cache -notcontains "LAGI_FIELD_COMPACT_LOG:BOOL=$compact") { throw 'Unexpected field logging mode.' }
    if ($cache -notcontains "LAGI_FORBIDDEN_ZONE:BOOL=$zone") { throw 'Unexpected Forbidden Zone mode.' }
    if (!$ConfigureOnly) {
        cmake --build $build --target Lagi.vpk-vpk --parallel $Jobs
        if ($LASTEXITCODE) { throw 'Vita package build failed.' }
        Get-Item -LiteralPath "$build/Lagi.vpk"
    }
} finally {
    $env:Path=$originalPath
    $env:VITASDK=$originalSdk
    $env:PSP2CGC=$originalCompiler
}
