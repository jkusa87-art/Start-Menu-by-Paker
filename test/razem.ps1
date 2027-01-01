# Polaczona aplikacja: przejscie z dwoch osobnych programow, wybor w instalatorze i w ustawieniach, niezalezne procesy.
param([string]$Setup, [string]$Out = 'win')
$ErrorActionPreference = 'Stop'; New-Item -ItemType Directory -Force $Out | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices; using System.Text;
public static class U {
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindowEx(IntPtr p, IntPtr a, string c, string t);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder b, int n);
  [StructLayout(LayoutKind.Sequential)] public struct RC { public int L, T, R, B; }
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RC r);
  [DllImport("user32.dll")] static extern bool SystemParametersInfo(uint a, uint b, out RC r, uint f);
  [StructLayout(LayoutKind.Sequential)] struct ABD { public int cb; public IntPtr h; public uint m, e; public RC r; public IntPtr l; }
  [DllImport("shell32.dll")] static extern UIntPtr SHAppBarMessage(uint m, ref ABD d);
  public static uint TrayState() { var d = new ABD(); d.cb = Marshal.SizeOf(typeof(ABD)); return (uint)SHAppBarMessage(4, ref d); }
  public static int[] Rect(IntPtr h) { RC r; GetWindowRect(h, out r); return new int[] { r.L, r.T, r.R, r.B }; }
  public static int[] Work() { RC r; SystemParametersInfo(0x30, 0, out r, 0); return new int[] { r.L, r.T, r.R, r.B }; }
  public static string Front() { var b = new StringBuilder(200); GetClassName(GetForegroundWindow(), b, 200); return b.ToString(); }
  public static IntPtr Tray(uint pid) { IntPtr h = IntPtr.Zero; while ((h = FindWindowEx(IntPtr.Zero, h, "Shell_TrayWnd", null)) != IntPtr.Zero) { uint p; GetWindowThreadProcessId(h, out p); if (p == pid) return h; } return IntPtr.Zero; }
  [DllImport("user32.dll", EntryPoint="CreateWindowExW", CharSet=CharSet.Unicode)] static extern IntPtr Mk(uint x, string c, string t, uint s, int a, int b, int w, int h, IntPtr p, IntPtr m, IntPtr i, IntPtr l);
  [DllImport("user32.dll")] static extern bool DestroyWindow(IntPtr h);
  public static string Obcy() { IntPtr h = Mk(0x80, "STATIC", "obcy pasek", 0x80000000, 0, 0, 10, 10, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero); var d = new ABD(); d.cb = Marshal.SizeOf(typeof(ABD)); d.h = h; d.m = 0x500; var a = SHAppBarMessage(0, ref d); d.e = 0; d.r = new RC { L = 0, T = 0, R = 90, B = 768 }; var q = SHAppBarMessage(3, ref d); System.Threading.Thread.Sleep(700); var w = Work(); SHAppBarMessage(1, ref d); DestroyWindow(h); System.Threading.Thread.Sleep(700); return a + " " + q + " " + w[0] + " " + Work()[0]; }
  static void Btn(int x, int y, uint a, uint b) { SetCursorPos(x, y); System.Threading.Thread.Sleep(250); mouse_event(1,1,0,0,UIntPtr.Zero); System.Threading.Thread.Sleep(150); mouse_event(a,0,0,0,UIntPtr.Zero); System.Threading.Thread.Sleep(60); mouse_event(b,0,0,0,UIntPtr.Zero); }
  public static void Click(int x, int y) { Btn(x, y, 2, 4); } public static void RClick(int x, int y) { Btn(x, y, 8, 16); }
}
'@
[U]::SetProcessDPIAware() | Out-Null
function Shot($n) { $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height; $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\$Out\$n.png"); $g.Dispose(); $i.Dispose() }
$script:bad = 0
function Check($n, $ok) { if ($ok) { Write-Host "OK   $n" } else { Write-Host "::error::BLAD: $n"; $script:bad++; Shot "blad-$($script:bad)" } }
function Wait($s, $f) { for ($i = 0; $i -lt $s * 4; $i++) { if (& $f) { return $true }; Start-Sleep -Milliseconds 250 }; return $false }
$dir = "$env:ProgramFiles\Menu Start by Paker"; $exe = "$dir\PasekZadan.exe"; $key = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerMenuStart'; $data = "$env:APPDATA\Paker\Taskbar\settings.txt"; $runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'; $v = (Get-Content VERSION).Trim(); $n0 = [NullString]::Value
function Real { foreach ($p in Get-Process explorer -ErrorAction SilentlyContinue) { $h = [U]::Tray($p.Id); if ($h -ne [IntPtr]::Zero) { return $h } }; [IntPtr]::Zero }
function RealOn { $h = Real; $h -ne [IntPtr]::Zero -and [U]::IsWindowVisible($h) }
function Bar { [U]::FindWindow('PakerTaskbarBar', $n0) }
function BarOn { $h = Bar; $h -ne [IntPtr]::Zero -and [U]::IsWindowVisible($h) }
function Panel { $h = [U]::FindWindow('PakerTaskbarPanel', $n0); $h -ne [IntPtr]::Zero -and [U]::IsWindowVisible($h) }
function Items { for ($q = 0; $q -lt 20; $q++) { try { return ItemsNow } catch { Start-Sleep -Milliseconds 100 } } }
function ItemsNow { Get-Content "$env:APPDATA\Paker\Taskbar\uklad.txt" -Encoding UTF8 | ForEach-Object { $a = $_ -split '\|'; [pscustomobject]@{ T = [int]$a[0]; X = [int]$a[1]; Y = [int]$a[2]; N = $a[3]; Name = $a[4]; Key = $a[5] } } }
function Item($t, $m = '') { Items | Where-Object { $_.T -eq $t -and ("$($_.Name)|$($_.Key)" -like "*$m*") } | Select-Object -First 1 }
function Quit { Start-Process $exe '/exit' -Wait; Start-Sleep 1 }
function Run($a = '') { Start-Process $exe "/lang=pl /test /background $a"; Wait 12 { BarOn } | Out-Null; Start-Sleep 3 }
$scr = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
Write-Host (Get-CimInstance Win32_OperatingSystem).Caption (Get-CimInstance Win32_OperatingSystem).Version "$($scr.Width)x$($scr.Height)"
Write-Host "obcy pasek bez nas: $([U]::Obcy())"; $state0 = [U]::TrayState(); $work0 = [U]::Work(); Write-Host "pasek Windows: stan $state0, miejsce $($work0 -join ',')"; Shot '00-przed'

$menu = "$dir\MenuStart.exe"; $md = "$env:APPDATA\Paker\MenuStart\settings.txt"; $old = "$env:ProgramFiles\Taskbar by Paker"; $oldKey = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerTaskbar'
function MenuOn { $null -ne (Get-Process MenuStart -ErrorAction SilentlyContinue) }
function PasekOn { $null -ne (Get-Process PasekZadan -ErrorAction SilentlyContinue) }
function Wyb($r = 'HKCU') { (Get-ItemProperty "${r}:\Software\Paker\MenuPasek" -ErrorAction SilentlyContinue).Wybor }
function Auto($n) { (Get-ItemProperty $runKey -ErrorAction SilentlyContinue).$n }
function Usun { Start-Process "$dir\Odinstaluj.exe" '/S' -Wait; Wait 30 { -not (Test-Path $dir) } }
$t = "$env:RUNNER_TEMP\stary-pasek.exe"; $m = "$env:RUNNER_TEMP\stare-menu.exe"
Invoke-WebRequest 'https://github.com/jkusa87-art/Taskbar-by-Paker/releases/download/v0.7.0/Taskbar-Windows.exe' -OutFile $t; Invoke-WebRequest 'https://github.com/jkusa87-art/Start-Menu-by-Paker/releases/download/v0.9.0/MenuStart-Windows.exe' -OutFile $m

# 1. dwa osobne programy z wlasnymi ustawieniami, aktualizacja w trakcie ich dzialania
Start-Process $m '/S' -Wait; Start-Process $t '/S' -Wait; Check 'stare programy dzialaja' ((Wait 15 { BarOn }) -and (MenuOn)); Start-Sleep 4
Start-Process "$old\PasekZadan.exe" '/exit' -Wait; Start-Process $menu '/exit' -Wait; Start-Sleep 2
$x = [IO.File]::ReadAllText($data) -replace '(?m)^skin=\d+', 'skin=2' -replace '(?m)^pin=.*\n', ''; [IO.File]::WriteAllText($data, $x + "pin=C:\Windows\System32\charmap.exe`n")
$x = [IO.File]::ReadAllText($md) -replace '(?m)^theme=\d+', 'theme=2' -replace '(?m)^pin=.*\n', ''; [IO.File]::WriteAllText($md, $x + "pin=file:C:\Windows\win.ini`n")
Start-Process "$old\PasekZadan.exe" '/background'; Start-Process $menu '/background'; Wait 12 { BarOn } | Out-Null; Start-Sleep 4; Shot '01-przed'
Start-Process $Setup '/S' -Wait; Check 'po aktualizacji oba dzialaja' ((Wait 20 { BarOn }) -and (Wait 5 { MenuOn })); Start-Sleep 3; Shot '02-po-aktualizacji'
Check "wybor: oba ($(Wyb 'HKLM'), $(Wyb))" ((Wyb 'HKLM') -eq 3 -and (Wyb) -eq 3); Check 'pasek dziala z nowego folderu' (@(Get-Process PasekZadan | Where-Object Path -ne $exe).Count -eq 0)
Check 'stary pasek usuniety' (-not (Test-Path $old) -and -not (Test-Path $oldKey) -and -not (Test-Path "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Taskbar by Paker.lnk")); Check 'numer wersji' ((Get-ItemProperty $key).DisplayVersion -eq $v)
Check "autostart paska z nowego folderu ($(Auto 'PakerTaskbar'))" ((Auto 'PakerTaskbar') -like "*$exe*/background"); Check 'autostart menu' ((Auto 'PakerMenuStart') -like "*$menu*/background")
$x = [IO.File]::ReadAllText($data); Check 'pasek: motyw i przypiete zostaly' ($x -match '(?m)^skin=2' -and $x -match '(?m)^pin=.*charmap'); Check 'pasek Windows schowany' (-not (RealOn))
$w = Get-ItemProperty 'HKCU:\Software\Paker\MenuPasek'; Check "wspolne: tryb z menu, motyw z paska ($($w.Tryb), $($w.Motyw), $($w.Kolor))" ($w.Tryb -eq 2 -and $w.Motyw -eq 2)
Start-Process $menu '/exit' -Wait; Start-Sleep 2; $x = [IO.File]::ReadAllText($md); Check 'menu: tryb i przypiete zostaly' ($x -match '(?m)^theme=2' -and $x -match '(?m)^pin=.*win\.ini'); Check 'zamkniecie menu nie zamyka paska' (BarOn)
Start-Process $menu '/background'; Start-Sleep 5

# 2. awaria jednego nie wylacza drugiego
Get-Process MenuStart | Stop-Process -Force; Start-Sleep 3; Check 'awaria menu: pasek dziala' (BarOn); Start-Process $menu '/background'; Start-Sleep 5
$o = 0; [U]::GetWindowThreadProcessId((Bar), [ref]$o) | Out-Null; Stop-Process -Id $o -Force; Check 'awaria paska: wraca pasek Windows' (Wait 12 { RealOn }); Check 'awaria paska: menu dziala' (MenuOn)
Start-Process $menu; Check 'skrot z menu Start uruchamia tez pasek' (Wait 15 { BarOn }); Start-Sleep 2; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1

# 3. wybor w ustawieniach
function KlikPasek { $h = [U]::FindWindow('PakerMenuSet', $n0); $q = [U]::Rect($h); $s = [math]::Min(1.0, ($q[2] - $q[0] - 16) / 550); [U]::Click([int]($q[0] + 8 + 147 * $s), [int]($q[3] - 8 - 164 * $s)) }
Start-Process $menu '/settings'; Start-Sleep 3; Shot '03-ustawienia-menu'; KlikPasek; Check 'ustawienia menu: pasek wylaczony' (Wait 12 { -not (PasekOn) }); Start-Sleep 1; Check 'ustawienia menu: wraca pasek Windows' (RealOn); Check 'ustawienia menu: zapis' ((Wyb) -eq 1 -and -not (Auto 'PakerTaskbar')); Shot '04-pasek-wylaczony'
KlikPasek; Check 'ustawienia menu: pasek wlaczony' (Wait 15 { BarOn }); Start-Sleep 2; Check 'ustawienia menu: zapis obu' ((Wyb) -eq 3 -and (Auto 'PakerTaskbar') -like "*$exe*"); Start-Process $menu '/exit' -Wait; Start-Sleep 1; Start-Process $menu '/background'; Start-Sleep 5
function At($x, $y) { $z = [U]::Rect([U]::FindWindow('PakerTaskbarPanel', $n0)); $s = ($z[2] - $z[0]) / 560; [U]::Click([int]($z[0] + $x * $s), [int]($z[1] + $y * $s)) }
Start-Process $exe '/settings'; Start-Sleep 3; At 412 97; Start-Sleep 1; Shot '05-ustawienia-paska'; At 147 565; Check 'ustawienia paska: menu wylaczone' (Wait 10 { -not (MenuOn) }); Start-Sleep 1; Shot '06-menu-wylaczone'; Check 'ustawienia paska: zapis' ((Wyb) -eq 2 -and -not (Auto 'PakerMenuStart'))
Start-Process $Setup '/S' -Wait; Check 'aktualizacja szanuje wybor z ustawien' ((Wait 15 { BarOn }) -and -not (MenuOn) -and (Wyb) -eq 2); Start-Sleep 2

# 3b. wspolny tryb, jezyk, motyw i kolor: zmiana w jednym programie od razu dziala w drugim
Start-Process $Setup '/S /MODULY=oba' -Wait; Wait 20 { BarOn } | Out-Null; Start-Sleep 5
function Wsp($n) { (Get-ItemProperty 'HKCU:\Software\Paker\MenuPasek').$n }
function Klik($x, $y) { $q = [U]::Rect([U]::FindWindow('PakerMenuSet', $n0)); $s = [math]::Min(1.0, ($q[2] - $q[0] - 16) / 550); [U]::Click([int]($q[0] + 8 + $x * $s), [int]($q[3] - 8 - (758 - $y) * $s)); Start-Sleep -Milliseconds 700 }
function Plik($p, $r) { Wait 5 { ([IO.File]::ReadAllText($p)) -match "(?m)^$r" } }
function OtworzMenu { [U]::SetCursorPos(700, 300) | Out-Null; [U]::keybd_event(0x5B, 0, 1, [UIntPtr]::Zero); [U]::keybd_event(0x5B, 0, 3, [UIntPtr]::Zero); Start-Sleep 2 }
Start-Process $menu '/settings'; Start-Sleep 3; Klik 274 88; Shot '10-wyglad'; Klik 273 205; Check 'motyw z menu trafia do paska' ((Plik $data 'skin=1') -and (Wsp 'Motyw') -eq 1); Start-Sleep 1; Shot '11-wrozka'
Klik 99 451; Check 'kolor z menu trafia do paska' ((Plik $data 'color=1') -and (Plik $data 'own=0')); Klik 441 205; Klik 315 451; Check 'kolor motywu wraca' (Plik $data 'own=1'); [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; OtworzMenu; Shot '12-menu-paker-ciemne'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
Start-Process $exe '/settings'; Start-Sleep 3; At 412 97; Start-Sleep 1; At 280 179; Check 'tryb z paska trafia do menu' (Plik $md 'theme=1'); At 280 259; Check 'jezyk z paska trafia do menu' (Plik $md 'lang=1'); [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
$n = 0; foreach ($y in 205, 327) { foreach ($x in 105, 273, 441) { Start-Process $menu '/settings'; Start-Sleep 2; Klik 274 88; Klik $x $y; if ($n -eq 0) { Shot '13-wyglad-jasny' }; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; OtworzMenu; Shot "14-menu-motyw-$n"; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; $n++ } }
Check 'ostatni motyw zapisany w obu' ((Wsp 'Motyw') -eq 5 -and (Plik $data 'skin=5')); Get-Process MenuStart | Stop-Process -Force; Start-Sleep 1; Start-Process $menu '/background'; Start-Sleep 5; OtworzMenu; Shot '15-po-ponownym-uruchomieniu'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1

# 4. wybor w instalatorze
$p = Start-Process $Setup '/LANG=1045' -PassThru; Start-Sleep 5; [System.Windows.Forms.SendKeys]::SendWait('{ENTER}'); Start-Sleep 2; Shot '07-instalator-wybor'; Stop-Process $p -Force; Start-Sleep 1
Start-Process $Setup '/S /MODULY=menu' -Wait; Check 'instalator: samo menu' ((Wait 15 { MenuOn }) -and (Wait 8 { -not (PasekOn) }) -and (Wait 8 { (Wyb) -eq 1 })); Start-Sleep 2; Check 'instalator: samo menu, pasek Windows wrocil' (RealOn); Check 'instalator: bez autostartu paska' (-not (Auto 'PakerTaskbar'))
Start-Process $exe; Start-Sleep 4; Check 'wylaczony pasek nie startuje' (-not (PasekOn))
Start-Process $Setup '/S /MODULY=pasek' -Wait; Check 'instalator: sam pasek' ((Wait 20 { BarOn }) -and -not (MenuOn) -and (Wyb) -eq 2); Shot '08-sam-pasek'
Start-Process $Setup '/S /MODULY=oba' -Wait; Check 'instalator: oba' ((Wait 20 { BarOn }) -and (Wait 5 { MenuOn })); Start-Sleep 3

# 5. odinstalowanie, sam stary pasek, nowy komputer
Check 'folder usuniety' (Usun); Check 'po odinstalowaniu wraca pasek Windows' (Wait 10 { RealOn }); Check 'wpisy usuniete' (-not (Test-Path $key) -and -not (Test-Path 'HKLM:\Software\Paker\MenuPasek') -and -not (Auto 'PakerTaskbar') -and -not (Auto 'PakerMenuStart')); Check 'ustawienia zostaja' ((Test-Path $data) -and (Test-Path $md))
Start-Process $t '/S' -Wait; Wait 15 { BarOn } | Out-Null; Start-Sleep 3; Start-Process $Setup '/S' -Wait; Check 'byl sam pasek: dziala sam pasek' ((Wait 20 { BarOn }) -and -not (MenuOn) -and (Wyb 'HKLM') -eq 2 -and -not (Test-Path $old)); Start-Sleep 2; Usun | Out-Null
Remove-Item -Recurse -Force "$env:APPDATA\Paker\MenuStart", "$env:APPDATA\Paker\Taskbar"; Start-Process $Setup '/S' -Wait; Check 'nowy komputer: oba' ((Wait 20 { BarOn }) -and (Wait 5 { MenuOn })); Start-Sleep 4; Shot '09-nowy-komputer'; Usun | Out-Null; Check 'na koniec wraca pasek Windows' (Wait 10 { RealOn })
if ($script:bad) { throw "Bledy: $($script:bad)" }
exit 0
