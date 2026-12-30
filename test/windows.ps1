# Sprawdza program i instalator na prawdziwym Windowsie z nowym paskiem zadań.
param([string]$Setup, [string]$Out = 'win')
$ErrorActionPreference = 'Stop'; New-Item -ItemType Directory -Force $Out | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing, UIAutomationClient, UIAutomationTypes
Add-Type @'
using System; using System.Runtime.InteropServices; using System.Text;
public static class U {
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [StructLayout(LayoutKind.Sequential)] public struct RC { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RC r);
  public static int[] Rect(IntPtr h) { RC r; GetWindowRect(h, out r); return new int[] { r.L, r.T, r.R, r.B }; }
  public static void Drag(int x, int y, int x2, int y2) { SetCursorPos(x, y); System.Threading.Thread.Sleep(200); mouse_event(2,0,0,0,UIntPtr.Zero); for (int i = 1; i <= 10; i++) { System.Threading.Thread.Sleep(40); SetCursorPos(x + (x2 - x) * i / 10, y + (y2 - y) * i / 10); } System.Threading.Thread.Sleep(100); mouse_event(4,0,0,0,UIntPtr.Zero); System.Threading.Thread.Sleep(300); }
  public static void RClick(int x, int y) { SetCursorPos(x, y); System.Threading.Thread.Sleep(200); mouse_event(8,0,0,0,UIntPtr.Zero); System.Threading.Thread.Sleep(60); mouse_event(16,0,0,0,UIntPtr.Zero); }
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder b, int n);
  public static void Key(byte k) { uint e = k == 0x5B ? 1u : 0u; keybd_event(k,0,e,UIntPtr.Zero); System.Threading.Thread.Sleep(60); keybd_event(k,0,e|2,UIntPtr.Zero); }
  public static void Click() { mouse_event(2,0,0,0,UIntPtr.Zero); System.Threading.Thread.Sleep(60); mouse_event(4,0,0,0,UIntPtr.Zero); }
  [DllImport("user32.dll")] public static extern int GetWindowLong(IntPtr h, int i);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool GetLayeredWindowAttributes(IntPtr h, out uint k, out byte a, out uint f);
  [DllImport("user32.dll")] public static extern bool RegisterHotKey(IntPtr h, int i, uint m, uint k);
  [DllImport("user32.dll")] public static extern bool UnregisterHotKey(IntPtr h, int i);
  public static bool Free(uint k) { bool b = RegisterHotKey(IntPtr.Zero, 77, 9, k); if (b) UnregisterHotKey(IntPtr.Zero, 77); return b; }
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, System.Text.StringBuilder s, int n);
  public static string Title(IntPtr h) { var s = new System.Text.StringBuilder(200); GetWindowTextW(h, s, 200); return s.ToString(); }
  public static int Alpha(IntPtr h) { uint k, f; byte a; return GetLayeredWindowAttributes(h, out k, out a, out f) ? a : -1; }
  public static string Front() { var b = new StringBuilder(200); GetClassName(GetForegroundWindow(), b, 200); return b.ToString(); }
}
'@
[U]::SetProcessDPIAware() | Out-Null
function Shot($n) { $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height; $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\$Out\$n.png"); $g.Dispose(); $i.Dispose() }
$script:bad = 0
function Check($n, $ok) { if ($ok) { Write-Host "OK   $n" } else { Write-Host "::error::BLAD: $n"; $script:bad++ } }
function Menu { $h = [U]::FindWindow('PakerMenuWnd', [NullString]::Value); $h -ne [IntPtr]::Zero -and [U]::IsWindowVisible($h) }
$dir = "$env:ProgramFiles\Menu Start by Paker"; $exe = "$dir\MenuStart.exe"; $key = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerMenuStart'; $data = "$env:APPDATA\Paker\MenuStart\settings.txt"; $v = (Get-Content VERSION).Trim(); $runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
Write-Host (Get-CimInstance Win32_OperatingSystem).Caption (Get-CimInstance Win32_OperatingSystem).Version

$p = Start-Process $Setup '/LANG=1045' -PassThru; Start-Sleep 5; Shot '01-instalator'; Stop-Process $p -Force; Start-Sleep 1
Invoke-WebRequest 'https://github.com/jkusa87-art/Start-Menu-by-Paker/releases/download/v0.1.0/MenuStart-Windows.exe' -OutFile "$env:RUNNER_TEMP\stara.exe"
Start-Process "$env:RUNNER_TEMP\stara.exe" '/S' -Wait; Check 'wersja 0.1.0 zainstalowana' ((Get-ItemProperty $key).DisplayVersion -eq '0.1.0')
Start-Process $Setup '/S' -Wait; Start-Sleep 6
Check 'po cichej instalacji menu dziala' ($null -ne (Get-Process MenuStart -ErrorAction SilentlyContinue)); Check 'autostart wlaczony domyslnie' ((Get-ItemProperty $runKey).PakerMenuStart -like '*MenuStart.exe*/background'); Start-Process $exe '/exit' -Wait; Start-Sleep 1; Remove-Item $data
Check 'pliki' (Test-Path $exe); Check 'rejestr' ((Get-ItemProperty $key).DisplayVersion -eq $v); Check 'skrot' (Test-Path "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Menu Start i Pasek Zadań by Paker.lnk"); Check "sam wybor: menu, bo wczesniej bylo tylko menu" ((Get-ItemProperty "HKLM:\Software\Paker\MenuPasek").Wybor -eq 1 -and -not (Get-Process PasekZadan -ErrorAction SilentlyContinue))
Set-Content "$env:TEMP\proba.txt" 'x'; Invoke-Item "$env:TEMP\proba.txt"; Start-Sleep 6; Get-Process notepad -ErrorAction SilentlyContinue | Stop-Process -Force
$p = Start-Process $exe "/selftest `"$PWD\$Out\selftest.txt`"" -PassThru -Wait; Check 'testy wewnetrzne' ($p.ExitCode -eq 0); Get-Content "$Out\selftest.txt"

$p = Start-Process $exe '/lang=pl /powertest' -PassThru; Start-Sleep 3; Shot '16-komunikat-zasilania'; Check "komunikat zasilania ($([U]::Front()))" ([U]::FindWindow('#32770', 'Menu Start by Paker') -ne [IntPtr]::Zero -and -not $p.HasExited); $p.CloseMainWindow() | Out-Null; Check 'komunikat zamkniety' ($p.WaitForExit(5000)); if (-not $p.HasExited) { $p | Stop-Process }
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }
[System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Process $exe '/lang=pl'; Start-Sleep 8; Shot '02-ustawienia'
Check 'okno ustawien' ([U]::FindWindow('PakerMenuSet', [NullString]::Value) -ne [IntPtr]::Zero)
$h = [U]::FindWindow('PakerMenuSet', [NullString]::Value); $q = [U]::Rect($h); $sk = [math]::Min(1, ($q[2] - $q[0] - 16) / 550); [U]::SetCursorPos($q[0] + 8 + 467 * $sk, $q[3] - 8 - 78 * $sk) | Out-Null; Start-Sleep -Milliseconds 300; [U]::Click(); Start-Sleep 1; Check 'OK zamyka ustawienia' ([U]::FindWindow('PakerMenuSet', [NullString]::Value) -eq [IntPtr]::Zero); Check 'program dziala dalej' ($null -ne (Get-Process MenuStart -ErrorAction SilentlyContinue))
Check 'pasek: lista pobrana' (Test-Path "$env:APPDATA\Paker\MenuStart\banners.json")
[U]::Key(0x5B); Start-Sleep 2; Shot '03-klawisz-win'; Check 'klawisz Win otwiera' (Menu); Check "menu ma fokus ($([U]::Front()))" ([U]::Front() -eq 'PakerMenuWnd')
[U]::Key(0x5B); Start-Sleep 1; Check 'klawisz Win zamyka' (-not (Menu)); Check "nie ma systemowego Start ($([U]::Front()))" ([U]::Front() -notlike '*CoreWindow*')

$root = [System.Windows.Automation.AutomationElement]::FromHandle([U]::FindWindow('Shell_TrayWnd', [NullString]::Value))
$st = $root.FindFirst('Descendants', (New-Object System.Windows.Automation.PropertyCondition ([System.Windows.Automation.AutomationElement]::AutomationIdProperty), 'StartButton'))
if ($st) {
  $r = $st.Current.BoundingRectangle; $x = [int]($r.X + $r.Width / 2); $y = [int]($r.Y + $r.Height / 2); Write-Host "Start: $r"
  [U]::SetCursorPos($x, $y - 5) | Out-Null; Start-Sleep 1; [U]::SetCursorPos($x, $y) | Out-Null; [U]::mouse_event(1, 1, 0, 0, [UIntPtr]::Zero); Start-Sleep 1
  [U]::Click(); Start-Sleep 2; Shot '04-klik-start'; Check 'klikniecie Start otwiera' (Menu)
  [U]::Click(); Start-Sleep 1; Check 'klikniecie Start zamyka' (-not (Menu)); Check "nie ma systemowego Start po kliknieciu ($([U]::Front()))" ([U]::Front() -notlike '*CoreWindow*')
} else { Check 'przycisk Start znaleziony' $false }

[U]::Key(0x5B); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('pow'); Start-Sleep 2; Shot '05-szukanie'
[System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('{UP}{ENTER}'); Start-Sleep 3; Shot '06-wszystkie'
[System.Windows.Forms.SendKeys]::SendWait('{ESC}{ESC}{ESC}'); Start-Sleep 1; Check 'Esc zamyka' (-not (Menu))
[U]::Key(0x5B); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('winver{ENTER}'); Start-Sleep 3; Shot '07-uruchomienie'; Check 'uruchamia program (winver)' ($null -ne (Get-Process winver -ErrorAction SilentlyContinue)); Get-Process winver -ErrorAction SilentlyContinue | Stop-Process

# 0.8.3: prawy przycisk na wpisanym poleceniu i na miejscach po prawej
function Pop { [U]::FindWindow('#32768', [NullString]::Value) -ne [IntPtr]::Zero }
[U]::SetCursorPos(900, 5) | Out-Null; [U]::Key(0x5B); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('cmd'); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{UP}{UP}{UP}'); Start-Sleep 1; $h = [U]::FindWindow('PakerMenuWnd', [NullString]::Value); [U]::Key(0x5D); Start-Sleep 1; Shot '07b-prawy-cmd'; Check 'menu prawego przycisku na cmd' (Pop)
$was = (Get-Process).Id; [System.Windows.Forms.SendKeys]::SendWait('{DOWN}{DOWN}{ENTER}'); Start-Sleep 4; $t = [U]::Title([U]::GetForegroundWindow()); $c = Get-Process cmd -ErrorAction SilentlyContinue | Where-Object { $_.Id -notin $was }; Shot '07c-cmd-administrator'; Check "cmd uruchomione jako administrator ($t)" ($t -match '^Administrator.*cmd' -and $null -ne $c); if ($c) { $c | Stop-Process -Force }
Start-Sleep 1; if (Menu) { [U]::Key(0x5B); Start-Sleep 1 }; [U]::Key(0x5B); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{TAB}' + '{DOWN}' * 7); Start-Sleep 1; [U]::Key(0x5D); Start-Sleep 3; Shot '07d-prawy-ten-komputer'; Check 'menu prawego przycisku na miejscu' (Pop)
[System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; $q = [U]::Rect($h); [U]::RClick($q[2] - 90, $q[1] + 80); Start-Sleep 3; Shot '07e-prawy-mysz'; Check 'prawy przycisk myszy na miejscu' (Pop); [System.Windows.Forms.SendKeys]::SendWait('{UP}{UP}{ENTER}'); Start-Sleep 4; Shot '07f-wlasciwosci'; $w = [U]::GetForegroundWindow(); Check "Wlasciwosci otwarte ($([U]::Title($w)))" ([U]::Title($w) -match 'Properties'); Check 'menu schowane po wyborze' (-not (Menu)); [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; Check 'program dziala po menu miejsc' ($null -ne (Get-Process MenuStart -ErrorAction SilentlyContinue))

Start-Process $exe '/exit' -Wait; Start-Sleep 1; Check 'zakonczenie' (-not (Get-Process MenuStart -ErrorAction SilentlyContinue)); Check 'ustawienia zapisane' (Test-Path $data)
Remove-ItemProperty $runKey PakerMenuStart
$t = (Get-Content $data -Raw) -replace 'style=0', 'style=1' -replace 'theme=0', 'theme=2'; [IO.File]::WriteAllText($data, $t)
Start-Process $exe '/lang=pl /background'; Start-Sleep 6; [U]::Key(0x5B); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{UP}{UP}'); Start-Sleep 1; Shot '08-klasyczne'; Check 'wylaczony autostart nie wraca' (-not (Get-ItemProperty $runKey).PakerMenuStart); Check "klasyczne: nie ma systemowego Start ($([U]::Front()))" ([U]::Front() -eq 'PakerMenuMain'); [U]::Key(0x5B); Start-Sleep 1
Start-Process $exe '/exit' -Wait; Start-Sleep -Milliseconds 300; [IO.File]::WriteAllText($data, ($t -replace 'style=1', 'style=0')); Start-Process $exe '/lang=pl /background'; Start-Sleep 6; [U]::Key(0x5B); Start-Sleep 2; Shot '09-ciemne'; Check 'szybkie ponowne uruchomienie' (Menu); [U]::Key(0x5B)

Start-Process $exe '/exit' -Wait; Start-Sleep 1; $o = Get-Content $data -Raw; [IO.File]::WriteAllText($data, ($o -replace 'theme=2', 'theme=1')); Start-Process $exe '/lang=pl /settings'; Start-Sleep 6; Shot '13-jasne-ustawienia'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{TAB}{DOWN}'); Start-Sleep 1; Shot '14-jasne-menu'; [U]::Key(0x5B); Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('dru'); Start-Sleep 2; Shot '15-jasne-szukanie'; [U]::Key(0x5B); Start-Sleep 1
Start-Process $exe '/exit' -Wait; Start-Sleep 1; & "$PSScriptRoot\skala.ps1" -Exe $exe -Out $Out
# 0.6.0: menu kolowe
function Rad { $h = [U]::FindWindow('PakerMenuRad', [NullString]::Value); $h -ne [IntPtr]::Zero -and [U]::IsWindowVisible($h) }
function WinAltQ { [U]::keybd_event(0x5B, 0, 1, [UIntPtr]::Zero); [U]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 60; [U]::Key(0x51); [U]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero); [U]::keybd_event(0x5B, 0, 3, [UIntPtr]::Zero) }
Start-Process $exe '/exit' -Wait; Start-Sleep 1; $ini = (Get-Content $data -Raw); $o = (Get-Content $data | Where-Object { $_ -notmatch '^pin=' }) + 'pin=file:C:\Windows\System32\charmap.exe'; [IO.File]::WriteAllText($data, ($o -join "`n") + "`n"); Start-Process $exe '/lang=pl /background'; Start-Sleep 7
[U]::SetCursorPos(500, 400) | Out-Null; WinAltQ; Start-Sleep 2; Shot '20-kolowe'; Check 'Win+Alt+Q otwiera menu kolowe' (Rad); Check "menu kolowe bez systemowego Start ($([U]::Front()))" ([U]::Front() -eq 'PakerMenuRad')
[U]::SetCursorPos(620, 400) | Out-Null; Start-Sleep -Milliseconds 300; [U]::SetCursorPos(640, 400) | Out-Null; Start-Sleep 1; Shot '21-kolowe-wybor'; WinAltQ; Start-Sleep 1; Check 'Win+Alt+Q zamyka' (-not (Rad))
[U]::SetCursorPos(500, 400) | Out-Null; WinAltQ; Start-Sleep 1; [U]::SetCursorPos(500, 260) | Out-Null; Start-Sleep -Milliseconds 300; [U]::Click(); Start-Sleep 3; Check 'klikniecie uruchamia (charmap)' ($null -ne (Get-Process charmap -ErrorAction SilentlyContinue)); Check 'po uruchomieniu znika' (-not (Rad)); Get-Process charmap -ErrorAction SilentlyContinue | Stop-Process
[U]::SetCursorPos(5, 5) | Out-Null; Start-Process $exe '/radial' -Wait; Start-Sleep 1; $q = [U]::Rect([U]::FindWindow('PakerMenuRad', [NullString]::Value)); Check "przy krawedzi miesci sie na ekranie ($($q -join ','))" ((Rad) -and $q[0] -ge 0 -and $q[1] -ge 0); [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; Check 'Esc zamyka kolowe' (-not (Rad))
Start-Process $exe '/exit' -Wait; Start-Sleep 1; [IO.File]::WriteAllText($data, ($ini -replace 'radial=1', 'radial=0')); Start-Process $exe '/lang=pl /background'; Start-Sleep 6; WinAltQ; Start-Sleep 1; Check 'wylaczone nie reaguje na skrot' (-not (Rad)); Start-Process $exe '/exit' -Wait; Start-Sleep 1; [IO.File]::WriteAllText($data, $ini)
# 0.7.0: menu okna, na oknie innego programu
Start-Process $exe '/exit' -Wait; Start-Sleep 1; Write-Host "wolne skroty Win+Alt: $(('QWOZEXSVCAJLNUY'.ToCharArray() | Where-Object { [U]::Free([uint32]$_) }) -join '')"; [IO.File]::WriteAllText($data, $ini); Start-Process $exe '/lang=pl /background'; Start-Sleep 6
$form = Start-Process powershell -PassThru -ArgumentList '-NoProfile', '-Command', "Add-Type -AssemblyName System.Windows.Forms; `$f = New-Object System.Windows.Forms.Form; `$f.Text = 'ProbaOkna'; `$f.StartPosition = 'Manual'; `$f.Location = New-Object System.Drawing.Point 200, 150; `$f.Size = New-Object System.Drawing.Size 500, 320; `$f.WindowState = 'Normal'; [System.Windows.Forms.Application]::Run(`$f)"
$o = [IntPtr]::Zero; for ($i = 0; $i -lt 30 -and $o -eq [IntPtr]::Zero; $i++) { Start-Sleep 1; $o = [U]::FindWindow([NullString]::Value, 'ProbaOkna') }; Check 'okno probne' ($o -ne [IntPtr]::Zero); Start-Sleep 1
function Focus { $q = [U]::Rect($o); [U]::SetCursorPos($q[0] + 200, $q[1] + 15) | Out-Null; Start-Sleep -Milliseconds 300; [U]::Click(); Start-Sleep -Milliseconds 500 }
function WinAltO { [U]::keybd_event(0x5B, 0, 1, [UIntPtr]::Zero); [U]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 60; [U]::Key(0x4F); [U]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero); [U]::keybd_event(0x5B, 0, 3, [UIntPtr]::Zero); Start-Sleep 1 }
function Pick($k) { WinAltO; [System.Windows.Forms.SendKeys]::SendWait($k); Start-Sleep 1 }
if (-not [U]::IsWindowVisible($o)) { Write-Host 'okno probne niewidoczne' }; Focus; Write-Host "na wierzchu przed skrotem: $([U]::Front()) skrot zajety przez program: $(-not [U]::Free(0x4F))"; WinAltO; Shot '22-menu-okna'; Check 'Win+Alt+O otwiera menu okna' ([U]::FindWindow('#32768', [NullString]::Value) -ne [IntPtr]::Zero); [System.Windows.Forms.SendKeys]::SendWait('{DOWN}{ENTER}'); Start-Sleep 1
Check 'okno na wierzchu' (([U]::GetWindowLong($o, -20) -band 8) -ne 0); Pick '{DOWN}{DOWN}{RIGHT}{DOWN}{DOWN}{DOWN}{ENTER}'; Check "przezroczystosc 30% ($([U]::Alpha($o)))" ([U]::Alpha($o) -eq 178); Shot '23-przezroczyste'
$q = [U]::Rect($o); Pick '{DOWN}{DOWN}{DOWN}{ENTER}'; $z = [U]::Rect($o); Check "zwiniete ($($z[3] - $z[1]))" (($z[3] - $z[1]) -lt 60); Shot '24-zwiniete'
Pick '{UP}{ENTER}'; $z = [U]::Rect($o); Check 'przywrocone zwykle okno' (($z[3] - $z[1]) -eq ($q[3] - $q[1]) -and ([U]::GetWindowLong($o, -20) -band 8) -eq 0 -and [U]::Alpha($o) -eq -1)
Pick '{DOWN}{DOWN}{DOWN}{DOWN}{ENTER}'; Check 'schowane przy zegarze' (-not [U]::IsWindowVisible($o)); Shot '25-schowane'; Pick '{UP}{ENTER}'; Check 'pokazane z menu' ([U]::IsWindowVisible($o))
Focus; Pick '{DOWN}{DOWN}{DOWN}{DOWN}{ENTER}'; Check 'schowane drugi raz' (-not [U]::IsWindowVisible($o)); Start-Process $exe '/exit' -Wait; Start-Sleep 2; Check 'zakonczenie programu oddaje okno' ([U]::IsWindowVisible($o))
Start-Process $exe '/lang=pl /background'; Start-Sleep 6; Focus; Pick '{DOWN}{DOWN}{DOWN}{DOWN}{ENTER}'; Check 'schowane trzeci raz' (-not [U]::IsWindowVisible($o)); Get-Process MenuStart | Stop-Process -Force; Start-Sleep 1; Check 'po awarii jeszcze schowane' (-not [U]::IsWindowVisible($o)); Start-Process $exe '/lang=pl /background'; Start-Sleep 5; Check 'po awarii okno wraca' ([U]::IsWindowVisible($o))
Stop-Process $form -Force -ErrorAction SilentlyContinue
# 0.8.0: kapsula z zegarem i minutnikiem
Start-Process $exe '/exit' -Wait; Start-Sleep 1; $o = [IO.File]::ReadAllText($data); [IO.File]::WriteAllText($data, ($o -replace 'capsule=0', 'capsule=1')); Start-Process $exe '/lang=pl /background'; Start-Sleep 6
$c = [U]::FindWindow('PakerMenuCap', [NullString]::Value); function CapText { [U]::Title($c) }; function Cap { [U]::IsWindowVisible($c) }
$q = [U]::Rect($c); Check "kapsula widoczna u gory ($($q -join ',')) [$(CapText)]" ((Cap) -and $q[1] -eq 0 -and $q[2] -gt $q[0] + 100); Shot '26-kapsula'
$x = $q[2] - 24; $volume = (CapText) -match '%'; if ($volume) { $x = $q[0] + 175 }; [U]::SetCursorPos($x, $q[1] + 18) | Out-Null; Start-Sleep -Milliseconds 400; [U]::Click(); Start-Sleep 1; Shot '27-minutnik-menu'; Check 'menu minutnika' ([U]::FindWindow('#32768', [NullString]::Value) -ne [IntPtr]::Zero)
[System.Windows.Forms.SendKeys]::SendWait('{DOWN}{ENTER}'); Start-Sleep 3; Check "minutnik odlicza [$(CapText)]" ((CapText) -match '0:5\d'); Shot '28-minutnik'
$q = [U]::Rect($c); [U]::Drag($q[0] + 40, $q[1] + 18, $q[0] + 340, $q[1] + 318); Start-Sleep 1; $z = [U]::Rect($c); Check "przesuniecie kapsuly ($($z -join ','))" ([math]::Abs($z[1] - 300) -lt 8 -and $z[0] -gt $q[0] + 100)
for ($i = 0; $i -lt 70 -and (CapText) -notmatch 'Koniec czasu'; $i++) { Start-Sleep 1 }; Check "koniec czasu [$(CapText)]" ((CapText) -match 'Koniec czasu'); Shot '29-koniec-czasu'
$q = [U]::Rect($c); [U]::SetCursorPos($q[2] - 40, $q[1] + 18) | Out-Null; Start-Sleep -Milliseconds 400; [U]::Click(); Start-Sleep 1; Check 'klikniecie wylacza alarm' ((CapText) -notmatch 'Koniec czasu')
$q = [U]::Rect($c); [U]::RClick($q[0] + 40, $q[1] + 18); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('{DOWN}{DOWN}{ENTER}'); Start-Sleep 2; Check 'wylaczenie kapsuly' (-not (Cap)); Check 'kapsula: zapis ustawien' ([IO.File]::ReadAllText($data) -match 'capsule=0' -and [IO.File]::ReadAllText($data) -match 'capy=')
# 0.5.0: przypiete foldery i pliki, przeciaganie, rozmiar, ostatnie pliki, nowe programy
Start-Process $exe '/exit' -Wait; Start-Sleep 1
$txt = "$env:USERPROFILE\Documents\Raport testowy.txt"; Set-Content $txt 'test'; Invoke-Item $txt; Start-Sleep 5; Get-Process notepad -ErrorAction SilentlyContinue | Stop-Process -Force
$pr = "$env:APPDATA\Microsoft\Windows\Start Menu\Programs"; New-Item -ItemType Directory -Force "$pr\Folder Testowy" | Out-Null
$sh = New-Object -ComObject WScript.Shell; $k = $sh.CreateShortcut("$pr\Folder Testowy\Program Testowy.lnk"); $k.TargetPath = "$env:windir\System32\charmap.exe"; $k.Save()
$k = $sh.CreateShortcut("$pr\Notatnik Testowy.lnk"); $k.TargetPath = "$env:windir\System32\notepad.exe"; $k.Save()
$o = (Get-Content $data | Where-Object { $_ -notmatch '^pin=' }) + 'pin=file:C:\Windows\win.ini', 'pin=dir:\folder testowy', 'pin=file:C:\Windows\Web'; [IO.File]::WriteAllText($data, ($o -join "`n") + "`n")
function Pins { ((Get-Content $data | Where-Object { $_ -match '^pin=' }) -replace '^pin=', '') -join '|' }
Start-Process $exe '/lang=pl /background'; Start-Sleep 6; [U]::Key(0x5B); Start-Sleep 2; Shot '30-przypiete'
$h = [U]::FindWindow('PakerMenuWnd', [NullString]::Value); $q = [U]::Rect($h)
[U]::Drag($q[0] + 120, $q[1] + 37, $q[0] + 120, $q[1] + 121); Shot '31-po-przeciagnieciu'; Check "przeciaganie zmienia kolejnosc ($(Pins))" ((Pins) -eq 'dir:\folder testowy|file:C:\Windows\Web|file:C:\Windows\win.ini'); Check 'przeciaganie nie zamyka menu' (Menu)
[U]::SetCursorPos($q[0] + 120, $q[1] + 37) | Out-Null; Start-Sleep -Milliseconds 300; [U]::Click(); Start-Sleep 1; Shot '32-rozwiniety-folder'; Check 'folder rozwija sie w menu' (Menu)
[U]::Drag($q[2] - 3, $q[1] + 300, $q[2] + 77, $q[1] + 300); $z = [U]::Rect($h); Shot '33-szersze'; Check "zmiana szerokosci ($($z[2] - $z[0]))" ([math]::Abs(($z[2] - $z[0]) - ($q[2] - $q[0]) - 80) -le 5)
[U]::Key(0x5B); Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 2; $z2 = [U]::Rect($h); Check 'rozmiar zapamietany' (($z2[2] - $z2[0]) -eq ($z[2] - $z[0]))
# wielkosc calego menu za rog
$a = [U]::Rect($h); [U]::Drag($a[2] - 4, $a[1] + 4, $a[2] - 200, $a[1] + 190); Start-Sleep 1; $b = [U]::Rect($h); Shot '33b-mniejsze'; $sk = ($b[2] - $b[0]) / ($a[2] - $a[0]); Check "menu mniejsze za rog ($([math]::Round($sk, 2)))" ($sk -lt .85 -and $sk -gt .45 -and [math]::Abs(($b[3] - $b[1]) / ($a[3] - $a[1]) - $sk) -lt .02); Check 'lewy bok i dol menu stoja' ([math]::Abs($a[0] - $b[0]) -le 2 -and [math]::Abs($a[3] - $b[3]) -le 2); Check 'menu zostaje otwarte' (Menu)
[System.Windows.Forms.SendKeys]::SendWait('notatnik'); Start-Sleep 2; Shot '33c-mniejsze-szukanie'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 1; if (Menu) { [U]::Key(0x5B); Start-Sleep 1 }; Start-Process $exe '/exit' -Wait; Start-Sleep 1; Start-Process $exe '/lang=pl /background'; Start-Sleep 6; [U]::Key(0x5B); Start-Sleep 2; $h = [U]::FindWindow('PakerMenuWnd', [NullString]::Value); $c = [U]::Rect($h); Check 'wielkosc menu zapamietana po ponownym uruchomieniu' ([math]::Abs(($c[2] - $c[0]) - ($b[2] - $b[0])) -le 2 -and [math]::Abs(($c[3] - $c[1]) - ($b[3] - $b[1])) -le 2)
[U]::SetCursorPos($c[2] - 4, $c[1] + 4) | Out-Null; Start-Sleep -Milliseconds 300; [U]::Click(); [U]::Click(); Start-Sleep 1; $c = [U]::Rect($h); Check "podwojne klikniecie rogu przywraca wielkosc ($($c -join ','))" ([math]::Abs(($c[2] - $c[0]) - ($a[2] - $a[0])) -le 3)
Check 'podwojne klikniecie rogu niczego nie otwiera' (Menu); [U]::SetCursorPos(5, 5) | Out-Null; Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('raport'); Start-Sleep 2; Shot '34-szukanie-pliku'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
[System.Windows.Forms.SendKeys]::SendWait('{TAB}{DOWN}{DOWN}{DOWN}{DOWN}{DOWN}{DOWN}{ENTER}'); Start-Sleep 2; Shot '35-ostatnie-pliki'; Check 'lista ostatnich plikow otwarta' ([U]::FindWindow('#32768', [NullString]::Value) -ne [IntPtr]::Zero); [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
[U]::Key(0x5B); Start-Sleep 1; if (-not (Menu)) { [U]::Key(0x5B); Start-Sleep 1 }; [System.Windows.Forms.SendKeys]::SendWait('notatnik testowy'); Start-Sleep 2; [U]::Key(0x5D); Start-Sleep 2; Shot '36-pliki-programu'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 1; if (Menu) { [U]::Key(0x5B); Start-Sleep 1 }
[U]::Key(0x5B); Start-Sleep 1; $z = [U]::Rect($h); [U]::RClick($z[0] + 150, $z[1] + 400); Start-Sleep 1; Shot '37-dodaj-wlasne'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
Start-Process $exe '/exit' -Wait; Start-Sleep 1; $o = (Get-Content $data -Raw) -replace 'allfirst=0', 'allfirst=1' -replace 'size=2', 'size=1' -replace 'power=1', 'power=3'; [IO.File]::WriteAllText($data, $o); Start-Process $exe '/lang=pl /background'; Start-Sleep 6; [U]::Key(0x5B); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{DOWN}{RIGHT}'); Start-Sleep 1; Shot '38-pelna-lista'; [U]::Key(0x5B); Start-Sleep 1; Start-Process $exe '/settings'; Start-Sleep 3; Shot '39-ustawienia-nowe'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
Start-Process $exe '/exit' -Wait; Start-Sleep 1; $o = (Get-Content $data -Raw) -replace 'style=0', 'style=1'; [IO.File]::WriteAllText($data, $o); Start-Process $exe '/lang=pl /background'; Start-Sleep 6; [U]::Key(0x5B); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{DOWN}{DOWN}'); Start-Sleep 1; Shot '40-klasyczne-przypiete'; [U]::Key(0x5B); Start-Sleep 1
Start-Process $exe '/exit' -Wait; Start-Sleep 1; [IO.File]::WriteAllText($data, ($o -replace 'style=1', 'style=0' -replace 'size=1', 'size=0' -replace 'allfirst=1', 'allfirst=0' -replace 'power=3', 'power=1')); Remove-Item -Recurse "$pr\Folder Testowy", "$pr\Notatnik Testowy.lnk"
foreach ($l in 'de', 'fr', 'uk', 'zh', 'tr') { Start-Process $exe '/exit' -Wait; Start-Sleep 1; Start-Process $exe "/lang=$l /settings"; Start-Sleep 5; Shot "11-$l-ustawienia"; [U]::Key(0x5B); Start-Sleep 2; Shot "12-$l-menu"; [U]::Key(0x5B); Start-Sleep 1 }
Check 'jezyk zapamietany' ((Get-Content $data -Raw) -match 'lang=13')
Start-Process $Setup '/S' -Wait; Start-Sleep 5; Check 'aktualizacja zachowuje dane' ((Test-Path $exe) -and (Test-Path $data)); Check 'po aktualizacji menu znow dziala' ($null -ne (Get-Process MenuStart -ErrorAction SilentlyContinue))
$ws = New-Object -ComObject WScript.Shell; $desk = [Environment]::GetFolderPath('DesktopDirectory'); $pub = [Environment]::GetFolderPath('CommonDesktopDirectory')
foreach ($p in "$desk\Menu Zażółć.lnk", "$pub\Menu test.lnk") { $k = $ws.CreateShortcut($p); $k.TargetPath = $exe; $k.Save() }; $k = $ws.CreateShortcut("$desk\Obcy.lnk"); $k.TargetPath = "$env:windir\System32\notepad.exe"; $k.Save()
Start-Process "$dir\Odinstaluj.exe" '/S' -Wait; for ($i = 0; $i -lt 30 -and (Test-Path $dir); $i++) { Start-Sleep 1 }
Check 'skroty z pulpitu usuniete' (-not (Test-Path "$desk\Menu Zażółć.lnk") -and -not (Test-Path "$pub\Menu test.lnk")); Check 'obcy skrot zostaje' (Test-Path "$desk\Obcy.lnk"); Check 'folder usuniety' (-not (Test-Path $dir)); Check 'rejestr usuniety' (-not (Test-Path $key)); Check 'dane zostaja przy cichym usuwaniu' (Test-Path $data)
Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 3; Shot '10-systemowe-po-usunieciu'
if ($script:bad) { throw "Bledy: $($script:bad)" }
