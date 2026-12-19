param([string]$Root='C:\OFBuild',[string]$Target="$PSScriptRoot\..\Engine")
$ErrorActionPreference='Stop'
$prefix="$Root\msys64\ucrt64"
$built="$Root\build\install\bin"
$bin=Join-Path $Target 'bin'
$licenses=Join-Path $bin 'licenses'
New-Item $licenses -ItemType Directory -Force|Out-Null
Copy-Item "$Root\ffmpeg-8.1.4\COPYING.GPLv3" "$Target\LICENSE"
Copy-Item "$Root\build\configure-summary.txt" "$licenses\components.txt"
Copy-Item "$PSScriptRoot\notices\*.txt" $licenses
Copy-Item "$PSScriptRoot\build.sh" $licenses
$queue=[Collections.Generic.Queue[string]]::new()
Copy-Item "$PSScriptRoot\heif.ps1","$PSScriptRoot\still.cpp" $licenses
Copy-Item "$Root\mingw-w64-libheif\libheif-1.23.7\COPYING" "$licenses\libheif-COPYING.txt"
Copy-Item "$PSScriptRoot\mac.ps1" $licenses
Copy-Item "$Root\mac-src\License.txt" "$licenses\Monkey-Audio-LICENSE.txt"
$queue.Enqueue('MAC.exe')
$queue.Enqueue('resvg.exe');$queue.Enqueue('still.exe')
$queue.Enqueue('ffmpeg.exe');$queue.Enqueue('ffprobe.exe');$seen=@{}
$packages=@{}
while($queue.Count){
 $name=$queue.Dequeue();if($seen[$name]){continue};$seen[$name]=$true
 if($name -notmatch '^[a-zA-Z0-9._+-]+$'){throw "Bad import $name"}
 $file=Join-Path $built $name
 if($name -eq 'libheif.dll'){$file="$Root\heif-lean\libheif\libheif.dll";if(!(Test-Path $file)){throw "Build libheif first"}}
 if($name -eq 'MAC.exe'){$file="$Root\mac-build\MAC.exe"}
 if($name -eq 'still.exe'){$file="$Root\heif-lean\still.exe"}
 if(!(Test-Path $file)){
   if($name -like 'api-ms-win-*' -or $name -like 'ext-ms-win-*' -or (Test-Path "$env:SystemRoot\System32\$name")){continue}
   $file="$prefix\bin\$name"
   if(!(Test-Path $file)){throw "Missing import $name"}
   $package=& "$Root\msys64\usr\bin\pacman.exe" -Qqo "/ucrt64/bin/$name"
   if($LASTEXITCODE){throw "No package for $name"}
   $packages[$package]=$true
 }
 Copy-Item -LiteralPath $file -Destination $bin -Force
 $imports=& "$prefix\bin\objdump.exe" -p $file
 if($LASTEXITCODE){throw "Cannot read $file"}
 foreach($line in $imports){if($line -match 'DLL Name:\s*(\S+)'){$queue.Enqueue($matches[1])}}
}
$manifest=foreach($package in $packages.Keys|Sort-Object){
 $short=$package -replace '^mingw-w64-ucrt-x86_64-',''
 if(Test-Path "$prefix\share\licenses\$short"){Copy-Item "$prefix\share\licenses\$short" $licenses -Recurse -Force}
 elseif(!(Get-ChildItem $licenses -File -Filter "$($short -replace '^libx264$','x264')-*.txt")){Write-Warning "Check license: $short"}
 & "$Root\msys64\usr\bin\pacman.exe" -Q $package
}
$manifest|Set-Content "$licenses\packages.txt"
Get-ChildItem $bin -File|select Name,Length
