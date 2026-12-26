; Aufruf: makensis -DVERSION=0.1.0 -DBIN=../bin -DOUT=Kation-Windows-Setup.exe windows.nsi
Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
Name "Kation ${VERSION}"
OutFile "${OUT}"
RequestExecutionLevel admin
InstallDir "$PROGRAMFILES64\Kation"
SetCompressor /SOLID lzma
SetOverwrite try
BrandingText "Kation ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Kation"
VIAddVersionKey "FileDescription" "Kation Installation"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Kation"
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Kation"

!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Kation ${VERSION} installieren"
!define MUI_WELCOMEPAGE_TEXT "Kation ist ein virtuell-analoger Synthesizer als Plugin.$\r$\n$\r$\nBitte schließe deine DAW, bevor du fortfährst."
!define MUI_FINISHPAGE_TITLE "Kation ist installiert"
!define MUI_FINISHPAGE_TEXT "Starte deine DAW und lass sie die Plugins neu scannen. Kation erscheint unter den Instrumenten."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "German"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Kation braucht ein 64-Bit-Windows." /SD IDOK
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd
Function un.onInit
  SetRegView 64
FunctionEnd

Section "VST3-Plugin" SecVst3
  SetOutPath "$COMMONFILES64\VST3\Kation.vst3\Contents\x86_64-win"
  ClearErrors
  File "${BIN}/Kation.vst3/Contents/x86_64-win/Kation.vst3"
  IfErrors 0 +3
    MessageBox MB_ICONSTOP "Das Plugin wird gerade benutzt. Bitte schließe deine DAW und starte die Installation neu." /SD IDOK
    Abort
SectionEnd
Section "CLAP-Plugin" SecClap
  SetOutPath "$COMMONFILES64\CLAP"
  ClearErrors
  File "${BIN}/Kation.clap"
  IfErrors 0 +3
    MessageBox MB_ICONSTOP "Das CLAP-Plugin wird gerade benutzt. Bitte schließe deine DAW und starte die Installation neu." /SD IDOK
    Abort
SectionEnd
Section "-Programmdaten"
  SetOutPath "$INSTDIR"
  File "../THIRD_PARTY.md"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${UNKEY}" "DisplayName" "Kation"
  WriteRegStr HKLM "${UNKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNKEY}" "Publisher" "Kation"
  WriteRegStr HKLM "${UNKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNKEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKLM "${UNKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNKEY}" "NoRepair" 1
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecVst3} "Für fast alle DAWs, zum Beispiel Cubase, Reaper, Ableton Live, FL Studio und Studio One."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecClap} "Nur für DAWs mit CLAP-Unterstützung, zum Beispiel Bitwig und Reaper."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
  ; nur die eigenen Dateien entfernen, Ordner nur wenn sie leer sind
  Delete "$COMMONFILES64\VST3\Kation.vst3\Contents\x86_64-win\Kation.vst3"
  RMDir "$COMMONFILES64\VST3\Kation.vst3\Contents\x86_64-win"
  RMDir "$COMMONFILES64\VST3\Kation.vst3\Contents"
  RMDir "$COMMONFILES64\VST3\Kation.vst3"
  Delete "$COMMONFILES64\CLAP\Kation.clap"
  Delete "$INSTDIR\THIRD_PARTY.md"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "${UNKEY}"
SectionEnd
