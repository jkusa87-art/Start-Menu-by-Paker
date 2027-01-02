param([string]$Exe, [string]$Out)
. "$PSScriptRoot\wspolne.ps1"
Set-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize' AppsUseLightTheme 1 -Type DWord
Set-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize' SystemUsesLightTheme 1 -Type DWord
$data = "$env:APPDATA\Paker\MenuStart\settings.txt"; New-Item -ItemType Directory -Force 'C:\Praca' | Out-Null; Copy-Item "$PSScriptRoot\probki\Report.pdf" 'C:\Praca'
function Win($c) { [W]::FindWindow($c, [NullString]::Value) }
function Part($c, $d, $n, $dx, $dy) { [W]::SetCursorPos(1, 1) | Out-Null; $r = [W]::Rect((Win $c)); $y = [math]::Max(0, $r.T - $dy); Region $r.L $y ([math]::Min(1920 - $r.L, $r.Rr - $r.L + $dx)) ($r.B - $y) "$d\$n.png"; Write-Host "$n $($r.L) $($r.T) $($r.Rr) $($r.B)" }
Start-Process $Exe '/lang=pl /background'; Start-Sleep 8; Start-Process $Exe '/exit' -Wait; Start-Sleep 1; Get-Content $data | Write-Host
New-Item -ItemType Directory -Force 'C:\Apps', 'C:\Work' | Out-Null; $sh = New-Object -ComObject WScript.Shell; $pins = ''
foreach ($x in @(@('Notepad','notepad.exe'), @('Calculator','calc.exe'), @('Paint','mspaint.exe'), @('Fonts','charmap.exe'))) { $k = $sh.CreateShortcut("C:\Apps\$($x[0]).lnk"); $k.TargetPath = "C:\Windows\System32\$($x[1])"; $k.Save(); $pins += "`npin=file:C:\Apps\$($x[0]).lnk" }
$o = ((Get-Content $data -Raw) -replace 'theme=0', 'theme=1').TrimEnd() + $pins + "`npin=file:C:\Work`n"; (New-Object -ComObject Shell.Application).MinimizeAll()
foreach ($l in $langs) { $d = "$Out\$l"; New-Item -ItemType Directory -Force $d | Out-Null; [IO.File]::WriteAllText($data, $o); Set-ItemProperty 'HKCU:\Software\Paker\MenuPasek' Tryb 1 -Type DWord
  Safe "$l" { Start-Process $Exe "/lang=$l /background"; Start-Sleep 5; [W]::Key(0x5B); Start-Sleep 2; Part 'PakerMenuWnd' $d 'menu' 0 0
    $r = [W]::Rect((Win 'PakerMenuWnd')); [W]::RClick($r.L + 120, $r.T + 338); Start-Sleep 1; Part 'PakerMenuWnd' $d 'prawy' 260 0; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep -Milliseconds 500
    if (-not [W]::IsWindowVisible((Win 'PakerMenuWnd'))) { [W]::Key(0x5B); Start-Sleep 1 }; [System.Windows.Forms.SendKeys]::SendWait('not'); Start-Sleep 2; Part 'PakerMenuWnd' $d 'szukaj' 0 0
    [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep -Milliseconds 500; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
    [W]::SetCursorPos(700, 450) | Out-Null; Start-Process $Exe '/radial' -Wait; Start-Sleep 2; $q = [W]::Rect((Win 'PakerMenuRad')); Region $q.L $q.T ($q.Rr - $q.L) ($q.B - $q.T) "$d\kolo.png"; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
    if (-not [W]::IsWindowVisible((Win 'PakerMenuWnd'))) { [W]::Key(0x5B); Start-Sleep 2 }; $r = [W]::Rect((Win 'PakerMenuWnd')); [W]::RClick($r.L + 150, $r.T + 430); Start-Sleep 1; Part 'PakerMenuWnd' $d 'ustawienia' 60 0; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
    Start-Process $Exe '/exit' -Wait; Start-Sleep 1; Start-Process $Exe "/lang=$l /settings"; Start-Sleep 5; Part 'PakerMenuSet' $d 'ust' 0 0
    $r = [W]::Rect((Win 'PakerMenuSet')); Write-Host "ust $($r.L) $($r.T) $($r.Rr) $($r.B)"; $k = ($r.Rr - $r.L) / 550; [W]::Click([int]($r.L + 274 * $k), [int]($r.B - (758 - 92) * $k)); Start-Sleep 1; Part 'PakerMenuSet' $d 'wyglad' 0 0; [W]::Click([int]($r.L + 450 * $k), [int]($r.B - (758 - 92) * $k)); Start-Sleep 1; Part 'PakerMenuSet' $d 'ust2' 0 0 }
  Safe "$l exit" { Start-Process $Exe '/exit' -Wait; Start-Sleep 1 }; Get-Process MenuStart -ErrorAction SilentlyContinue | Stop-Process -Force
  Write-Host "$l gotowe" }
exit [int]$zle
