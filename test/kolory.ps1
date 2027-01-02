# Okna w kolorze paska: belki, ramki i kolor wyroznienia na Windows 11 oraz powrot kolorow uzytkownika.
param([string]$Setup, [string]$Out = 'win')
$ErrorActionPreference = 'Stop'; New-Item -ItemType Directory -Force $Out | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices; using System.Text;
public static class U {
  [DllImport("uxtheme.dll", EntryPoint="#120")] static extern int Kol(uint[] c, bool f);
  [DllImport("uxtheme.dll", EntryPoint="#122")] static extern int KolSet(uint[] c, bool f);
  public static string Akcent() { var c = new uint[4]; Kol(c, false); return c[1].ToString("x8"); }
  public static void Akcent(string s, string a) { var c = new uint[4]; Kol(c, false); c[0] = Convert.ToUInt32(s, 16); c[1] = Convert.ToUInt32(a, 16); KolSet(c, true); }
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int t, uint f);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern bool SendNotifyMessage(IntPtr h, uint m, IntPtr w, string l);
  public static void Cast() { SendNotifyMessage((IntPtr)0xffff, 0x1a, IntPtr.Zero, "ImmersiveColorSet"); }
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
Get-Process WWAHost, UserOOBEBroker, CloudExperienceHostBroker -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 6 # pierwsze uruchomienie Windows zaslania ekran, a zamkniete otwiera menu Start
function Zapisz($x) { [IO.File]::WriteAllText($data, $x); Remove-ItemProperty 'HKCU:\Software\Paker\MenuPasek' Wspolne -ErrorAction SilentlyContinue }
function Kol($r, $g, $b) { [System.Drawing.Color]::FromArgb($r, $g, $b) }
function Px($x, $y) { $i = New-Object System.Drawing.Bitmap 1, 1; $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen($x, $y, 0, 0, $i.Size); $c = $i.GetPixel(0, 0); $g.Dispose(); $i.Dispose(); $c }
function Blisko($a, $b, $t = 6) { [math]::Abs($a.R - $b.R) -le $t -and [math]::Abs($a.G - $b.G) -le $t -and [math]::Abs($a.B - $b.B) -le $t }
function Belka($h) { $r = [U]::Rect($h); Px ([int](($r[0] + $r[2]) / 2) + 30) ($r[1] + 12) } # srodek belki, z dala od napisu i przyciskow
function Ramka($h, $kol) { Wait 6 { RamkaTeraz $h $kol } } # Windows na wolnej maszynie maluje ramke z opoznieniem
function RamkaTeraz($h, $kol) { $r = [U]::Rect($h); $y = [int](($r[1] + $r[3]) / 2); for ($x = $r[0]; $x -le $r[0] + 14; $x++) { if (Blisko (Px $x $y) $kol 14) { return $true } }; $false } # niewidoczny brzeg okna ma kilka pikseli
function Rej { $d = Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\DWM'; $a = Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Accent'; "$([U]::Akcent()) $('{0:x8}' -f $d.AccentColor) $([BitConverter]::ToString($a.AccentPalette)) auto=$((Get-ItemProperty 'HKCU:\Control Panel\Desktop').AutoColorization)" }
$jasna = Kol 247 238 255; $ciemna = Kol 50 26 78; $fiolet = Kol 132 56 184; $zloto = Kol 244 180 58; $nasz = 'ffb83884'
[U]::Akcent('ff1c641c', 'ff107c10'); Set-ItemProperty 'HKCU:\Control Panel\Desktop' AutoColorization 1 -Type DWord; Start-Sleep 2; $rej0 = Rej; Write-Host "kolory uzytkownika: $rej0"
Start-Process $Setup '/S /MODULY=pasek' -Wait; Check 'pasek dziala' (Wait 20 { BarOn }); Start-Sleep 4; Quit; $x = [IO.File]::ReadAllText($data) -replace '(?m)^skin=\d+', 'skin=1' -replace '(?m)^own=\d+', 'own=1' -replace '(?m)^theme=\d+', 'theme=1'; Check 'domyslnie wlaczone' ($x -match '(?m)^okna=1'); Check 'po zamknieciu kolory uzytkownika' (Wait 10 { (Rej) -eq $rej0 })
Zapisz ($x -replace '(?m)^okna=1', 'okna=0' -replace '(?m)^oknaauto=1\r?\n', ''); Run; Check 'po aktualizacji wlacza sie samo' (Wait 10 { (Rej) -like "$nasz*" }); Quit; $x = $x -replace '(?m)^okna=1', 'okna=0'; Zapisz $x; Run
Start-Process charmap; Start-Sleep 3; $c = (Get-Process charmap).MainWindowHandle; [U]::SetWindowPos($c, -1, 40, 330, 0, 0, 0x41) | Out-Null; [U]::SetForegroundWindow($c) | Out-Null; Start-Sleep 1; $zwykla = Belka $c; Write-Host "belka bez koloru $zwykla"; Shot 'k1-wylaczone'; Check 'wylaczone: niczego nie zmienia' ((Rej) -eq $rej0 -and -not (Blisko $zwykla $jasna 2))
# wlaczenie prawdziwym klikniecem w ustawieniach
function At($x, $y) { $z = [U]::Rect([U]::FindWindow('PakerTaskbarPanel', $n0)); $s = ($z[2] - $z[0]) / 560; [U]::Click([int]($z[0] + $x * $s), [int]($z[1] + $y * $s)) }
function Klik { for ($q = 0; $q -lt 6 -and [U]::Front() -like '*CoreWindow*'; $q++) { [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1 }; Start-Process $exe '/settings'; Start-Sleep 3; At 412 97; Start-Sleep 1; At 147 617; Start-Sleep 3 }
Klik; Shot 'k2-ustawienia'; Check 'przycisk w ustawieniach wlacza' ((Get-Content $data -Raw) -match '(?m)^okna=1'); [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
[U]::SetForegroundWindow($c) | Out-Null; Start-Sleep 3; Shot 'k3-wlaczone'; Check "otwarte okno: belka $(Belka $c)" (Blisko (Belka $c) $jasna); Check 'otwarte okno: ramka w kolorze motywu' (Ramka $c $fiolet); Check "kolor wyroznienia $(Rej)" ((Rej) -like "$nasz $nasz*auto=0")
$q = Start-Process charmap -PassThru; Start-Sleep 2; $q.Refresh(); $n = $q.MainWindowHandle; [U]::SetWindowPos($n, -1, 520, 330, 0, 0, 0x41) | Out-Null; [U]::SetForegroundWindow($n) | Out-Null; Start-Sleep 1; Check "nowe okno: belka $(Belka $n)" (Blisko (Belka $n) $jasna); Check 'nowe okno: ramka' (Ramka $n $fiolet); Check 'nieaktywne okno: zwykla ramka, belka zostaje' (-not (Ramka $c $fiolet) -and (Blisko (Belka $c) $jasna))
Start-Process explorer 'C:\Windows'; Start-Sleep 6; $e = [U]::FindWindow('CabinetWClass', $n0); [U]::SetWindowPos($e, -1, 60, 10, 880, 310, 0x40) | Out-Null; [U]::SetForegroundWindow($e) | Out-Null; Start-Sleep 2; Shot 'k4-eksplorator'; Check 'Eksplorator: ramka w kolorze motywu' (Ramka $e $fiolet); Check "Eksplorator: jednolita gora okna" (Blisko (Px 700 ([U]::Rect($e)[1] + 12)) (Px 700 ([U]::Rect($e)[1] + 36)) 3)
# tryb ciemny Windows: ciemny odcien
$pers = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'; Set-ItemProperty $pers AppsUseLightTheme 0; [U]::Cast(); Start-Sleep 4; [U]::SetForegroundWindow($n) | Out-Null; Start-Sleep 1; Shot 'k5-ciemny'; Check "ciemny: belka $(Belka $n)" (Blisko (Belka $n) $ciemna); Check 'ciemny: ramka' (Ramka $n $zloto); Set-ItemProperty $pers AppsUseLightTheme 1; [U]::Cast(); Start-Sleep 4
# powrot: zamkniecie, awaria, wylacznik
Quit; Start-Sleep 2; Shot 'k6-po-zamknieciu'; Check "zamkniecie: belka $(Belka $n)" (Blisko (Belka $n) $zwykla 14); Check "zamkniecie: kolory uzytkownika $(Rej)" ((Rej) -eq $rej0)
Run; Start-Sleep 2; Check 'po starcie znow kolor motywu' ((Rej) -like "$nasz*" -and (Blisko (Belka $n) $jasna)); $o = 0; [U]::GetWindowThreadProcessId((Bar), [ref]$o) | Out-Null; Stop-Process -Id $o -Force; Check 'awaria: straznik oddaje kolory uzytkownika' (Wait 12 { (Rej) -eq $rej0 }); Start-Sleep 1; Shot 'k7-po-awarii'; Check "awaria: belka $(Belka $n)" (Blisko (Belka $n) $zwykla 14); Wait 15 { -not (Get-Process PasekZadan -ErrorAction SilentlyContinue) } | Out-Null
# awaria razem ze straznikiem (np. brak pradu): nastepny start pamieta kolory uzytkownika
Run; Start-Sleep 2; Get-Process PasekZadan | Stop-Process -Force; Start-Sleep 2; Check 'brak pradu: kolor motywu zostal' ((Rej) -like "$nasz*"); Run; Klik; Check 'wylacznik: zapisany' ((Get-Content $data -Raw) -match '(?m)^okna=0'); [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; Shot 'k8-po-wylaczeniu'; Check "wylacznik: kolory uzytkownika $(Rej)" ((Rej) -eq $rej0); Check "wylacznik: belka $(Belka $n)" (Blisko (Belka $n) $zwykla 14)
Klik; Check 'ustawienia zamkniete przed drugim startem' (Wait 10 { [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep -Milliseconds 300; -not (Panel) }); Start-Process $exe '/background' -Wait; Start-Sleep 2; Check 'drugi start w tle nie otwiera ustawien' (-not (Panel)); Klik; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1
# wlasny wybor uzytkownika zrobiony w tym czasie zostaje
Klik; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); [U]::Akcent('ff0000a0', 'ff2311e8'); Start-Sleep 5; Check 'nowy wybor uzytkownika nie jest nadpisywany' ([U]::Akcent() -eq 'ff2311e8'); Quit; Check "nowy wybor uzytkownika zostaje ($([U]::Akcent()))" ([U]::Akcent() -eq 'ff2311e8')
Run; Start-Sleep 2; Start-Process "$dir\Odinstaluj.exe" '/S' -Wait; Wait 30 { -not (Test-Path $dir) } | Out-Null; Check "odinstalowanie oddaje kolor ($([U]::Akcent()))" (Wait 10 { [U]::Akcent() -eq 'ff2311e8' }); Check 'odinstalowanie: okna bez koloru' (Blisko (Belka $n) $zwykla 14)
Get-Process charmap -ErrorAction SilentlyContinue | Stop-Process
if ($script:bad) { throw "Bledy: $script:bad" }
