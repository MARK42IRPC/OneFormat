param([Parameter(Mandatory)][string]$Samples,[string]$Engine="$PSScriptRoot\..\Engine\bin")
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot ('..\tests\formats-'+[guid]::NewGuid().ToString('N'));New-Item -ItemType Directory $dir|Out-Null
$dir=(Resolve-Path $dir).Path
$img=Get-ChildItem -LiteralPath $Samples -Filter '*.bmp'|select -First 1
$wav=Get-ChildItem -LiteralPath $Samples -Filter '*.wav'|select -First 1
$mov=Join-Path $Samples 'tone.mp4'
if(!$img -or !$wav -or !(Test-Path $mov)){throw 'Samples must contain a BMP, WAV and tone.mp4 (H.264 + AAC)'}
Copy-Item -LiteralPath $img.FullName -Destination "$dir\测试 图片.bmp"
Copy-Item -LiteralPath $wav.FullName -Destination "$dir\测试 音频.wav"
Copy-Item -LiteralPath $mov -Destination "$dir\测试 视频.mp4"
Push-Location "$PSScriptRoot\.."
try {
 $cmd='call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cl /I. /std:c++20 /nologo /utf-8 /EHsc /MT /O2 core\matrix.cpp engine.cpp /Fo"'+$dir+'\\" /Fe:"'+$dir+'\matrix.exe"'
 cmd /c $cmd
 if($LASTEXITCODE){throw 'Matrix compilation failed'}
 $link=New-Item -Path "$dir\Engine" -ItemType Junction -Target (Resolve-Path $Engine).Path
 Push-Location $dir
 try {
  $prev=$env:PATH;$env:PATH="$env:SystemRoot\System32"
  & "$dir\matrix.exe" "$dir\测试 图片.bmp" "$dir\测试 音频.wav" "$dir\测试 视频.mp4"
  if($LASTEXITCODE){throw "Matrix failed: $dir"}
  $rows=Get-Content outputs.tsv -Encoding UTF8 | ForEach-Object {
    $target,$name=$_ -split "`t",2
    [pscustomobject]@{target=$target;name=$name}
  }
  function Read-OutputStreams($name){
    $data=& "$dir\Engine\ffprobe.exe" -v error -count_frames -show_entries stream=codec_name,width,height,nb_read_frames,sample_rate,channels -of json "$dir\$name"
    if($LASTEXITCODE){throw "Unreadable $name"}
    ($data | ConvertFrom-Json).streams
  }
  $ico=Read-OutputStreams ($rows | Where-Object target -eq ico).name
  if(($ico.width -join ',') -ne '256,128,64,48,32,16'){throw 'Invalid icon sizes'}
  foreach($kind in 'gif','apng'){
    $file=($rows | Where-Object target -eq $kind | Select-Object -Last 1).name
    $s=Read-OutputStreams $file
    if($s.nb_read_frames -ne 5 -or $s.width -ne 160){throw "Invalid animation $file"}
  }
  $movies=@($rows | Where-Object target -eq mp4)
  foreach($i in 1,2){
    $s=Read-OutputStreams $movies[$i].name
    if([int]$s.nb_read_frames -lt 5){throw "Animation lost frames in $($movies[$i].name)"}
  }
  $muted=@(Read-OutputStreams $movies[-1].name)
  if($muted.Count -ne 1 -or $muted[0].width -ne 320 -or $muted[0].codec_name -ne 'h264'){throw 'Invalid muted MP4'}
  $amr=Read-OutputStreams ($rows | Where-Object target -eq amr).name
  if($amr.sample_rate -ne 8000 -or $amr.channels -ne 1 -or [int]$amr.nb_read_frames -lt 10){throw 'Invalid AMR'}
  foreach($kind in 'alac','ape','avif','jxl','ogg'){
    $codec=@{alac='alac';ape='ape';avif='av1';jxl='jpegxl';ogg='vorbis'}[$kind]
    $s=Read-OutputStreams ($rows | Where-Object target -eq $kind).name
    if($s.codec_name -ne $codec){throw "Wrong codec for $kind"}
  }
  "Verified animation frames, icon sizes, sound, codecs and muted MP4"
  "Test artifacts: $dir"
 } finally {$env:PATH=$prev;Pop-Location}
} finally {Pop-Location}
