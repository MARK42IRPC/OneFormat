#define Ver "0.5.0"
#define Engine GetEnv("ONEFORMAT_ENGINE")
[Setup]
#ifdef SignedBuild
SignTool=oneformat
SignedUninstaller=yes
#endif
AppId=OneFormat.Desktop
AppName=一键格式
AppVersion={#Ver}
AppPublisher=OneFormat
DefaultDirName={localappdata}\Programs\OneFormat
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
WizardStyle=modern
OutputDir=dist
OutputBaseFilename=OneFormat-{#Ver}-x64-Offline
Compression=lzma2/normal
SolidCompression=yes
LZMAUseSeparateProcess=yes
LZMADictionarySize=262144
SetupLogging=no
ChangesAssociations=yes
CloseApplications=no
RestartApplications=no
UninstallDisplayIcon={app}\OneFormat.exe
VersionInfoVersion={#Ver}.0
VersionInfoDescription=一键格式 · 离线安装程序
Uninstallable=not PayloadOnly
CreateUninstallRegKey=not PayloadOnly
[Languages]
Name: "zhcn"; MessagesFile: ".tools\ChineseSimplified.isl"
[Messages]
ReadyLabel1=即将为当前用户安装一键格式。内含图片、视频与音频转换引擎，无需联网。
ReadyLabel2a=同一安装位置的旧版程序将被替换。请先结束正在进行的转换。原始文件和转换结果不会被删除。
[Files]
Source: "OneFormat.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "OneFormatMenu.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "OneFormatModern.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "OneFormatShell.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "package\*"; DestDir: "{app}\package"; Flags: recursesubdirs ignoreversion
Source: "{#Engine}\..\LICENSE"; DestDir: "{app}\Engine"; DestName: "COPYING.txt"; Flags: ignoreversion
Source: "{#Engine}\ffmpeg.exe"; DestDir: "{app}\Engine"; Flags: ignoreversion
Source: "{#Engine}\ffprobe.exe"; DestDir: "{app}\Engine"; Flags: ignoreversion
Source: "{#Engine}\resvg.exe"; DestDir: "{app}\Engine"; Flags: ignoreversion
Source: "{#Engine}\MAC.exe"; DestDir: "{app}\Engine"; Flags: ignoreversion
Source: "{#Engine}\still.exe"; DestDir: "{app}\Engine"; Flags: ignoreversion
Source: "{#Engine}\*.dll"; DestDir: "{app}\Engine"; Flags: ignoreversion
Source: "{#Engine}\licenses\*"; DestDir: "{app}\Engine\licenses"; Flags: ignoreversion recursesubdirs
[Icons]
Name: "{userprograms}\一键格式"; Filename: "{app}\OneFormat.exe"; Check: not PayloadOnly
[Code]
const
  ClsidKey = 'Software\Classes\CLSID\{88165993-9D64-4788-9C8E-AF29316E02C3}';
  HandlerKey = 'Software\Classes\*\shellex\ContextMenuHandlers\OneFormat';
  CommandId = '{88165993-9D64-4788-9C8E-AF29316E02C3}';
function PayloadOnly: Boolean;
begin
  Result := ExpandConstant('{param:PAYLOADONLY|0}') = '1';
end;
function Appx(Action: String): Boolean;
var Code: Integer;
begin
  Result := Exec(ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
    '-NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference=''Stop''; Import-Module Appx; ' + Action + '"',
    ExpandConstant('{app}'), SW_HIDE, ewWaitUntilTerminated, Code) and (Code = 0);
end;
procedure RemoveClassic(OnlyOurs: Boolean);
var Path, Id: String;
begin
  if not RegQueryStringValue(HKCU64, ClsidKey+'\InprocServer32', '', Path) then exit;
  if OnlyOurs and (CompareText(Path, ExpandConstant('{app}\OneFormatShell.dll')) <> 0) then exit;
  if RegQueryStringValue(HKCU64, HandlerKey, '', Id) and (CompareText(Id, CommandId)=0) then
    RegDeleteKeyIncludingSubkeys(HKCU64, HandlerKey);
  RegDeleteKeyIncludingSubkeys(HKCU64, ClsidKey);
end;
procedure CurStepChanged(Step: TSetupStep);
var Modern: Boolean; Ver: TWindowsVersion;
begin
  if (Step <> ssPostInstall) or PayloadOnly then exit;
  GetWindowsVersionEx(Ver);
  Modern := False;
  if Ver.Build >= 22000 then
    Modern := Appx('Appx\Add-AppxPackage -Register (Join-Path (Get-Location) ''package\AppxManifest.xml'') -ExternalLocation (Get-Location).Path; '+
      'if ((Appx\Get-AppxPackage -Name OneFormat.ExplorerPreview).Status -ne ''Ok''){exit 1}');
  if Modern then begin
    RemoveClassic(False);
    WizardForm.FinishedLabel.Caption := '已安装一键格式。右键媒体文件即可使用。如果入口没有刷新，请注销后重新登录。';
  end else begin
    if not (RegWriteStringValue(HKCU64, ClsidKey+'\InprocServer32','',ExpandConstant('{app}\OneFormatShell.dll')) and
            RegWriteStringValue(HKCU64, ClsidKey+'\InprocServer32','ThreadingModel','Apartment') and
            RegWriteStringValue(HKCU64, HandlerKey,'',CommandId)) then
      RaiseException('无法注册右键菜单。');
    if Ver.Build >= 22000 then WizardForm.FinishedLabel.Caption := '系统未允许注册未签名的一级菜单。已启用兼容入口：右键媒体文件 → 显示更多选项 → 一键格式。也可从开始菜单启动。';
  end;
end;
procedure CurUninstallStepChanged(Step: TUninstallStep);
begin
  if Step <> usUninstall then exit;
  RemoveClassic(True);
  Appx('$p=Appx\Get-AppxPackage -Name OneFormat.ExplorerPreview; if ($p -and ($p.InstallLocation -eq (Join-Path (Get-Location) ''package''))){$p | Appx\Remove-AppxPackage}');
end;
