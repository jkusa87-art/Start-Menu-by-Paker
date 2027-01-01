; Wybór: menu (1), pasek (2) i narzędzia (4), można je łączyć; 7 = wszystko. Pliki instalują się zawsze, wybór mówi, który program działa.
; Parametr /MODULY=menu|pasek|oba|narzedzia|wszystko ustawia wybór także przy cichej instalacji.
Var Wybor
Var WyborNowy ; 1 = wybór z tej instalacji ma pierwszeństwo przed ustawieniami użytkownika
Var WMenu
Var WPasek
Var WOba
Var WTylko
Var WNarz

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
  ${If} ${FileExists} "$INSTDIR\${TOOLEXE}"
    nsExec::Exec '"$INSTDIR\${TOOLEXE}" /exit'
    Pop $R9
  ${EndIf}
  nsExec::Exec 'taskkill /im "${TOOLEXE}" /f'
  Pop $R9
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

; Kolejno: parametr, ostatni wybór, programy zainstalowane wcześniej osobno, a na nowym komputerze wszystkie.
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
    StrCpy $Wybor 7
    ${IfNot} ${AtLeastBuild} 22000 ; menu jest dla Windows 11
      StrCpy $Wybor 6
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
    ${ElseIf} $R1 == "narzedzia"
      StrCpy $Wybor 4
      StrCpy $WyborNowy 1
    ${ElseIf} $R1 == "wszystko"
      StrCpy $Wybor 7
      StrCpy $WyborNowy 1
    ${EndIf}
  ${EndIf}
  ClearErrors
FunctionEnd

Function WyborPageShow
  !insertmacro MUI_HEADER_TEXT "$(W_TYTUL)" "$(W_OPIS)"
  nsDialogs::Create 1018
  Pop $0
  ${NSD_CreateFirstRadioButton} 0 6u 100% 14u "$(W_OBA)"
  Pop $WOba
  ${NSD_CreateAdditionalRadioButton} 0 24u 100% 14u "$(W_MENU)"
  Pop $WMenu
  ${NSD_CreateAdditionalRadioButton} 0 42u 100% 14u "$(W_PASEK)"
  Pop $WPasek
  ${NSD_CreateAdditionalRadioButton} 0 60u 100% 14u "$(W_TYLKO)"
  Pop $WTylko
  ${NSD_CreateCheckbox} 0 86u 100% 14u "$(W_NARZ)"
  Pop $WNarz
  ${NSD_OnClick} $WOba WyborKlik
  ${NSD_OnClick} $WMenu WyborKlik
  ${NSD_OnClick} $WPasek WyborKlik
  ${NSD_OnClick} $WTylko WyborKlik
  IntOp $0 $Wybor & 3
  ${If} $0 = 1
    ${NSD_Check} $WMenu
  ${ElseIf} $0 = 2
    ${NSD_Check} $WPasek
  ${ElseIf} $0 = 3
    ${NSD_Check} $WOba
  ${Else}
    ${NSD_Check} $WTylko
  ${EndIf}
  IntOp $0 $Wybor & 4
  ${If} $0 <> 0
    ${NSD_Check} $WNarz
  ${EndIf}
  Push 0
  Call WyborKlik
  ${NSD_CreateLabel} 0 110u 100% 20u "$(W_OPIS)"
  Pop $0
  nsDialogs::Show
FunctionEnd

; „Tylko narzędzia” zaznacza i blokuje pole narzędzi
Function WyborKlik
  Pop $0
  ${NSD_GetState} $WTylko $0
  ${If} $0 = ${BST_CHECKED}
    ${NSD_Check} $WNarz
    EnableWindow $WNarz 0
  ${Else}
    EnableWindow $WNarz 1
  ${EndIf}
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
  ${NSD_GetState} $WTylko $0
  ${If} $0 = ${BST_CHECKED}
    StrCpy $Wybor 4
  ${EndIf}
  ${NSD_GetState} $WNarz $0
  ${If} $0 = ${BST_CHECKED}
    IntOp $Wybor $Wybor | 4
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
