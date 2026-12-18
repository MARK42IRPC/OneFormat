$ErrorActionPreference='Stop'
$exe=Join-Path $PSScriptRoot 'OneFormat.exe'
$dir=Join-Path $PSScriptRoot ('tests\'+[guid]::NewGuid().ToString('N'))
mkdir $dir | Out-Null
Add-Type -AssemblyName System.Drawing
$b=[Drawing.Bitmap]::new(160,90)
$g=[Drawing.Graphics]::FromImage($b)
$g.Clear([Drawing.Color]::SteelBlue);$g.FillEllipse([Drawing.Brushes]::Gold,45,10,70,70)
$b.Save("$dir\测试 图.bmp",[Drawing.Imaging.ImageFormat]::Bmp);$g.Dispose();$b.Dispose()
$f=[IO.BinaryWriter]::new([IO.File]::Create("$dir\测试 声.wav"))
try {
$f.Write('RIFF'.ToCharArray());$f.Write(88236);$f.Write('WAVEfmt '.ToCharArray());$f.Write(16);$f.Write([short]1);$f.Write([short]1);$f.Write(44100);$f.Write(88200);$f.Write([short]2);$f.Write([short]16);$f.Write('data'.ToCharArray());$f.Write(88200)
for($i=0;$i -lt 44100;$i++){$f.Write([short](5000*[math]::Sin($i*440*2*[math]::PI/44100)))}
} finally {$f.Dispose()}
function Run($fmt,$src){
 $p=Start-Process $exe -ArgumentList "$fmt 75 `"$dir\$src`"" -PassThru
 if(!$p.WaitForExit(20000)){throw "Check dialog: $fmt PID $($p.Id)"}
 if($p.ExitCode){throw "$fmt $($p.ExitCode)"}
}
Run png '测试 图.bmp';Run png '测试 图.bmp';Run webp '测试 图.bmp';Run mp3 '测试 声.wav';Run flac '测试 声.wav'
if(@(Get-ChildItem $dir -Filter *.png).Count -ne 2){throw 'collision'}
Get-ChildItem $dir | Select Name,Length
