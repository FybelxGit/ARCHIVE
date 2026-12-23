; ARCHIVE installer for Windows (64-bit), built with NSIS (also on Linux).
;   makensis -DVERSION=0.1.0 -DDIST=<folder with VST3\ and Standalone\> -DOUTFILE=<file> ARCHIVE.nsi
Unicode true
ManifestDPIAware true
!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!define COMPANY "Fybel Audio"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\ARCHIVE"
Name "ARCHIVE ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\${COMPANY}\ARCHIVE"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "ARCHIVE ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "ARCHIVE"
VIAddVersionKey /LANG=1033 "CompanyName" "${COMPANY}"
VIAddVersionKey /LANG=1033 "FileDescription" "ARCHIVE Installer"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "AGPL-3.0"
!define MUI_ICON "ARCHIVE.ico"
!define MUI_UNICON "ARCHIVE.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "$(WTitle)"
!define MUI_WELCOMEPAGE_TEXT "$(WText)"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$(FTitle)"
!define MUI_FINISHPAGE_TEXT "$(FText)"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "English"
LangString WTitle ${LANG_GERMAN} "ARCHIVE ${VERSION} installieren"
LangString WTitle ${LANG_ENGLISH} "Install ARCHIVE ${VERSION}"
LangString WText ${LANG_GERMAN} "Dieser Assistent installiert das Instrument ARCHIVE als VST3 in den Standardordner, den jede DAW automatisch durchsucht.$\r$\n$\r$\nSchließe deine DAW vor der Installation."
LangString WText ${LANG_ENGLISH} "This wizard installs the instrument ARCHIVE as a VST3 into the standard folder that every DAW scans.$\r$\n$\r$\nPlease close your DAW first."
LangString FTitle ${LANG_GERMAN} "ARCHIVE ist installiert"
LangString FTitle ${LANG_ENGLISH} "ARCHIVE is installed"
LangString FText ${LANG_GERMAN} "Das Plug-in liegt in$\r$\nC:\Program Files\Common Files\VST3$\r$\n$\r$\nFL Studio: Options > Manage plugins > Find installed plugins. ARCHIVE steht dann bei den Generatoren (Instrumenten)."
LangString FText ${LANG_ENGLISH} "The plug-in is in$\r$\nC:\Program Files\Common Files\VST3$\r$\n$\r$\nFL Studio: Options > Manage plugins > Find installed plugins. ARCHIVE is then listed with the generators (instruments)."
LangString SVst ${LANG_GERMAN} "VST3-Plug-in"
LangString SVst ${LANG_ENGLISH} "VST3 plug-in"
LangString SApp ${LANG_GERMAN} "Eigenes Programm (ohne DAW)"
LangString SApp ${LANG_ENGLISH} "Standalone app (no DAW)"
LangString Need64 ${LANG_GERMAN} "ARCHIVE benötigt ein 64-Bit-Windows."
LangString Need64 ${LANG_ENGLISH} "ARCHIVE needs 64-bit Windows."
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "$(Need64)"
    Abort
  ${EndIf}
  SetRegView 64
  ${If} $LANGUAGE != ${LANG_GERMAN}
    StrCpy $LANGUAGE ${LANG_ENGLISH}
  ${EndIf}
FunctionEnd
Function un.onInit
  SetRegView 64
FunctionEnd
Section "!$(SVst)" S1
  SectionIn RO
  RMDir /r "$COMMONFILES64\VST3\ARCHIVE.vst3"
  SetOutPath "$COMMONFILES64\VST3"
  File /r "${DIST}\VST3\ARCHIVE.vst3"
  SetFileAttributes "$COMMONFILES64\VST3\ARCHIVE.vst3\desktop.ini" SYSTEM
  SetFileAttributes "$COMMONFILES64\VST3\ARCHIVE.vst3" SYSTEM
  SetOutPath "$INSTDIR"
  File "ARCHIVE.ico"
  WriteUninstaller "$INSTDIR\Uninstall ARCHIVE.exe"
  WriteRegStr HKLM "${KEY}" "DisplayName" "ARCHIVE ${VERSION}"
  WriteRegStr HKLM "${KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${KEY}" "Publisher" "${COMPANY}"
  WriteRegStr HKLM "${KEY}" "DisplayIcon" "$INSTDIR\ARCHIVE.ico"
  WriteRegStr HKLM "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${KEY}" "UninstallString" '"$INSTDIR\Uninstall ARCHIVE.exe"'
  WriteRegDWORD HKLM "${KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${KEY}" "NoRepair" 1
SectionEnd
Section "$(SApp)" S2
  SetOutPath "$INSTDIR"
  File "${DIST}\Standalone\ARCHIVE.exe"
  CreateShortcut "$SMPROGRAMS\ARCHIVE.lnk" "$INSTDIR\ARCHIVE.exe" "" "$INSTDIR\ARCHIVE.ico"
SectionEnd
Section "Uninstall"
  RMDir /r "$COMMONFILES64\VST3\ARCHIVE.vst3"
  Delete "$INSTDIR\ARCHIVE.exe"
  Delete "$INSTDIR\ARCHIVE.ico"
  Delete "$INSTDIR\Uninstall ARCHIVE.exe"
  Delete "$SMPROGRAMS\ARCHIVE.lnk"
  RMDir "$INSTDIR"
  RMDir "$PROGRAMFILES64\${COMPANY}"
  DeleteRegKey HKLM "${KEY}"
  ; own sounds in Documents\ARCHIVE stay on purpose
SectionEnd
