param([string]$Root='C:\OFBuild')
$ErrorActionPreference='Stop'
$zip="$Root\mac1372.zip"
if((Get-FileHash $zip).Hash -ne '7A26FF8E54C402A71111373DF125BD4CDF0A9AEC55BAE3DBEBE593740D28760C'){throw 'Unexpected MAC SDK'}
$cmake="$env:ProgramFiles\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake"
$env:Path="$Root\msys64\ucrt64\bin;$cmake\CMake\bin;$cmake\Ninja;$env:Path"
$env:TEMP=$env:TMP=$env:TMPDIR=$Root
Push-Location $Root
try {
 New-Item mac-src -ItemType Directory -Force | Out-Null
 tar -xf $zip -C mac-src
 cmake -S mac-src -B mac-build -G Ninja -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED=OFF -DBUILD_UTIL=ON
 if($LASTEXITCODE){throw 'MAC configure failed'}
 cmake --build mac-build --target macutil -j 4
 if($LASTEXITCODE){throw 'MAC build failed'}
 strip --strip-unneeded mac-build/MAC.exe
 if($LASTEXITCODE){throw 'strip failed'}
}finally{Pop-Location}
