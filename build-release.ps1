param([string]$Compiler="$PSScriptRoot\.tools\Inno\ISCC.exe",[string]$EngineDir,
      [ValidatePattern('^[a-fA-F0-9]{40}$')][string]$SigningThumbprint)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 if(!$EngineDir){$EngineDir=Join-Path $PSScriptRoot 'Engine\bin'}
 foreach($file in 'ffmpeg.exe','ffprobe.exe','resvg.exe','still.exe','libheif.dll','MAC.exe','..\LICENSE','licenses\components.txt','avcodec-62.dll','avformat-62.dll'){if(!(Test-Path -LiteralPath (Join-Path $EngineDir $file))){throw "Missing engine component $file; build core first"}}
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
 $options=@('/Q')
 if($SigningThumbprint){
   $tool=(Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\signtool.exe" |
      Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1).FullName
   if(!$tool){throw 'Windows SDK SignTool missing'}
   $flags=@('sign','/sha1',$SigningThumbprint,'/fd','SHA256','/tr','http://timestamp.digicert.com','/td','SHA256')
   foreach($file in 'OneFormat.exe','OneFormatShell.dll','OneFormatModern.dll','OneFormatMenu.exe',"$EngineDir\still.exe"){
     & $tool @flags $file
     if($LASTEXITCODE){throw "Signing failed for $file"}
   }
   $options+='/DSignedBuild'
   $options+=('/Soneformat=$q'+$tool+'$q '+($flags -join ' ')+' $f')
 }
 & $Compiler @options setup.iss
 if($LASTEXITCODE){throw 'Installer build failed'}
} finally {Pop-Location}
