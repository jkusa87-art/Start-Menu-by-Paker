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
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder b, int n);
  public static void Key(byte k) { uint e = k == 0x5B ? 1u : 0u; keybd_event(k,0,e,UIntPtr.Zero); System.Threading.Thread.Sleep(60); keybd_event(k,0,e|2,UIntPtr.Zero); }
  public static void Click() { mouse_event(2,0,0,0,UIntPtr.Zero); System.Threading.Thread.Sleep(60); mouse_event(4,0,0,0,UIntPtr.Zero); }
  public static string Front() { var b = new StringBuilder(200); GetClassName(GetForegroundWindow(), b, 200); return b.ToString(); }
}
'@
[U]::SetProcessDPIAware() | Out-Null
function Shot($n) { $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height; $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\$Out\$n.png"); $g.Dispose(); $i.Dispose() }
$script:bad = 0
function Check($n, $ok) { if ($ok) { Write-Host "OK   $n" } else { Write-Host "::error::BLAD: $n"; $script:bad++ } }
function Menu { $h = [U]::FindWindow('PakerMenuWnd', [NullString]::Value); $h -ne [IntPtr]::Zero -and [U]::IsWindowVisible($h) }
$dir = "$env:ProgramFiles\Menu Start by Paker"; $exe = "$dir\MenuStart.exe"; $key = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerMenuStart'; $data = "$env:APPDATA\Paker\MenuStart\settings.txt"; $v = (Get-Content VERSION).Trim()
Write-Host (Get-CimInstance Win32_OperatingSystem).Caption (Get-CimInstance Win32_OperatingSystem).Version

$p = Start-Process $Setup '/LANG=1045' -PassThru; Start-Sleep 5; Shot '01-instalator'; Stop-Process $p -Force; Start-Sleep 1
Invoke-WebRequest 'https://github.com/jkusa87-art/Start-Menu-by-Paker/releases/download/v0.1.0/MenuStart-Windows.exe' -OutFile "$env:RUNNER_TEMP\stara.exe"
Start-Process "$env:RUNNER_TEMP\stara.exe" '/S' -Wait; Check 'wersja 0.1.0 zainstalowana' ((Get-ItemProperty $key).DisplayVersion -eq '0.1.0')
Start-Process $Setup '/S' -Wait
Check 'pliki' (Test-Path $exe); Check 'rejestr' ((Get-ItemProperty $key).DisplayVersion -eq $v); Check 'skrot' (Test-Path "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Menu Start by Paker.lnk")
$p = Start-Process $exe "/selftest `"$PWD\$Out\selftest.txt`"" -PassThru -Wait; Check 'testy wewnetrzne' ($p.ExitCode -eq 0); Get-Content "$Out\selftest.txt"

$p = Start-Process $exe '/lang=pl /powertest' -PassThru; Start-Sleep 3; Shot '16-komunikat-zasilania'; Check "komunikat zasilania ($([U]::Front()))" ([U]::FindWindow('#32770', 'Menu Start by Paker') -ne [IntPtr]::Zero -and -not $p.HasExited); $p.CloseMainWindow() | Out-Null; Check 'komunikat zamkniety' ($p.WaitForExit(5000)); if (-not $p.HasExited) { $p | Stop-Process }
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer; Start-Sleep 8 }
[System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Process $exe '/lang=pl'; Start-Sleep 8; Shot '02-ustawienia'
Check 'okno ustawien' ([U]::FindWindow('PakerMenuSet', [NullString]::Value) -ne [IntPtr]::Zero)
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

Start-Process $exe '/exit' -Wait; Start-Sleep 1; Check 'zakonczenie' (-not (Get-Process MenuStart -ErrorAction SilentlyContinue)); Check 'ustawienia zapisane' (Test-Path $data)
$t = (Get-Content $data -Raw) -replace 'style=0', 'style=1' -replace 'theme=0', 'theme=2'; [IO.File]::WriteAllText($data, $t)
Start-Process $exe '/lang=pl /background'; Start-Sleep 6; [U]::Key(0x5B); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{UP}{UP}'); Start-Sleep 1; Shot '08-klasyczne'; Check "klasyczne: nie ma systemowego Start ($([U]::Front()))" ([U]::Front() -eq 'PakerMenuMain'); [U]::Key(0x5B); Start-Sleep 1
Start-Process $exe '/exit' -Wait; Start-Sleep -Milliseconds 300; [IO.File]::WriteAllText($data, ($t -replace 'style=1', 'style=0')); Start-Process $exe '/lang=pl /background'; Start-Sleep 6; [U]::Key(0x5B); Start-Sleep 2; Shot '09-ciemne'; Check 'szybkie ponowne uruchomienie' (Menu); [U]::Key(0x5B)

Start-Process $exe '/exit' -Wait; Start-Sleep 1; $o = Get-Content $data -Raw; [IO.File]::WriteAllText($data, ($o -replace 'theme=2', 'theme=1')); Start-Process $exe '/lang=pl /settings'; Start-Sleep 6; Shot '13-jasne-ustawienia'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{TAB}{DOWN}'); Start-Sleep 1; Shot '14-jasne-menu'; [U]::Key(0x5B); Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('dru'); Start-Sleep 2; Shot '15-jasne-szukanie'; [U]::Key(0x5B); Start-Sleep 1
Start-Process $exe '/exit' -Wait; Start-Sleep 1; & "$PSScriptRoot\skala.ps1" -Exe $exe -Out $Out
foreach ($l in 'de', 'fr', 'uk', 'zh', 'tr') { Start-Process $exe '/exit' -Wait; Start-Sleep 1; Start-Process $exe "/lang=$l /settings"; Start-Sleep 5; Shot "11-$l-ustawienia"; [U]::Key(0x5B); Start-Sleep 2; Shot "12-$l-menu"; [U]::Key(0x5B); Start-Sleep 1 }
Check 'jezyk zapamietany' ((Get-Content $data -Raw) -match 'lang=13')
Start-Process $Setup '/S' -Wait; Start-Sleep 5; Check 'aktualizacja zachowuje dane' ((Test-Path $exe) -and (Test-Path $data)); Check 'po aktualizacji menu znow dziala' ($null -ne (Get-Process MenuStart -ErrorAction SilentlyContinue))
Start-Process "$dir\Odinstaluj.exe" '/S' -Wait; for ($i = 0; $i -lt 30 -and (Test-Path $dir); $i++) { Start-Sleep 1 }
Check 'folder usuniety' (-not (Test-Path $dir)); Check 'rejestr usuniety' (-not (Test-Path $key)); Check 'dane zostaja przy cichym usuwaniu' (Test-Path $data)
Start-Sleep 1; [U]::Key(0x5B); Start-Sleep 3; Shot '10-systemowe-po-usunieciu'
if ($script:bad) { throw "Bledy: $($script:bad)" }
