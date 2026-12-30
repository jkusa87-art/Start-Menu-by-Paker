; Wybór: samo menu (1), sam pasek (2) czy oba (3). Oba pliki instalują się zawsze, wybór mówi, który program działa.
; Parametr /MODULY=menu|pasek|oba ustawia wybór także przy cichej instalacji.
Var Wybor
Var WyborNowy ; 1 = wybór z tej instalacji ma pierwszeństwo przed ustawieniami użytkownika
Var WMenu
Var WPasek
Var WOba

; Osobny pasek z dawnego folderu: samo zabicie procesu i strażnika zostawiłoby schowany pasek Windows.
Function StaryZamknij
  ReadRegStr $R3 HKLM "${OLDBARKEY}" "InstallLocation"
  ${If} $R3 != ""
  ${AndIf} ${FileExists} "$R3\${BAREXE}"
    nsExec::Exec '"$R3\${BAREXE}" /exit'
    Pop $R9
  ${EndIf}
FunctionEnd

!macro ZamknijProgramy
  ${If} ${FileExists} "$INSTDIR\${BAREXE}"
    nsExec::Exec '"$INSTDIR\${BAREXE}" /exit'
    Pop $R9
  ${EndIf}
  ${If} ${FileExists} "$INSTDIR\${EXE}"
    nsExec::Exec '"$INSTDIR\${EXE}" /exit'
    Pop $R9
    Sleep 800
  ${EndIf}
  nsExec::Exec 'taskkill /im "${BAREXE}" /f'
  Pop $R9
  nsExec::Exec 'taskkill /im "${EXE}" /f'
  Pop $R9
  Sleep 400
!macroend

; Kolejno: parametr, ostatni wybór, programy zainstalowane wcześniej osobno, a na nowym komputerze oba.
Function WyborUstal
  StrCpy $Wybor 0
  StrCpy $WyborNowy 0
  ReadRegStr $R2 HKLM "${UNINSTKEY}" "DisplayVersion"
  ReadRegStr $R3 HKLM "${OLDBARKEY}" "DisplayVersion"
  ReadRegDWORD $R4 HKLM "${WYBORKEY}" "Wybor"
  ${If} $R4 != ""
    StrCpy $Wybor $R4
    ReadRegDWORD $R5 HKCU "${WYBORKEY}" "Wybor"
    ${If} $R5 != ""
      StrCpy $Wybor $R5
    ${EndIf}
    ${If} $R3 != ""
      IntOp $Wybor $Wybor | 2
      StrCpy $WyborNowy 1
    ${EndIf}
  ${Else}
    StrCpy $WyborNowy 1
    ${If} $R2 != ""
      IntOp $Wybor $Wybor | 1
    ${EndIf}
    ${If} $R3 != ""
      IntOp $Wybor $Wybor | 2
    ${EndIf}
  ${EndIf}
  ${If} $Wybor = 0
    StrCpy $Wybor 3
    ${IfNot} ${AtLeastBuild} 22000 ; menu jest dla Windows 11
      StrCpy $Wybor 2
    ${EndIf}
  ${EndIf}
  ${GetParameters} $R0
  ClearErrors
  ${GetOptions} $R0 "/MODULY=" $R1
  ${IfNot} ${Errors}
    ${If} $R1 == "menu"
      StrCpy $Wybor 1
      StrCpy $WyborNowy 1
    ${ElseIf} $R1 == "pasek"
      StrCpy $Wybor 2
      StrCpy $WyborNowy 1
    ${ElseIf} $R1 == "oba"
      StrCpy $Wybor 3
      StrCpy $WyborNowy 1
    ${EndIf}
  ${EndIf}
  ClearErrors
FunctionEnd

Function WyborPageShow
  !insertmacro MUI_HEADER_TEXT "$(W_TYTUL)" "$(W_OPIS)"
  nsDialogs::Create 1018
  Pop $0
  ${NSD_CreateFirstRadioButton} 0 14u 100% 16u "$(W_OBA)"
  Pop $WOba
  ${NSD_CreateAdditionalRadioButton} 0 38u 100% 16u "$(W_MENU)"
  Pop $WMenu
  ${NSD_CreateAdditionalRadioButton} 0 62u 100% 16u "$(W_PASEK)"
  Pop $WPasek
  ${If} $Wybor = 1
    ${NSD_Check} $WMenu
  ${ElseIf} $Wybor = 2
    ${NSD_Check} $WPasek
  ${Else}
    ${NSD_Check} $WOba
  ${EndIf}
  ${NSD_CreateLabel} 0 92u 100% 24u "$(W_OPIS)"
  Pop $0
  nsDialogs::Show
FunctionEnd

Function WyborPageLeave
  StrCpy $Wybor 3
  ${NSD_GetState} $WMenu $0
  ${If} $0 = ${BST_CHECKED}
    StrCpy $Wybor 1
  ${EndIf}
  ${NSD_GetState} $WPasek $0
  ${If} $0 = ${BST_CHECKED}
    StrCpy $Wybor 2
  ${EndIf}
  StrCpy $WyborNowy 1
FunctionEnd

Function WyborZapisz
  ${If} $WyborNowy = 1
    WriteRegDWORD HKLM "${WYBORKEY}" "Wybor" $Wybor
    System::Call 'kernel32::GetSystemTimeAsFileTime(*l .r0)'
    WriteRegStr HKLM "${WYBORKEY}" "Znacznik" "$0"
  ${EndIf}
FunctionEnd

; Osobny Pasek Zadań (do 0.7.0): usuwamy sam program. Ustawienia, przypięte i autostart zostają,
; a ścieżkę w autostarcie poprawia pierwsze uruchomienie.
Function StaryPasek
  ReadRegStr $R3 HKLM "${OLDBARKEY}" "InstallLocation"
  ReadRegStr $R4 HKLM "${OLDBARKEY}" "DisplayVersion"
  ${If} $R4 == ""
    Return
  ${EndIf}
  ${GetFileName} "$R3" $R5
  ${If} $R5 == "Taskbar by Paker"
    RMDir /r "$R3"
  ${EndIf}
  Delete "$SMPROGRAMS\Taskbar by Paker.lnk"
  DeleteRegKey HKLM "Software\Paker\Taskbar"
  DeleteRegKey HKLM "${OLDBARKEY}"
FunctionEnd
