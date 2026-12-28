param([ValidateSet('Lichess')][string]$Edition='Lichess',[switch]$Capture,[switch]$AudioTest)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$root=$env:DEVKITPRO
if(!$root -or !(Test-Path (Join-Path $root 'devkitARM\bin\arm-none-eabi-g++.exe'))){$root='C:\devkitPro'}
$cc=Join-Path $root 'devkitARM\bin\arm-none-eabi-g++.exe'
$tool=Join-Path $root 'tools\bin\3dsxtool.exe'
if(!(Test-Path $cc) -or !(Test-Path $tool)){throw 'Install devkitPro with 3ds-dev first.'}
New-Item -ItemType Directory -Force build,builds | Out-Null
$defs=Get-Content source/edition.hpp -Raw
$Version=[regex]::Match($defs,'#define C3_VERSION "([^"]+)"').Groups[1].Value
$app=[regex]::Match($defs,'#define C3_APP "([^"]+)"').Groups[1].Value
if(!$Version -or !$app){throw 'Missing release identity'}
$name="$app-Lichess"
$product=$app
$title=$app
$description=$app
if($Capture){
    if($AudioTest){throw 'Choose one test target.'}
    & ./tools/test-board.ps1 -LichessOnly:($Edition -eq 'Lichess')
    return
}
$source=if($AudioTest){'tests\audio_3ds.cpp'}else{'source\main.cpp'}
$elf=if($AudioTest){'build\audio-test.elf'}else{"build\$name.elf"}
$flags=@('-march=armv6k','-mtune=mpcore','-mfloat-abi=hard','-mtp=soft',
 '-O2','-Wall','-Wextra','-std=gnu++17','-fno-rtti','-fno-exceptions',
 '-mword-relocations','-ffunction-sections','-fdata-sections','-D__3DS__',
 "-I$root\libctru\include","-I$root\portlibs\3ds\include",'-DCURL_STATICLIB',$source,'source\opendsp.S','-specs=3dsx.specs',
 '-Wl,--gc-sections,-z,noexecstack',"-L$root\libctru\lib",'-lcitro2d','-lcitro3d',"-L$root\portlibs\3ds\lib",'-lcurl','-lmbedtls','-lmbedx509','-lmbedcrypto','-lz','-ljansson','-lctru','-lm','-o',$elf)
if($Edition -eq 'Lichess'){$flags+='-DC3_LICHESS_ONLY=1'}
. ./tools/qr-build.ps1
$flags=@(Build-ChessQrObjects $root)+@(Build-StockfishObjects $root)+$flags
& $cc @flags
if($LASTEXITCODE){throw 'Compilation failed.'}
$out=if($AudioTest){"build\audio-test.3dsx"}else{"builds\$product-$Version.3dsx"}
if($AudioTest){
    & $tool $elf $out
}else{
    $smdh=Join-Path $root 'tools\bin\smdhtool.exe'
    & $smdh --create $title $description $app assets/Chess3DS-48.png "build/$name.smdh" assets/Chess3DS-24.png
    if($LASTEXITCODE){throw 'Icon generation failed.'}
    $rom=if(Test-Path "romfs/puzzles.bin"){"romfs"}else{"build/tactics/romfs"}
    if(!(Test-Path "$rom/puzzles.bin")){throw "Run node tools/import-puzzles.cjs before packaging the game."}
    $entries=@(Get-ChildItem -LiteralPath $rom -Force)
    if($entries.Count -ne 1 -or $entries[0].Name -ne 'puzzles.bin' -or ($entries[0].Attributes -band [IO.FileAttributes]::ReparsePoint)){
        throw 'RomFS must contain only the offline puzzle bank.'
    }
    & $tool $elf $out "--smdh=build/$name.smdh" --romfs=$rom
}
if($LASTEXITCODE){throw '3DSX conversion failed.'}
if(!$AudioTest){
    & node tools/normalize-diagnostics.cjs $out
    if($LASTEXITCODE){throw 'Unexpected debug path in package'}
    & node tools/check-release.cjs --binaries $out
    if($LASTEXITCODE){throw 'Release audit failed'}
}
Write-Host "Built $out"
