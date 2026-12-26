param([string]$ScratchRoot = "../guest-runtime-host")
$ErrorActionPreference="Stop"
$repo=Split-Path $PSScriptRoot -Parent
$scratch=[IO.Path]::GetFullPath((Join-Path $repo $ScratchRoot))
New-Item -ItemType Directory -Force $scratch | Out-Null
$memory="$repo/tools/guest_runtime/src/lagi_guest_memory.cpp"
$cpu="$repo/tools/guest_runtime/src/lagi_guest_sh2.cpp"
$call="$repo/tools/guest_runtime/src/lagi_guest_call.cpp"
$record="$repo/tools/guest_runtime/src/lagi_guest_record.cpp"
$self="$repo/tools/guest_runtime/src/lagi_guest_selftest.cpp"
function Build-Run([string]$name,[string[]]$sources,[switch]$ReleaseAssertionsOff,[switch]$CompileOnly) {
    $flags=@("/nologo","/std:c++20","/O2","/W4","/EHsc","/I$repo/tools/guest_runtime/include","/Fe:$name.exe")
    if($ReleaseAssertionsOff){$flags+="/DNDEBUG"}
    & cl @flags @sources
    if($LASTEXITCODE){throw "$name compile failed"}
    if(!$CompileOnly){
        & ".\$name.exe"
        if($LASTEXITCODE){throw "$name failed"}
        Write-Output "PASS: $name"
    }
}
Push-Location $scratch
try {
    Build-Run guest_memory @("$repo/tests/guest_memory_test.cpp",$memory)
    Build-Run guest_sh2 @("$repo/tests/guest_sh2_test.cpp",$memory,$cpu)
    Build-Run guest_call @("$repo/tests/guest_call_test.cpp",$memory,$cpu,$call)
    Build-Run guest_record @("$repo/tests/guest_record_test.cpp",$memory,$cpu,$call,$record)
    Build-Run guest_selftest @("$repo/tests/guest_selftest_test.cpp",$memory,$cpu,$call,$record,$self) -ReleaseAssertionsOff
    Build-Run guest_probe @("$repo/tools/guest_runtime/guest_probe.cpp",$memory,$cpu,$call) -CompileOnly
    & python "$repo/tests/guest_probe_test.py" "$scratch/guest_probe.exe"
    if($LASTEXITCODE){throw "guest probe CLI test failed"}
} finally { Pop-Location }
