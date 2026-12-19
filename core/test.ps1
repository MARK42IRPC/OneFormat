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
  "Test artifacts: $dir"
 } finally {$env:PATH=$prev;Pop-Location}
} finally {Pop-Location}
