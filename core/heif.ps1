param([string]$Root='C:\OFBuild')
$ErrorActionPreference='Stop'
$cmake="$env:ProgramFiles\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake"
$prefix="$Root\msys64\ucrt64"
$env:Path="$prefix\bin;$cmake\CMake\bin;$cmake\Ninja;$env:Path"
$src="$Root\mingw-w64-libheif\libheif-1.23.7"
$build="$Root\heif-lean"
$env:TEMP=$env:TMP=$env:TMPDIR=$Root
Push-Location $Root
cmake --fresh -DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON -S $src -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ "-DCMAKE_PREFIX_PATH=$prefix" -DBUILD_SHARED_LIBS=ON -DBUILD_TESTING=OFF -DBUILD_DOCUMENTATION=OFF -DENABLE_PLUGIN_LOADING=OFF -DWITH_EXAMPLES=OFF -DWITH_GDK_PIXBUF=OFF -DWITH_X264=OFF -DWITH_OpenH264_DECODER=OFF -DWITH_AOM_DECODER=OFF -DWITH_AOM_ENCODER=OFF -DWITH_LIBDE265=ON -DWITH_X265=ON
Pop-Location
if($LASTEXITCODE){throw "cmake failed $LASTEXITCODE"}
cmake --build $build --target heif -j 12
if($LASTEXITCODE){throw 'libheif failed'}


Copy-Item "$PSScriptRoot\still.cpp" "$build\still.cpp" -Force
g++ -Os -s -std=c++17 -municode "$build\still.cpp" "-L$build\libheif" -lheif -lpng16 -o "$build\still.exe"
if($LASTEXITCODE){throw 'still helper failed'}
strip --strip-unneeded "$build\libheif\libheif.dll"
if($LASTEXITCODE){throw 'strip failed'}

