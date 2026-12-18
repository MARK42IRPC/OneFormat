param([Parameter(Mandatory)][string]$Samples)
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot ('tests\detect-'+[guid]::NewGuid().ToString('N'));mkdir $dir|Out-Null
$files=@(Get-ChildItem -LiteralPath $Samples -File|Where-Object {$_.Extension -in '.avif','.jpg','.png'})
$avif=$files|Where-Object Extension -eq '.avif'|select -First 1
$jpg=$files|Where-Object Extension -eq '.jpg'|select -First 1
$png=$files|Where-Object Extension -eq '.png'|select -First 1
if(!$avif -or !$jpg -or !$png){throw 'Expected AVIF/JPEG/PNG samples'}
foreach($item in $files){Copy-Item -LiteralPath $item.FullName -Destination $dir}
Copy-Item -LiteralPath $avif.FullName -Destination "$dir\avif-as-jpeg.jpg"
Copy-Item -LiteralPath $avif.FullName -Destination "$dir\avif-noext"
Copy-Item -LiteralPath $png.FullName -Destination "$dir\png-as-audio.mp3"
Copy-Item -LiteralPath $jpg.FullName -Destination "$dir\jpeg-as-video.mp4"
Copy-Item -LiteralPath $jpg.FullName -Destination "$dir\jpeg-unknown.dat"
$inputFiles=@(Get-ChildItem $dir -File)
$paths=($inputFiles|%{'"'+$_.FullName+'"'}) -join ' '
$p=Start-Process "$PSScriptRoot\OneFormat.exe" -ArgumentList "png 75 $paths" -PassThru
if(!$p.WaitForExit(90000)){throw "Check error dialog PID $($p.Id) in $dir"}
if($p.ExitCode){throw "Failed: $($p.ExitCode)"}
Add-Type -AssemblyName System.Drawing
foreach($f in $inputFiles){$stem=$f.BaseName;if($f.Extension -eq '.png'){$stem+=' (1)'};$im=[Drawing.Image]::FromFile("$dir\$stem.png");try{if($im.Width -lt 1 -or $im.Height -lt 1){throw 'empty'}}finally{$im.Dispose()}}
"Passed $($files.Count) real images and 5 incorrect/absent extensions in $dir"
