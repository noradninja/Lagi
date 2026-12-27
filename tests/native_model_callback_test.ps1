param([string]$ScratchRoot = "../native-model-callback-host")
$ErrorActionPreference = "Stop"
$repo = Split-Path $PSScriptRoot -Parent
$scratch = [IO.Path]::GetFullPath((Join-Path $repo $ScratchRoot))
New-Item -ItemType Directory -Force $scratch | Out-Null
$source = "$repo/tests/native_model_callback_test.cpp"
$flags = @("/nologo","/std:c++20","/O2","/W4","/EHsc","/I$repo/include")
Push-Location $scratch
try {
    & cl @flags $source /Fe:native_model_callback.exe
    if($LASTEXITCODE) { throw "native callback fixture failed to compile" }
    & .\native_model_callback.exe
    if($LASTEXITCODE) { throw "native callback fixture failed" }
    foreach($failure in @("WRONG","NULL")) {
        # A successful compiler exit here is a regression.
        $result = & cl @flags "/DLAGI_TEST_${failure}_NATIVE_HANDLER" /c $source "/Fo:negative_${failure}.obj" 2>&1
        $code = $LASTEXITCODE
        $expected = if($failure -eq "WRONG") { "native model handler signature mismatch" } else { "native model handler must exist" }
        if($code -eq 0 -or !($result -match [regex]::Escape($expected))) {
            throw "negative $failure fixture did not fail for the expected reason: $result"
        }
    }
    Write-Output "PASS: native one/two-argument forwarding, base-pointer adjustment and compile-time rejections"
} finally { Pop-Location }
