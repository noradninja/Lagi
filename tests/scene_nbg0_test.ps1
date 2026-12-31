$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
$scratch=Join-Path ([IO.Path]::GetTempPath()) ('lagi-nbg0-'+[guid]::NewGuid())
New-Item -ItemType Directory $scratch | Out-Null
# Swizzle syntax is the only adaptation; execute the production shader math.
$shader=(Get-Content -Raw "$repo/shaders/scene_nbg0.cginc").Replace('.xy','.xy()').Replace('.zw','.zw()')
[IO.File]::WriteAllText("$scratch/scene_shader.inc",$shader)
$pipeline=Get-Content -Raw "$repo/src/platform/vita/neptune_scene_nbg0.inc"
if($pipeline.Contains('setStochastic(')){throw 'NBG0 must not use stochastic sampling'}
foreach($filter in 'Min','Mag') {
    if(!$pipeline.Contains("sceGxmTextureSet${filter}Filter(&g_sceneNbg0Texture,SCE_GXM_TEXTURE_FILTER_POINT)")){throw 'Decoded NBG0 native point filtering missing'}
}
$renderer=Get-Content -Raw "$repo/src/platform/vita/neptune_renderer.cpp"
$sky=$renderer.IndexOf('if (!spriteComposite) drawSceneVdp2Background();')
$middle=$renderer.IndexOf('if (!spriteComposite && g_sceneNbg0.betweenRbgAndSprites')
$sprites=$renderer.IndexOf('Vdp1UiPass::Background, &vdp1UiSpriteSlot')
if($sky -lt 0 -or $middle -le $sky -or $sprites -le $middle -or !$renderer.Contains('!g_sceneNbg0.betweenRbgAndSprites;')){throw 'NBG0 middle pass order or late exclusion changed'}
& cl /nologo /EHsc /std:c++17 "/I$repo/include" "/I$scratch" "$PSScriptRoot/scene_nbg0_test.cpp" "/Fe:$scratch/test.exe" "/Fo:$scratch/test.obj"
if($LASTEXITCODE -ne 0){throw 'NBG0 host fixture compile failed'}
& "$scratch/test.exe"
if($LASTEXITCODE -ne 0){throw 'NBG0 host fixture failed'}
