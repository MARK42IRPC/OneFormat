param([string]$Compiler="$PSScriptRoot\.tools\Inno\ISCC.exe",[string]$EngineDir)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 if(!$EngineDir){$EngineDir=Split-Path (Get-Command ffmpeg.exe -CommandType Application).Source}
 foreach($file in 'ffmpeg.exe','ffprobe.exe','..\LICENSE'){if(!(Test-Path -LiteralPath (Join-Path $EngineDir $file))){throw "Missing engine component $file"}}
 if(!(Test-Path $Compiler)){throw 'Install Inno Setup 6.7.4 or supply -Compiler path to ISCC.exe'}
 if(!(Test-Path .tools)){New-Item .tools -ItemType Directory|Out-Null}
 $lang='.tools\ChineseSimplified.isl'
 if(!(Test-Path $lang)){
   $r=Invoke-WebRequest 'https://raw.githubusercontent.com/jrsoftware/issrc/is-6_7_4/Files/Languages/Unofficial/ChineseSimplified.isl'
   $r.Content | Set-Content $lang -Encoding utf8BOM
 }
 if((Get-FileHash $lang).Hash -ne '1775392D3E4785AE930A847D5AE7E6FC657881CD7DBC0434FE4550143CD31872'){throw 'Chinese translation digest mismatch'}
 $env:ONEFORMAT_ENGINE=(Resolve-Path $EngineDir).Path
 cmd /c build.cmd
 if($LASTEXITCODE){throw 'Core build failed'}
 cmd /c build-modern.cmd
 if($LASTEXITCODE){throw 'Modern shell build failed'}
 & $Compiler /Q setup.iss
 if($LASTEXITCODE){throw 'Installer build failed'}
} finally {Pop-Location}
