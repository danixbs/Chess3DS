function Build-ChessQrObjects([string]$root) {
    $gcc=Join-Path $root 'devkitARM\bin\arm-none-eabi-gcc.exe'
    foreach($src in Get-ChildItem source/vendor -Recurse -Filter *.c) {
        $obj="build/qr-$($src.BaseName).o"
        & $gcc -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mword-relocations -O2 -std=gnu11 -ffunction-sections -fdata-sections -c (Resolve-Path -LiteralPath $src.FullName -Relative) -o $obj
        if ($LASTEXITCODE) {throw "QR compilation failed $src"}
        $obj
    }
}
function Build-StockfishObjects([string]$root) {
    $cpp=Join-Path $root 'devkitARM\bin\arm-none-eabi-g++.exe'
    $folder='source/vendor/stockfish'
    $headers=Get-ChildItem "tools/qr-build.ps1","$folder/*.h","$folder/*.inc","source/stockfish.hpp" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    foreach($src in Get-ChildItem "$folder/*.cpp") {
        $obj="build/sf8-$($src.BaseName).o"
        if (!(Test-Path $obj) -or (Get-Item $obj).LastWriteTime -lt $src.LastWriteTime -or (Get-Item $obj).LastWriteTime -lt $headers.LastWriteTime) {
            & $cpp -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mword-relocations -O2 -std=gnu++17 -DNDEBUG -fno-exceptions -fno-rtti -fno-strict-aliasing -ffunction-sections -fdata-sections -c (Resolve-Path -LiteralPath $src.FullName -Relative) -o $obj
            if ($LASTEXITCODE) {throw "Stockfish compilation failed $src"}
        }
        $obj
    }
}
