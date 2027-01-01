; Instalator „Menu Start by Paker” – NSIS 3, kodowanie UTF-8
Unicode true
!define LP_FULL
ManifestDPIAware true
!define APPNAME "Menu Start i Pasek Zadań by Paker"
!define EXE "MenuStart.exe"
!define BAREXE "PasekZadan.exe"
!define TOOLEXE "Narzedzia.exe"
!define WYBORKEY "Software\Paker\MenuPasek"
!define OLDBARKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerTaskbar"
!ifndef VERSION
  !define VERSION "0.1.0"
!endif
!ifndef SRCDIR
  !define SRCDIR "..\dist\program"
!endif
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerMenuStart"

Name "${APPNAME}"
OutFile "..\dist\MenuStart-Windows.exe"
InstallDir "$PROGRAMFILES64\Menu Start by Paker"
InstallDirRegKey HKLM "${UNINSTKEY}" "InstallLocation"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
SetCompressorDictSize 64
BrandingText "${APPNAME} ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${APPNAME}"
VIAddVersionKey "FileDescription" "Instalator ${APPNAME}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Copyright © 2026 PakerSoft (pakersoft.com) – licencja GPL v3"
VIAddVersionKey "CompanyName" "PakerSoft"

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"
!include "nsDialogs.nsh"
!include "skroty.nsh"
!include "WinVer.nsh"
!include "wybor.nsh"

!define MUI_ICON "icon.ico"
!define MUI_UNICON "icon.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_ABORTWARNING
!define MUI_LANGDLL_REGISTRY_ROOT "HKLM"
!define MUI_LANGDLL_REGISTRY_KEY "Software\Paker\MenuStart"
!define MUI_LANGDLL_REGISTRY_VALUENAME "InstallerLanguage"

!define MUI_WELCOMEPAGE_TITLE "$(T_WELCOME)"
!define MUI_WELCOMEPAGE_TEXT "$(T_WELCOME_TEXT)"

!define MUI_PAGE_CUSTOMFUNCTION_SHOW WelcomeAnimShow
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE WelcomeAnimLeave
!insertmacro MUI_PAGE_WELCOME
Page custom LangPageShow LangPageLeave
Page custom WyborPageShow WyborPageLeave

; ───── animowany ekran powitalny (4 klatki, kolejność tam i z powrotem) ─────
Var AnimIdx
Var AnimImg
Function WelcomeAnimShow
  InitPluginsDir
  File "/oname=$PLUGINSDIR\wa1.bmp" "welcome-1.bmp"
  File "/oname=$PLUGINSDIR\wa2.bmp" "welcome-2.bmp"
  File "/oname=$PLUGINSDIR\wa3.bmp" "welcome-3.bmp"
  File "/oname=$PLUGINSDIR\wa4.bmp" "welcome-4.bmp"
  StrCpy $AnimIdx 0
  StrCpy $AnimImg ""
  ${NSD_CreateTimer} WelcomeAnimTick 250
FunctionEnd
Function WelcomeAnimTick
  Push $0
  IntOp $AnimIdx $AnimIdx + 1
  ${If} $AnimIdx >= 6
    StrCpy $AnimIdx 0
  ${EndIf}
  ${If} $AnimIdx > 3
    IntOp $0 7 - $AnimIdx
  ${Else}
    IntOp $0 $AnimIdx + 1
  ${EndIf}
  ${If} $AnimImg != ""
    ${NSD_FreeImage} $AnimImg
  ${EndIf}
  ${NSD_SetStretchedImage} $mui.WelcomePage.Image "$PLUGINSDIR\wa$0.bmp" $AnimImg
  Pop $0
FunctionEnd
Function WelcomeAnimLeave
  ${NSD_KillTimer} WelcomeAnimTick
FunctionEnd

!insertmacro MUI_PAGE_LICENSE "license.txt"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES

!define MUI_FINISHPAGE_TITLE "$(T_FINISH)"
!define MUI_FINISHPAGE_TEXT "$(T_FINISH_TEXT)"
!define MUI_FINISHPAGE_RUN ""
!define MUI_FINISHPAGE_RUN_TEXT "$(T_RUN)"
!define MUI_FINISHPAGE_RUN_FUNCTION RunApp
!define MUI_PAGE_CUSTOMFUNCTION_SHOW FinishImgShow
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Polish"
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "Italian"
!insertmacro MUI_LANGUAGE "PortugueseBR"
!insertmacro MUI_LANGUAGE "Dutch"
!insertmacro MUI_LANGUAGE "Czech"
!insertmacro MUI_LANGUAGE "Slovak"
!insertmacro MUI_LANGUAGE "Ukrainian"
!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "Turkish"
!insertmacro MUI_LANGUAGE "SimpChinese"
!include "langpage.nsh"
!include "wybor-teksty.nsh"
!insertmacro MUI_RESERVEFILE_LANGDLL

LangString M_DATA ${LANG_ENGLISH} "Also remove settings and pinned programs?"
LangString M_DATA ${LANG_POLISH} "Usunąć też ustawienia i przypięte programy?"
LangString M_DATA ${LANG_GERMAN} "Auch Einstellungen und angeheftete Programme löschen?"
LangString M_DATA ${LANG_FRENCH} "Supprimer aussi les réglages et les programmes épinglés ?"
LangString M_DATA ${LANG_SPANISH} "¿Borrar también los ajustes y los programas anclados?"
LangString M_DATA ${LANG_ITALIAN} "Rimuovere anche le impostazioni e i programmi aggiunti?"
LangString M_DATA ${LANG_PORTUGUESEBR} "Remover também as configurações e os programas fixados?"
LangString M_DATA ${LANG_DUTCH} "Ook instellingen en vastgemaakte programma’s verwijderen?"
LangString M_DATA ${LANG_CZECH} "Odstranit i nastavení a připnuté programy?"
LangString M_DATA ${LANG_SLOVAK} "Odstrániť aj nastavenia a pripnuté programy?"
LangString M_DATA ${LANG_UKRAINIAN} "Видалити також налаштування та закріплені програми?"
LangString M_DATA ${LANG_RUSSIAN} "Удалить также настройки и закреплённые программы?"
LangString M_DATA ${LANG_TURKISH} "Ayarlar ve sabitlenen programlar da silinsin mi?"
LangString M_DATA ${LANG_SIMPCHINESE} "是否同时删除设置和固定的程序？"
LangString T_WELCOME ${LANG_ENGLISH} "Start Menu and Taskbar by Paker"
LangString T_WELCOME_TEXT ${LANG_ENGLISH} "a more convenient Start menu and a better-looking taskbar$\r$\n$\r$\nA free program from the Paker family – no account needed. Click Next to continue."
LangString T_FINISH ${LANG_ENGLISH} "Done"
LangString T_FINISH_TEXT ${LANG_ENGLISH} "Start Menu and Taskbar by Paker is installed."
LangString T_RUN ${LANG_ENGLISH} "Run Start Menu and Taskbar by Paker"
LangString M_X64 ${LANG_ENGLISH} "This program requires 64-bit Windows 10 / 11."
LangString M_SHORTCUT ${LANG_ENGLISH} "a more convenient Start menu and a better-looking taskbar"
LangString T_WELCOME ${LANG_POLISH} "Menu Start i Pasek Zadań by Paker"
LangString T_WELCOME_TEXT ${LANG_POLISH} "wygodniejsze menu Start i ładniejszy pasek zadań$\r$\n$\r$\nDarmowy program z rodziny Paker – bez konta. Kliknij Dalej, aby kontynuować."
LangString T_FINISH ${LANG_POLISH} "Gotowe"
LangString T_FINISH_TEXT ${LANG_POLISH} "Menu Start i Pasek Zadań by Paker jest zainstalowany."
LangString T_RUN ${LANG_POLISH} "Uruchom Menu Start i Pasek Zadań by Paker"
LangString M_X64 ${LANG_POLISH} "Ten program wymaga 64-bitowego Windows 10 / 11."
LangString M_SHORTCUT ${LANG_POLISH} "wygodniejsze menu Start i ładniejszy pasek zadań"
LangString T_WELCOME ${LANG_GERMAN} "Startmenü und Taskleiste by Paker"
LangString T_WELCOME_TEXT ${LANG_GERMAN} "ein bequemeres Startmenü und eine schönere Taskleiste$\r$\n$\r$\nEin kostenloses Programm aus der Paker-Familie – ohne Konto. Klicken Sie auf „Weiter“, um fortzufahren."
LangString T_FINISH ${LANG_GERMAN} "Fertig"
LangString T_FINISH_TEXT ${LANG_GERMAN} "Startmenü und Taskleiste by Paker wurde installiert."
LangString T_RUN ${LANG_GERMAN} "Startmenü und Taskleiste by Paker starten"
LangString M_X64 ${LANG_GERMAN} "Dieses Programm benötigt Windows 10 / 11 (64 Bit)."
LangString M_SHORTCUT ${LANG_GERMAN} "ein bequemeres Startmenü und eine schönere Taskleiste"
LangString T_WELCOME ${LANG_FRENCH} "Menu Démarrer et barre des tâches by Paker"
LangString T_WELCOME_TEXT ${LANG_FRENCH} "un menu Démarrer plus pratique et une plus belle barre des tâches$\r$\n$\r$\nUn programme gratuit de la famille Paker – sans compte. Cliquez sur Suivant pour continuer."
LangString T_FINISH ${LANG_FRENCH} "Terminé"
LangString T_FINISH_TEXT ${LANG_FRENCH} "Menu Démarrer et barre des tâches by Paker est installé."
LangString T_RUN ${LANG_FRENCH} "Lancer Menu Démarrer et barre des tâches by Paker"
LangString M_X64 ${LANG_FRENCH} "Ce programme nécessite Windows 10 / 11 en 64 bits."
LangString M_SHORTCUT ${LANG_FRENCH} "un menu Démarrer plus pratique et une plus belle barre des tâches"
LangString T_WELCOME ${LANG_SPANISH} "Menú Inicio y barra de tareas by Paker"
LangString T_WELCOME_TEXT ${LANG_SPANISH} "un menú Inicio más cómodo y una barra de tareas más bonita$\r$\n$\r$\nUn programa gratuito de la familia Paker, sin cuenta. Haga clic en Siguiente para continuar."
LangString T_FINISH ${LANG_SPANISH} "Listo"
LangString T_FINISH_TEXT ${LANG_SPANISH} "Menú Inicio y barra de tareas by Paker está instalado."
LangString T_RUN ${LANG_SPANISH} "Ejecutar Menú Inicio y barra de tareas by Paker"
LangString M_X64 ${LANG_SPANISH} "Este programa requiere Windows 10 / 11 de 64 bits."
LangString M_SHORTCUT ${LANG_SPANISH} "un menú Inicio más cómodo y una barra de tareas más bonita"
LangString T_WELCOME ${LANG_ITALIAN} "Menu Start e barra delle applicazioni by Paker"
LangString T_WELCOME_TEXT ${LANG_ITALIAN} "un menu Start più comodo e una barra delle applicazioni più bella$\r$\n$\r$\nUn programma gratuito della famiglia Paker, senza account. Fai clic su Avanti per continuare."
LangString T_FINISH ${LANG_ITALIAN} "Fine"
LangString T_FINISH_TEXT ${LANG_ITALIAN} "Menu Start e barra delle applicazioni by Paker è installato."
LangString T_RUN ${LANG_ITALIAN} "Avvia Menu Start e barra delle applicazioni by Paker"
LangString M_X64 ${LANG_ITALIAN} "Questo programma richiede Windows 10 / 11 a 64 bit."
LangString M_SHORTCUT ${LANG_ITALIAN} "un menu Start più comodo e una barra delle applicazioni più bella"
LangString T_WELCOME ${LANG_PORTUGUESEBR} "Menu Iniciar e Barra de Tarefas by Paker"
LangString T_WELCOME_TEXT ${LANG_PORTUGUESEBR} "um menu Iniciar mais prático e uma barra de tarefas mais bonita$\r$\n$\r$\nUm programa gratuito da família Paker, sem conta. Clique em Seguinte para continuar."
LangString T_FINISH ${LANG_PORTUGUESEBR} "Concluído"
LangString T_FINISH_TEXT ${LANG_PORTUGUESEBR} "Menu Iniciar e Barra de Tarefas by Paker foi instalado."
LangString T_RUN ${LANG_PORTUGUESEBR} "Executar Menu Iniciar e Barra de Tarefas by Paker"
LangString M_X64 ${LANG_PORTUGUESEBR} "Este programa requer Windows 10 / 11 de 64 bits."
LangString M_SHORTCUT ${LANG_PORTUGUESEBR} "um menu Iniciar mais prático e uma barra de tarefas mais bonita"
LangString T_WELCOME ${LANG_DUTCH} "Startmenu en taakbalk by Paker"
LangString T_WELCOME_TEXT ${LANG_DUTCH} "een handiger startmenu en een mooiere taakbalk$\r$\n$\r$\nEen gratis programma uit de Paker-familie – zonder account. Klik op Volgende om door te gaan."
LangString T_FINISH ${LANG_DUTCH} "Klaar"
LangString T_FINISH_TEXT ${LANG_DUTCH} "Startmenu en taakbalk by Paker is geïnstalleerd."
LangString T_RUN ${LANG_DUTCH} "Startmenu en taakbalk by Paker starten"
LangString M_X64 ${LANG_DUTCH} "Dit programma vereist 64-bits Windows 10 / 11."
LangString M_SHORTCUT ${LANG_DUTCH} "een handiger startmenu en een mooiere taakbalk"
LangString T_WELCOME ${LANG_CZECH} "Nabídka Start a hlavní panel by Paker"
LangString T_WELCOME_TEXT ${LANG_CZECH} "pohodlnější nabídka Start a hezčí hlavní panel$\r$\n$\r$\nBezplatný program z rodiny Paker – bez účtu. Pokračujte kliknutím na Další."
LangString T_FINISH ${LANG_CZECH} "Hotovo"
LangString T_FINISH_TEXT ${LANG_CZECH} "Nabídka Start a hlavní panel by Paker je nainstalován."
LangString T_RUN ${LANG_CZECH} "Spustit Nabídka Start a hlavní panel by Paker"
LangString M_X64 ${LANG_CZECH} "Tento program vyžaduje 64bitový Windows 10 / 11."
LangString M_SHORTCUT ${LANG_CZECH} "pohodlnější nabídka Start a hezčí hlavní panel"
LangString T_WELCOME ${LANG_SLOVAK} "Ponuka Štart a panel úloh by Paker"
LangString T_WELCOME_TEXT ${LANG_SLOVAK} "pohodlnejšia ponuka Štart a krajší panel úloh$\r$\n$\r$\nBezplatný program z rodiny Paker – bez účtu. Pokračujte kliknutím na Ďalej."
LangString T_FINISH ${LANG_SLOVAK} "Hotovo"
LangString T_FINISH_TEXT ${LANG_SLOVAK} "Ponuka Štart a panel úloh by Paker je nainštalovaný."
LangString T_RUN ${LANG_SLOVAK} "Spustiť Ponuka Štart a panel úloh by Paker"
LangString M_X64 ${LANG_SLOVAK} "Tento program vyžaduje 64-bitový Windows 10 / 11."
LangString M_SHORTCUT ${LANG_SLOVAK} "pohodlnejšia ponuka Štart a krajší panel úloh"
LangString T_WELCOME ${LANG_UKRAINIAN} "Меню «Пуск» і панель завдань by Paker"
LangString T_WELCOME_TEXT ${LANG_UKRAINIAN} "зручніше меню «Пуск» і гарніша панель завдань$\r$\n$\r$\nБезкоштовна програма з родини Paker – без облікового запису. Натисніть «Далі», щоб продовжити."
LangString T_FINISH ${LANG_UKRAINIAN} "Готово"
LangString T_FINISH_TEXT ${LANG_UKRAINIAN} "Меню «Пуск» і панель завдань by Paker встановлено."
LangString T_RUN ${LANG_UKRAINIAN} "Запустити Меню «Пуск» і панель завдань by Paker"
LangString M_X64 ${LANG_UKRAINIAN} "Для програми потрібна 64-бітна Windows 10 / 11."
LangString M_SHORTCUT ${LANG_UKRAINIAN} "зручніше меню «Пуск» і гарніша панель завдань"
LangString T_WELCOME ${LANG_RUSSIAN} "Меню «Пуск» и панель задач by Paker"
LangString T_WELCOME_TEXT ${LANG_RUSSIAN} "более удобное меню «Пуск» и более красивая панель задач$\r$\n$\r$\nБесплатная программа из семейства Paker – без учётной записи. Нажмите «Далее», чтобы продолжить."
LangString T_FINISH ${LANG_RUSSIAN} "Готово"
LangString T_FINISH_TEXT ${LANG_RUSSIAN} "Меню «Пуск» и панель задач by Paker установлен."
LangString T_RUN ${LANG_RUSSIAN} "Запустить Меню «Пуск» и панель задач by Paker"
LangString M_X64 ${LANG_RUSSIAN} "Для программы нужна 64-разрядная Windows 10 / 11."
LangString M_SHORTCUT ${LANG_RUSSIAN} "более удобное меню «Пуск» и более красивая панель задач"
LangString T_WELCOME ${LANG_TURKISH} "Başlat Menüsü ve Görev Çubuğu by Paker"
LangString T_WELCOME_TEXT ${LANG_TURKISH} "daha kullanışlı bir Başlat menüsü ve daha güzel bir görev çubuğu$\r$\n$\r$\nPaker ailesinden ücretsiz bir program – hesap gerekmez. Devam etmek için İleri’ye tıklayın."
LangString T_FINISH ${LANG_TURKISH} "Bitti"
LangString T_FINISH_TEXT ${LANG_TURKISH} "Başlat Menüsü ve Görev Çubuğu by Paker kuruldu."
LangString T_RUN ${LANG_TURKISH} "Başlat Menüsü ve Görev Çubuğu by Paker uygulamasını çalıştır"
LangString M_X64 ${LANG_TURKISH} "Bu program 64 bit Windows 10 / 11 gerektirir."
LangString M_SHORTCUT ${LANG_TURKISH} "daha kullanışlı bir Başlat menüsü ve daha güzel bir görev çubuğu"
LangString T_WELCOME ${LANG_SIMPCHINESE} "开始菜单和任务栏 by Paker"
LangString T_WELCOME_TEXT ${LANG_SIMPCHINESE} "更方便的开始菜单和更美观的任务栏$\r$\n$\r$\nPaker 家族的免费程序，无需账号。 点击“下一步”继续。"
LangString T_FINISH ${LANG_SIMPCHINESE} "完成"
LangString T_FINISH_TEXT ${LANG_SIMPCHINESE} "开始菜单和任务栏 by Paker 已安装。"
LangString T_RUN ${LANG_SIMPCHINESE} "运行 开始菜单和任务栏 by Paker"
LangString M_X64 ${LANG_SIMPCHINESE} "本程序需要 64 位 Windows 10 / 11。"
LangString M_SHORTCUT ${LANG_SIMPCHINESE} "更方便的开始菜单和更美观的任务栏"

; Uruchamiamy przez Eksploratora, żeby program nie dostał praw administratora.
Function RunApp
  Exec '"$WINDIR\explorer.exe" "$INSTDIR\${EXE}"'
FunctionEnd

Var FinImg
Function FinishImgShow
  InitPluginsDir
  File "/oname=$PLUGINSDIR\fin.bmp" "welcome.bmp"
  ${NSD_SetStretchedImage} $mui.FinishPage.Image "$PLUGINSDIR\fin.bmp" $FinImg
FunctionEnd

Section "Program" SecMain
  SectionIn RO
  SetShellVarContext all
  ; zamknij działającą wersję (aktualizacja)
  ; najpierw grzecznie: pasek oddaje pasek Windows, menu oddaje schowane okna
  Call StaryZamknij
  !insertmacro ZamknijProgramy
  Call StaryPasek
  ; folder instalacji zawsze kończy się na „Menu Start by Paker” – odinstalowanie nie usunie cudzych plików
  ${GetFileName} "$INSTDIR" $0
  ${If} $0 != "Menu Start by Paker"
    StrCpy $INSTDIR "$INSTDIR\Menu Start by Paker"
  ${EndIf}
  SetOutPath "$INSTDIR"
  File /r /x "*.pdb" "${SRCDIR}\*.*"
  File "license.txt"
  WriteUninstaller "$INSTDIR\Odinstaluj.exe"

  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${EXE}" "" "$INSTDIR\${EXE}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${BAREXE}" "" "$INSTDIR\${BAREXE}"
  Call WyborZapisz
  Delete "$SMPROGRAMS\Menu Start by Paker.lnk"
  CreateShortCut "$SMPROGRAMS\${APPNAME}.lnk" "$INSTDIR\${EXE}" "" "$INSTDIR\${EXE}" 0 SW_SHOWNORMAL "" "$(M_SHORTCUT)"

  WriteRegStr HKLM "${UNINSTKEY}" "DisplayName" "${APPNAME}"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayIcon" "$INSTDIR\${EXE},0"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNINSTKEY}" "Publisher" "pakersoft.com"
  WriteRegStr HKLM "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTKEY}" "UninstallString" '"$INSTDIR\Odinstaluj.exe"'
  WriteRegStr HKLM "${UNINSTKEY}" "QuietUninstallString" '"$INSTDIR\Odinstaluj.exe" /S'
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKLM "${UNINSTKEY}" "EstimatedSize" "$0"

  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

; po cichej aktualizacji z programu (/S /RUN) – uruchom nową wersję
Function .onInstSuccess
  ; po cichej instalacji (np. z Menedżera) i po aktualizacji menu uruchamia się samo
  ${If} ${Silent}
    Exec '"$WINDIR\explorer.exe" "$INSTDIR\${EXE}"'
    Return
  ${EndIf}
  ${GetParameters} $R0
  ClearErrors
  ${GetOptions} $R0 "/RUN" $R1
  ${IfNot} ${Errors}
    Exec '"$WINDIR\explorer.exe" "$INSTDIR\${EXE}"'
  ${EndIf}
FunctionEnd

Function .onInit
  Call LangParse
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "$(M_X64)"
    Abort
  ${EndIf}
  SetRegView 64
  Call WyborUstal
FunctionEnd

Function un.onInit
  !insertmacro MUI_UNGETLANGUAGE
  SetRegView 64
FunctionEnd

Section "Uninstall"
  SetShellVarContext all
  ; najpierw grzecznie: pasek oddaje pasek Windows, menu oddaje schowane okna
  !insertmacro ZamknijProgramy
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${EXE}"
  DeleteRegKey HKLM "Software\Paker\MenuStart"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${BAREXE}"
  DeleteRegKey HKLM "${WYBORKEY}"
  DeleteRegKey HKCU "${WYBORKEY}"
  DeleteRegKey HKCU "Software\Paker\Taskbar"
  Delete "$SMPROGRAMS\${APPNAME}.lnk"
  !insertmacro PakerUsunSkroty "$INSTDIR\${EXE}" all
  !insertmacro PakerUsunSkroty "$INSTDIR\${BAREXE}" all
  !insertmacro PakerUsunSkroty "$INSTDIR\${TOOLEXE}" all
  ${un.GetFileName} "$INSTDIR" $0
  ${If} $0 == "Menu Start by Paker"
    RMDir /r "$INSTDIR"
  ${Else}
    Delete "$INSTDIR\${EXE}"
    Delete "$INSTDIR\${BAREXE}"
    Delete "$INSTDIR\${TOOLEXE}"
    Delete "$INSTDIR\Odinstaluj.exe"
    RMDir "$INSTDIR"
  ${EndIf}
  DeleteRegKey HKLM "${UNINSTKEY}"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "PakerMenuStart"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "PakerTaskbar"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "PakerTools"
  ; aktualizacja i ciche odinstalowanie nie ruszają danych
  MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "$(M_DATA)" /SD IDNO IDNO dane_zostaja
  SetShellVarContext current
  RMDir /r "$APPDATA\Paker\MenuStart"
  RMDir /r "$APPDATA\Paker\Taskbar"
  RMDir /r "$APPDATA\Paker\Tools"
  RMDir "$APPDATA\Paker"
  dane_zostaja:
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd
