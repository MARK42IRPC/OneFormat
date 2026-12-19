param([string]$EngineDir="$PSScriptRoot\Engine\bin")
$ErrorActionPreference='Stop'
$exe=Join-Path $PSScriptRoot 'dist\OneFormat-0.5.0-x64-Offline.exe'
$dir=Join-Path $PSScriptRoot ('tests\offline-'+[guid]::NewGuid().ToString('N'))
$engine=(Resolve-Path $EngineDir).Path
function Unpack {
 $p=Start-Process $exe -ArgumentList ('/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /PAYLOADONLY=1 /DIR="'+$dir+'"') -Wait -PassThru
 if($p.ExitCode){throw "Extraction failed: $($p.ExitCode)"}
}
Unpack
foreach($name in 'OneFormat.exe','OneFormatShell.dll','OneFormatModern.dll','OneFormatMenu.exe','package\AppxManifest.xml','Engine\ffmpeg.exe','Engine\ffprobe.exe','Engine\resvg.exe','Engine\still.exe','Engine\MAC.exe'){
 $src=if($name.StartsWith('Engine')){Join-Path $engine (Split-Path $name -Leaf)}else{Join-Path $PSScriptRoot $name}
 if((Get-FileHash $src).Hash -ne (Get-FileHash (Join-Path $dir $name)).Hash){throw "Mismatched $name"}
}
foreach($dll in Get-ChildItem $engine -Filter *.dll){
 if((Get-FileHash $dll.FullName).Hash -ne (Get-FileHash "$dir\Engine\$($dll.Name)").Hash){throw "Mismatched $($dll.Name)"}
}
if(!(Test-Path "$dir\Engine\COPYING.txt")){throw 'License missing'}
Set-Content "$dir\user-note.txt" 'keep'
Set-Content "$dir\OneFormatMenu.exe" 'old stub'
Unpack
if((Get-FileHash "$dir\OneFormatMenu.exe").Hash -ne (Get-FileHash "$PSScriptRoot\OneFormatMenu.exe").Hash -or !(Test-Path "$dir\user-note.txt")){throw 'Upgrade check failed'}
$env:Path="$env:SystemRoot\system32"
Add-Type -AssemblyName System.Drawing
$b=[Drawing.Bitmap]::new(40,20);$b.Save("$dir\离线 验证.bmp",[Drawing.Imaging.ImageFormat]::Bmp);$b.Dispose()
$p=Start-Process "$dir\OneFormat.exe" -ArgumentList ('png 75 "'+$dir+'\离线 验证.bmp"') -PassThru
if(!$p.WaitForExit(90000)){throw "Timed out PID $($p.Id)"}
$p.Refresh()
if($p.ExitCode -ne 0){throw "Conversion exited $($p.ExitCode)"}
if(!(Test-Path -LiteralPath "$dir\离线 验证.png")){throw 'PNG missing'}
$img=[Drawing.Image]::FromFile("$dir\离线 验证.png")
try {if($img.Width -ne 40 -or $img.Height -ne 20){throw 'Unexpected image size'}}finally{$img.Dispose()}
"Verified payload, in-place replacement and offline conversion: $dir"
