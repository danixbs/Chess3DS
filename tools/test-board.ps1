param([switch]$Live,[switch]$LichessOnly=$true)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$root=$env:DEVKITPRO
if(!$root -or !(Test-Path (Join-Path $root 'devkitARM\bin\arm-none-eabi-g++.exe'))){$root='C:\devkitPro'}
$cc=Join-Path $root 'devkitARM\bin\arm-none-eabi-g++.exe'
$tool=Join-Path $root 'tools\bin\3dsxtool.exe'
if(!(Test-Path $cc) -or !(Test-Path $tool)){throw 'Install devkitPro with 3ds-dev first.'}
New-Item -ItemType Directory -Force build,builds,build/board | Out-Null
$source='tests\board_device.cpp'
$variant='li'
$elf="build/board/rc-$variant.elf"
$flags=@('-march=armv6k','-mtune=mpcore','-mfloat-abi=hard','-mtp=soft',
 '-O2','-Wall','-Wextra','-std=gnu++17','-fno-rtti','-fno-exceptions',
 '-mword-relocations','-ffunction-sections','-fdata-sections','-D__3DS__',
 "-I$root\libctru\include","-I$root\portlibs\3ds\include",'-DCURL_STATICLIB',$source,'source\opendsp.S','-specs=3dsx.specs',
 '-Wl,--gc-sections,-z,noexecstack',"-L$root\libctru\lib",'-lcitro2d','-lcitro3d',"-L$root\portlibs\3ds\lib",'-lcurl','-lmbedtls','-lmbedx509','-lmbedcrypto','-lz','-ljansson','-lctru','-lm','-o',$elf)
$flags+='-DC3_LICHESS_ONLY=1'
if($Live){$flags+='-DBOARD_PUBLIC'}
. ./tools/qr-build.ps1
$flags=@(Build-ChessQrObjects $root)+@(Build-StockfishObjects $root)+$flags
& $cc @flags
if($LASTEXITCODE){throw 'Compilation failed.'}
& (Join-Path $root 'tools\bin\smdhtool.exe') --create "Chess3DS QA" "Board regression test" Chess3DS assets/Chess3DS-48.png "build/board/$variant.smdh" assets/Chess3DS-24.png
if($LASTEXITCODE){throw 'QA metadata failed'}
$rom=if(Test-Path "romfs/puzzles.bin"){"romfs"}else{"build/tactics/romfs"}
& $tool $elf "build/board/rc-$variant.3dsx" "--smdh=build/board/$variant.smdh" "--romfs=$rom"
if($LASTEXITCODE){throw 'QA conversion failed'}