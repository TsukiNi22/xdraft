; Edition:
;;  24/12/2026 by Tsukini
;
; File Name:
;;  xdraft.nsi
;
; File Description:
;;  Windows installer of xdraft (NSIS): the files of the bundle, Start menu, the folder added to the PATH of the
;;  machine, Add or remove programs, uninstaller
;;  makensis -DVERSION=x.y.z -DSOURCE=<bundle folder> -DFILES=<list.nsh> -DOUTFILE=<setup.exe> packaging/windows/xdraft.nsi

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64

!ifndef VERSION
    !define VERSION "0.0.0"
!endif
!ifndef SOURCE
    !error "SOURCE (folder of the bundle: xdraft.exe and its dll) is required"
!endif
!ifndef FILES
    !error "FILES (what the uninstaller removes, written by scripts/bundle_windows.sh) is required"
!endif
!ifndef OUTFILE
    !define OUTFILE "xdraft-windows-x64-setup.exe"
!endif
!define ICON "${__FILEDIR__}\..\..\src\xdraft\platform\windows\xdraft.ico"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\xdraft"
; The PATH stays a REG_EXPAND_SZ and is never read by NSIS (its strings are cut at 1024 characters)
!define ENVIRONMENT "HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment"
!define READ_PATH "$$p = @((Get-Item '${ENVIRONMENT}').GetValue('Path', '', 'DoNotExpandEnvironmentNames') -split ';' -ne '' -ne '$INSTDIR')"
!define WRITE_PATH "Set-ItemProperty -Path '${ENVIRONMENT}' -Name Path -Type ExpandString -Value"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"

Name "xdraft ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\xdraft"
RequestExecutionLevel admin
BrandingText "xdraft ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "xdraft"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "xdraft installer"
VIAddVersionKey "CompanyName" "TsukiNi22"
VIAddVersionKey "LegalCopyright" "MIT"

!define MUI_ICON "${ICON}"
!define MUI_UNICON "${ICON}"
!define MUI_ABORTWARNING

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${SOURCE}\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "xdraft needs a 64 bits Windows." /SD IDOK
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext all

    ; An update goes where the program is (InstallDirRegKey would read the 32 bits view); /D= still wins
    ${If} $INSTDIR == "$PROGRAMFILES64\xdraft"
        ReadRegStr $0 HKLM "Software\xdraft" "InstallDir"
        ${If} $0 != ""
            StrCpy $INSTDIR $0
        ${EndIf}
    ${EndIf}
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "xdraft"
    ; A folder of its own or an update: never mixed with files of something else
    ${DirState} "$INSTDIR" $0
    ${If} $0 == 1
    ${AndIfNot} ${FileExists} "$INSTDIR\xdraft.exe"
        MessageBox MB_ICONSTOP "$INSTDIR is not empty: choose a folder of its own for xdraft." /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}

    nsExec::Exec 'taskkill /F /IM xdraft.exe' ; an update: the running one stops first
    Pop $0
    SetOutPath "$INSTDIR"
    File /r "${SOURCE}\*"
    File "/oname=xdraft.ico" "${ICON}"
    WriteUninstaller "$INSTDIR\uninstall.exe"

    ; Start menu
    CreateDirectory "$SMPROGRAMS\xdraft"
    CreateShortcut "$SMPROGRAMS\xdraft\xdraft.lnk" "$INSTDIR\xdraft.exe" "gui" "$INSTDIR\xdraft.ico"
    CreateShortcut "$SMPROGRAMS\xdraft\Uninstall xdraft.lnk" "$INSTDIR\uninstall.exe"

    ; Add or remove programs
    WriteRegStr HKLM "Software\xdraft" "InstallDir" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "xdraft"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "TsukiNi22"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "URLInfoAbout" "https://github.com/TsukiNi22/xdraft"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\xdraft.ico"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1

    ; "xdraft" from any new terminal
    nsExec::ExecToLog `powershell -NoProfile -Command "${READ_PATH}; ${WRITE_PATH} (($$p + '$INSTDIR') -join ';')"`
    Pop $0
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
SectionEnd

Section "Uninstall"
    nsExec::Exec 'taskkill /F /IM xdraft.exe'
    Pop $0
    nsExec::ExecToLog `powershell -NoProfile -Command "${READ_PATH}; ${WRITE_PATH} ($$p -join ';')"`
    Pop $0
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
    Delete "$SMPROGRAMS\xdraft\xdraft.lnk"
    Delete "$SMPROGRAMS\xdraft\Uninstall xdraft.lnk"
    RMDir "$SMPROGRAMS\xdraft"
    ; Only what was installed, never "RMDir /r": the folder was chosen by the user and may hold other files
    Delete "$INSTDIR\xdraft.ico"
    !include "${FILES}"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    DeleteRegKey HKLM "Software\xdraft"
    ; the settings, the trust of the scripts and the tokens stay in the folders of the user
SectionEnd
