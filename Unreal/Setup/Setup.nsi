; Ruins of Stalingrad. Unicode, per-user and playable without a network.
Unicode true
RequestExecutionLevel user
ManifestDPIAware true
ManifestSupportedOS all
CRCCheck force
SetCompressor zlib
SetDatablockOptimize on

!include MUI2.nsh
!include nsDialogs.nsh
!include LogicLib.nsh
!include WinVer.nsh
!include x64.nsh

!define GAME "Ruins of Stalingrad"
!define GAME_FOLDER "$LOCALAPPDATA\Programs\${GAME}"
!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\RuinsOfStalingrad"
Name "${GAME}"
Caption "${GAME} Setup"
UninstallCaption "Uninstall ${GAME}"
OutFile "${OUTPUT}"
InstallDir "${GAME_FOLDER}"
BrandingText "Twin Houses    /    Windows ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "${GAME}"
VIAddVersionKey /LANG=1033 "CompanyName" "${GAME}"
VIAddVersionKey /LANG=1033 "FileDescription" "${GAME} Setup"
VIAddVersionKey /LANG=1033 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}.0"
VIAddVersionKey /LANG=1033 "OriginalFilename" "RuinsOfStalingrad-Setup.exe"
VIAddVersionKey /LANG=1033 "LegalCopyright" "Ruins of Stalingrad"

!define MUI_ICON "..\Build\Windows\Application.ico"
!define MUI_UNICON "..\Build\Windows\Application.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "${WORK}\Panel.bmp"
!define MUI_WELCOMEFINISHPAGE_BITMAP_STRETCH FitControl
!define MUI_TEXTCOLOR 1B2626
!define MUI_ABORTWARNING

Var LinkOption
Var Automatic
Var Options
Var Result
Var Info
Var Explain

!define MUI_WELCOMEPAGE_TITLE "Install Ruins of Stalingrad"
!define MUI_WELCOMEPAGE_TEXT "Setup will add the game to your Start menu."
!define MUI_PAGE_CUSTOMFUNCTION_SHOW InstallOptions
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE ReadOptions
!insertmacro MUI_PAGE_WELCOME
!define MUI_PAGE_HEADER_TEXT "Installing Ruins of Stalingrad"
!define MUI_PAGE_HEADER_SUBTEXT "Please wait while setup checks and installs your game."
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Ready to play"
!define MUI_FINISHPAGE_TEXT "Find Ruins of Stalingrad in your Start menu.$\r$\n$\r$\nPlay offline against bots or host a private match. Give friends the six-character room code so they can join you."
!define MUI_FINISHPAGE_RUN "$INSTDIR\RuinsLauncher.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Play Ruins of Stalingrad now"
!insertmacro MUI_PAGE_FINISH
!define MUI_UNCONFIRMPAGE_TEXT_TOP "Remove Ruins of Stalingrad and its shortcuts from this Windows account? Your personal settings will be kept."
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

!macro Prerequisites
    SetShellVarContext current
    SetRegView 64
    StrCpy $INSTDIR "${GAME_FOLDER}"
    ${IfNot} ${RunningX64}
    ${OrIfNot} ${AtLeastWin10}
        MessageBox MB_OK|MB_ICONSTOP "This game needs 64-bit Windows 10 or later." /SD IDOK
        SetErrorLevel 20
        Abort
    ${EndIf}
    ClearErrors
    ReadRegDWORD $0 HKLM "SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full" "Release"
    ${If} ${Errors}
    ${OrIf} $0 < 528040
        MessageBox MB_OK|MB_ICONSTOP "This game needs Microsoft .NET Framework 4.8. Install it from Windows Update or Microsoft, then try again." /SD IDOK
        SetErrorLevel 21
        Abort
    ${EndIf}
!macroend

Function .onInit
    !insertmacro Prerequisites
    StrCpy $Options ""
FunctionEnd

Function un.onInit
    !insertmacro Prerequisites
FunctionEnd

Function InstallOptions
    ShowWindow $mui.WelcomePage.Text 0
    ${NSD_CreateLabel} 120u 40u 192u 55u "Add the game to your Start menu for this Windows account. Setup includes the full game and works offline.$\r$\n$\r$\nAllow ${SPACE} MB of free space for setup."
    Pop $Info
    SetCtlColors $Info 1B2626 FFFFFF
    ${NSD_CreateCheckbox} 120u 104u 192u 13u "Create a &desktop shortcut"
    Pop $LinkOption
    SetCtlColors $LinkOption 1B2626 FFFFFF
    ${NSD_CreateCheckbox} 120u 122u 192u 13u "Update &automatically when I play"
    Pop $Automatic
    SetCtlColors $Automatic 1B2626 FFFFFF
    ${NSD_CreateLabel} 130u 139u 178u 35u "Checks GitHub at launch. You can skip an update and play your installed version."
    Pop $Explain
    SetCtlColors $Explain 485755 FFFFFF
    ${NSD_Check} $Automatic
    ${NSD_Check} $LinkOption
    ClearErrors
    ReadRegDWORD $0 HKCU "${ARP}" "DesktopShortcut"
    ${IfNot} ${Errors}
    ${AndIf} $0 = 0
        ${NSD_Uncheck} $LinkOption
    ${EndIf}
    ClearErrors
    ReadRegDWORD $0 HKCU "${ARP}" "AutoUpdate"
    ${IfNot} ${Errors}
    ${AndIf} $0 = 0
        ${NSD_Uncheck} $Automatic
    ${EndIf}
    ${If} ${FileExists} "$INSTDIR\current"
        ${NSD_SetText} $mui.WelcomePage.Title "Update or repair the game"
        ${NSD_SetText} $Info "Setup will verify and replace the game files for this account. Your personal settings will be kept.$\r$\n$\r$\nAllow ${SPACE} MB of free space for setup."
    ${EndIf}
FunctionEnd

Function ReadOptions
    ${NSD_GetState} $LinkOption $0
    ${If} $0 = ${BST_CHECKED}
        StrCpy $Options "--desktop"
    ${Else}
        StrCpy $Options "--no-desktop"
    ${EndIf}
    ${NSD_GetState} $Automatic $0
    ${If} $0 = ${BST_CHECKED}
        StrCpy $Options "$Options --automatic"
    ${Else}
        StrCpy $Options "$Options --no-automatic"
    ${EndIf}
FunctionEnd

; Never let a failed helper fall through to the Play button.
!macro RunHelper ARGS
    SetDetailsPrint none
    ClearErrors
    ExecWait '"$PLUGINSDIR\RuinsLauncher.exe" ${ARGS}' $Result
    SetDetailsPrint both
    ${If} ${Errors}
        StrCpy $Result 15
    ${EndIf}
    ${If} $Result != 0
        ${If} $Result = 11
            StrCpy $Info "Close the game and any other open setup windows, then try again."
        ${ElseIf} $Result = 12
            StrCpy $Info "Setup could not verify these files. Download the latest setup from the official game page. Keep any files you may have added."
        ${ElseIf} $Result = 13
            StrCpy $Info "Windows denied access. Check that you can write to your own Programs folder, then try again."
        ${ElseIf} $Result = 14
            StrCpy $Info "A file could not be read or written. Close the game, check free disk space and try again."
        ${Else}
            StrCpy $Info "Setup could not finish. Windows may have blocked this unsigned playtest. Keep your security settings on."
        ${EndIf}
        DetailPrint "$Info"
        MessageBox MB_OK|MB_ICONSTOP "$Info" /SD IDOK
        SetErrorLevel $Result
        Abort
    ${EndIf}
!macroend

Section "Game" GameFiles
    InitPluginsDir
    SetOutPath "$PLUGINSDIR"
    SetDetailsPrint textonly
    DetailPrint "Preparing setup..."
    SetDetailsPrint none
    File "/oname=RuinsLauncher.exe" "${WORK}\RuinsLauncher.exe"
    ClearErrors
    WriteUninstaller "$PLUGINSDIR\Uninstall.exe"
    ${If} ${Errors}
        MessageBox MB_OK|MB_ICONSTOP "Setup could not write the uninstaller. Check free space and try again." /SD IDOK
        SetErrorLevel 14
        Abort
    ${EndIf}
    SetDetailsPrint textonly
    DetailPrint "Unpacking Windows ${VERSION}..."
    SetDetailsPrint none
    SetCompress off
    File "/oname=payload.zip" "${ARCHIVE}"
    SetCompress auto
    SetDetailsPrint both
    DetailPrint "Checking game files and installing shortcuts..."
    !insertmacro RunHelper "--install $Options"
    SetOutPath "$TEMP"
    DetailPrint "Installation complete."
    SetErrorLevel 0
SectionEnd

Section "Uninstall"
    InitPluginsDir
    SetOutPath "$PLUGINSDIR"
    File "/oname=RuinsLauncher.exe" "${WORK}\RuinsLauncher.exe"
    DetailPrint "Removing game files and shortcuts..."
    !insertmacro RunHelper "--remove"
    SetOutPath "$TEMP"
    DetailPrint "Uninstall complete."
    SetErrorLevel 0
SectionEnd
