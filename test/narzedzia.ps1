# Narzedzia: instalacja samych narzedzi, prawdziwe skroty klawiszy, strefy, okno na wierzchu, pipeta, tekst z ekranu, wspolpraca z menu i paskiem.
param([string]$Setup, [string]$Out = 'win')
$ErrorActionPreference = 'Stop'; New-Item -ItemType Directory -Force $Out | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class N {
  [StructLayout(LayoutKind.Sequential)] public struct RC { public int L, T, R, B; }
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int t, bool r);
  [DllImport("user32.dll")] static extern int GetWindowLong(IntPtr h, int i);
  [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll")] static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
  [DllImport("user32.dll")] static extern bool SystemParametersInfo(uint a, uint b, out RC r, uint f);
  [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr h, int a, out RC r, int n);
  public static int[] Ramka(IntPtr h) { RC r; DwmGetWindowAttribute(h, 9, out r, 16); return new int[] { r.L, r.T, r.R, r.B }; }
  public static int[] Work() { RC r; SystemParametersInfo(0x30, 0, out r, 0); return new int[] { r.L, r.T, r.R, r.B }; }
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, System.Text.StringBuilder s, int n);
  public static string Przod() { var s = new System.Text.StringBuilder(128); GetClassName(GetForegroundWindow(), s, 128); return s.ToString(); }
  public static bool Top(IntPtr h) { return (GetWindowLong(h, -20) & 8) != 0; }
  public static void Key(byte k, bool up) { keybd_event(k, 0, up ? 2u : 0u, UIntPtr.Zero); System.Threading.Thread.Sleep(40); }
  public static void Skrot(char c) { Key(0x5B, false); Key(0x11, false); Key((byte)c, false); Key((byte)c, true); Key(0x11, true); Key(0x5B, true); }
  public static void Mysz(uint f) { mouse_event(f, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(80); }
  public static void Jedz(int a, int b, int x, int y) { for (int i = 1; i <= 20; i++) { SetCursorPos(a + (x - a) * i / 20, b + (y - b) * i / 20); mouse_event(1, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(25); } }
}
'@
[N]::SetProcessDPIAware() | Out-Null
function Shot($n) { $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height; $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\$Out\$n.png"); $g.Dispose(); $i.Dispose() }
$script:bad = 0
function Check($n, $ok) { if ($ok) { Write-Host "OK   $n" } else { Write-Host "::error::BLAD: $n"; $script:bad++; Shot "blad-$($script:bad)" } }
function Wait($s, $f) { for ($i = 0; $i -lt $s * 4; $i++) { if (& $f) { return $true }; Start-Sleep -Milliseconds 250 }; return $false }
$dir = "$env:ProgramFiles\Menu Start by Paker"; $exe = "$dir\Narzedzia.exe"; $n0 = [NullString]::Value; $runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'; $cfg = "$env:APPDATA\Paker\Tools\narzedzia.txt"
function On($p) { $null -ne (Get-Process $p -ErrorAction SilentlyContinue) }
function Wyb($r = 'HKCU') { (Get-ItemProperty "${r}:\Software\Paker\MenuPasek" -ErrorAction SilentlyContinue).Wybor }
function Auto($n) { (Get-ItemProperty $runKey -ErrorAction SilentlyContinue).$n }
function Widac($k) { $h = [N]::FindWindow($k, $n0); $h -ne [IntPtr]::Zero -and [N]::IsWindowVisible($h) }
function Blisko($a, $b) { for ($i = 0; $i -lt 4; $i++) { if ([math]::Abs($a[$i] - $b[$i]) -gt 3) { return $false } }; $true }
function Schowek { for ($i = 0; $i -lt 20; $i++) { try { return [System.Windows.Forms.Clipboard]::GetText() } catch { Start-Sleep -Milliseconds 200 } } }

# 1. same narzedzia
Start-Process $Setup '/S /MODULY=narzedzia' -Wait; Check 'same narzedzia: dzialaja' (Wait 20 { On 'Narzedzia' }); Start-Sleep 2; Check 'bez menu i paska' (-not (On 'MenuStart') -and -not (On 'PasekZadan')); Check "wybor ($(Wyb))" ((Wyb) -eq 4); Check 'autostart' ((Auto 'PakerTools') -like "*$exe*/background" -and -not (Auto 'PakerMenuStart') -and -not (Auto 'PakerTaskbar'))
Check 'okno narzedzi otwarte' (Wait 8 { Widac 'PakerToolsPanel' }); Shot '01-okno'
$s = Start-Process $exe "/selftest `"$PWD\$Out\selftest.txt`"" -Wait -PassThru; Get-Content "$Out\selftest.txt"; Check 'selftest' ($s.ExitCode -eq 0)
Start-Process $exe '/exit' -Wait; Check 'zamkniecie' (Wait 5 { -not (On 'Narzedzia') }); Start-Process $exe '/lang=pl /background'; Check 'start w tle' (Wait 8 { On 'Narzedzia' }); Start-Sleep 2; Check 'w tle bez okna' (-not (Widac 'PakerToolsPanel'))

# 2. okno do testow: wlasny program, zeby znac jego polozenie i napis
$code = @'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing; [System.Windows.Forms.Application]::EnableVisualStyles()
$f = New-Object System.Windows.Forms.Form; $f.Text = 'Okno testowe Paker'; $f.StartPosition = 'Manual'; $f.Location = '120,120'; $f.ClientSize = '620,300'; $f.BackColor = [System.Drawing.Color]::White
$l = New-Object System.Windows.Forms.Label; $l.Text = 'Hello Paker 2027'; $l.Font = New-Object System.Drawing.Font('Segoe UI', 30); $l.AutoSize = $true; $l.Location = '60,60'; $f.Controls.Add($l)
$p = New-Object System.Windows.Forms.Panel; $p.BackColor = [System.Drawing.Color]::FromArgb(18, 52, 86); $p.Location = '60,170'; $p.Size = '120,80'; $f.Controls.Add($p); [System.Windows.Forms.Application]::Run($f)
'@
Set-Content "$env:RUNNER_TEMP\okno.ps1" $code -Encoding UTF8; $tp = Start-Process powershell "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$env:RUNNER_TEMP\okno.ps1`"" -PassThru
Check 'okno testowe' (Wait 25 { [N]::FindWindow($n0, 'Okno testowe Paker') -ne [IntPtr]::Zero }); Start-Sleep 2; $h = [N]::FindWindow($n0, 'Okno testowe Paker'); $w = [N]::Work(); $mid = [int](($w[0] + $w[2]) / 2)
function Kliknij($x, $y) { [N]::SetCursorPos($x, $y) | Out-Null; Start-Sleep -Milliseconds 150; [N]::Mysz(2); [N]::Mysz(4) }
function Przod { $r = [N]::Ramka($h); Kliknij ($r[0] + 300) ($r[1] + 14); Start-Sleep -Milliseconds 400 }

# 3. strefy: skrot i cyfra, mysz, przeciaganie z Shift
Przod; [N]::Skrot('Z'); Check 'strefy: okno wyboru' (Wait 4 { Widac 'PakerToolsZones' }); Start-Sleep 1; Shot '02-strefy'; [System.Windows.Forms.SendKeys]::SendWait('2'); Start-Sleep 1; $r = [N]::Ramka($h); Check "strefa 2 ($($r -join ',') z $($w -join ','))" (Blisko $r @($mid, $w[1], $w[2], $w[3])); Check 'strefy schowane' (-not (Widac 'PakerToolsZones')); Shot '03-strefa-2'
Przod; [N]::Skrot('Z'); Start-Sleep 1; Kliknij ($w[0] + 200) ($w[1] + 300); Start-Sleep 1; $r = [N]::Ramka($h); Check "strefa 1 mysza ($($r -join ','))" (Blisko $r @($w[0], $w[1], $mid, $w[3]))
[N]::MoveWindow($h, 120, 120, 640, 340, $true) | Out-Null; Start-Sleep 1; $r = [N]::Ramka($h); $x = $r[0] + 300; $y = $r[1] + 14; [N]::SetCursorPos($x, $y) | Out-Null; Start-Sleep -Milliseconds 300; [N]::Mysz(2); [N]::Jedz($x, $y, $x + 60, $y + 40); [N]::Key(0x10, $false); [N]::Jedz($x + 60, $y + 40, $w[2] - 150, 400); Check 'przeciaganie z Shift pokazuje strefy' (Widac 'PakerToolsZones'); Shot '04-przeciaganie'; [N]::Mysz(4); [N]::Key(0x10, $true); Start-Sleep 1; $r = [N]::Ramka($h); Check "upuszczone w strefie 2 ($($r -join ','))" (Blisko $r @($mid, $w[1], $w[2], $w[3]))
[N]::MoveWindow($h, 120, 120, 640, 340, $true) | Out-Null; Start-Sleep 1; $r = [N]::Ramka($h); $x = $r[0] + 300; $y = $r[1] + 14; [N]::SetCursorPos($x, $y) | Out-Null; [N]::Mysz(2); [N]::Jedz($x, $y, $x + 80, $y + 60); $z = Widac 'PakerToolsZones'; [N]::Mysz(4); Start-Sleep 1; $q = [N]::Ramka($h); Check 'bez Shift zwykle przeciaganie' (-not $z -and ($q[2] - $q[0]) -eq ($r[2] - $r[0]))

# 4. okno na wierzchu
Przod; [N]::Skrot('W'); Check 'na wierzchu' (Wait 3 { [N]::Top($h) }); Start-Sleep -Milliseconds 400; Shot '05-na-wierzchu'; Przod; [N]::Skrot('W'); Check 'juz nie na wierzchu' (Wait 3 { -not [N]::Top($h) })

# 5. pipeta
$r = [N]::Ramka($h); $cx = $r[0] + 115; $cy = $r[3] - 90; [N]::SetCursorPos($cx, $cy) | Out-Null; Start-Sleep -Milliseconds 300; [N]::Skrot('K'); Check 'pipeta: zrzut' (Wait 3 { Widac 'PakerToolsSnap' }); Start-Sleep 1; Shot '06-pipeta'; Kliknij $cx $cy; Start-Sleep 1; $t = Schowek; Check "kolor ($t)" ($t -eq '#123456'); Shot '07-kolor'
[N]::Skrot('K'); Start-Sleep 1; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Start-Sleep 1; Check 'Esc zamyka pipete' (-not (Widac 'PakerToolsSnap'))

# 6. tekst z ekranu: caly program i samo rozpoznawanie
[System.Windows.Forms.Clipboard]::SetText('puste'); $r = [N]::Ramka($h); [N]::Skrot([char][int]((Get-Content $cfg | Where-Object { $_ -like 'lit2=*' }) -replace 'lit2=', '')); Check 'tekst: zrzut' (Wait 3 { Widac 'PakerToolsSnap' }); $a = $r[0] + 30; $b = $r[1] + 70; [N]::SetCursorPos($a, $b) | Out-Null; Start-Sleep -Milliseconds 300; [N]::Mysz(2); [N]::Jedz($a, $b, $r[2] - 40, $r[1] + 175); Shot '08-zaznaczanie'; [N]::Mysz(4); Wait 12 { (Schowek) -ne 'puste' } | Out-Null; Start-Sleep 1; Shot '09-tekst'; $t = Schowek
Add-Type -AssemblyName System.Runtime.WindowsRuntime -ErrorAction SilentlyContinue; $bm = New-Object System.Drawing.Bitmap 700, 120; $g = [System.Drawing.Graphics]::FromImage($bm); $g.Clear([System.Drawing.Color]::White); $g.DrawString('Invoice 4821', (New-Object System.Drawing.Font 'Segoe UI', 36), [System.Drawing.Brushes]::Black, 10, 20); $bm.Save("$PWD\$Out\ocr.png"); $e = (Start-Process $exe "/ocr `"$PWD\$Out\ocr.png`" `"$PWD\$Out\ocr.txt`"" -Wait -PassThru).ExitCode; $o = Get-Content "$Out\ocr.txt" -Raw
if ($e -eq 1) { Write-Host "::warning::Ten system nie ma rozpoznawania tekstu; sprawdzony tylko komunikat"; Check 'brak OCR: schowek nietkniety' ($t -eq 'puste') } else { Check "tekst z pliku ($e, $o)" ($o -match '4821'); Check "tekst z ekranu ($t)" ($t -match 'Paker' -and $t -match '2027') }

# 7. mikrofon: brak urzadzenia nie psuje programu
[N]::Skrot('X'); Start-Sleep 1; Shot '10-mikrofon'; Check 'po wyciszaniu program dziala' (On 'Narzedzia')

# 7b. zmiana glosnika: komputer testowy nie ma karty dzwiekowej, wiec tylko komunikat i dalsza praca; stare ustawienia dostaja wolna litere
[N]::Skrot([char][int]((Get-Content $cfg | Where-Object { $_ -like 'lit6=*' }) -replace 'lit6=', '')); Check 'glosnik: dymek' (Wait 4 { Widac 'PakerToolsTip' }); Shot '10b-glosnik'; Check 'po zmianie glosnika program dziala' (On 'Narzedzia')
Start-Process $exe '/exit' -Wait; Wait 5 { -not (On 'Narzedzia') } | Out-Null; $u = Get-Content $cfg | Where-Object { $_ -notmatch '^(lit6|wl6|rog\d)=' } | ForEach-Object { $_ -replace '^lit1=.*', 'lit1=72' }; Set-Content $cfg $u -Encoding ASCII; Start-Process $exe '/background'; Start-Sleep 3; $u = Get-Content $cfg; Check "starsze ustawienia: litera glosnika ($(($u -like 'lit6=*')[0]))" (($u -contains 'lit1=72') -and ($u -like 'lit6=*') -and ($u -notcontains 'lit6=72') -and ($u -notcontains 'lit6=0'))

# 7c. rogi ekranu: domyslnie nic, po wybraniu pulpit; nie w przelocie, nie na pelnym ekranie, raz na jedno wejscie
$pe = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $rx = $pe.Width - 1; function Srodek { [N]::SetCursorPos(700, 500) | Out-Null; Start-Sleep -Milliseconds 400 }
function Zwin { [N]::IsIconic($h) -or [N]::Przod() -match 'Progman|WorkerW' }
Przod; Srodek; [N]::SetCursorPos($rx, 0) | Out-Null; Start-Sleep 2; Check 'rogi domyslnie wylaczone' (-not (Zwin))
Start-Process $exe '/exit' -Wait; Wait 5 { -not (On 'Narzedzia') } | Out-Null; (Get-Content $cfg) -replace '^rog1=.*', 'rog1=1' -replace '^rog0=.*', 'rog0=2' | Set-Content $cfg -Encoding ASCII; Srodek; Start-Process $exe '/background'; Start-Sleep 3
Przod; Srodek; [N]::SetCursorPos($rx, 0) | Out-Null; Start-Sleep -Milliseconds 120; Srodek; Start-Sleep 1; Check 'rog w przelocie nie dziala' (-not (Zwin))
[N]::SetCursorPos($rx, 0) | Out-Null; Check 'rog: pulpit' (Wait 4 { Zwin }); Start-Sleep 2; Check 'rog dziala raz' (Zwin); Shot '10c-rog-pulpit'; Srodek; [N]::SetCursorPos($rx, 0) | Out-Null; Check 'rog drugi raz: okna wracaja' (Wait 4 { -not [N]::IsIconic($h) }); Srodek
Set-Content "$env:RUNNER_TEMP\pelny.ps1" "Add-Type -AssemblyName System.Windows.Forms; `$f = New-Object System.Windows.Forms.Form; `$f.Text = 'Pelny ekran Paker'; `$f.FormBorderStyle = 'None'; `$f.StartPosition = 'Manual'; `$f.Bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; [System.Windows.Forms.Application]::Run(`$f)" -Encoding UTF8
$fp = Start-Process powershell "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$env:RUNNER_TEMP\pelny.ps1`"" -PassThru; Check 'pelny ekran otwarty' (Wait 25 { [N]::FindWindow($n0, 'Pelny ekran Paker') -ne [IntPtr]::Zero }); Start-Sleep 2; $ph = [N]::FindWindow($n0, 'Pelny ekran Paker'); Kliknij 700 500; Start-Sleep 1; [N]::SetCursorPos($rx, 0) | Out-Null; Start-Sleep 2; Check 'rog nie dziala na pelnym ekranie' (-not [N]::IsIconic($ph) -and [N]::Przod() -notmatch 'Progman|WorkerW'); Stop-Process $fp -Force; Srodek
Start-Process $exe "/render `"$PWD\$Out`"" -Wait; Check 'obrazy okna' (Test-Path "$Out\okno2-pl.png")

# 8. ustawienia zostaja, aktualizacja nie zmienia wyboru, program nie dokłada paska ani menu
Start-Process $exe '/settings'; Start-Sleep 2; Shot '11-okno-pl'; Start-Process $Setup '/S' -Wait; Check 'aktualizacja: dalej same narzedzia' ((Wait 20 { On 'Narzedzia' }) -and (Wyb) -eq 4 -and -not (On 'PasekZadan') -and -not (On 'MenuStart')); Check 'ustawienia zapisane' (Test-Path $cfg)

# 9. wszystko razem i zamykanie
Start-Process $Setup '/S /MODULY=wszystko' -Wait; Check 'wszystko dziala' ((Wait 25 { (On 'PasekZadan') -and (On 'MenuStart') -and (On 'Narzedzia') }) -and (Wyb) -eq 7); Start-Sleep 4; Shot '12-wszystko'; Srodek; [N]::SetCursorPos(0, 0) | Out-Null; Check 'rog: menu Start by Paker' (Wait 5 { Widac 'PakerMenuWnd' }); Shot '12b-rog-menu'; [System.Windows.Forms.SendKeys]::SendWait('{ESC}'); Srodek
Start-Process "$dir\MenuStart.exe" '/settings'; Start-Sleep 3; Shot '13-ustawienia-menu'; Start-Process "$dir\PasekZadan.exe" '/settings'; Start-Sleep 3; Shot '14-ustawienia-paska'
Get-Process Narzedzia | Stop-Process -Force; Start-Sleep 1; Check 'awaria narzedzi nie zamyka reszty' ((On 'PasekZadan') -and (On 'MenuStart'))
Start-Process "$dir\MenuStart.exe" '/exit' -Wait; Start-Process "$dir\PasekZadan.exe" '/exit' -Wait; Start-Sleep 1; $p = Start-Process $Setup '/LANG=1045' -PassThru; Start-Sleep 5; [System.Windows.Forms.SendKeys]::SendWait('{ENTER}'); Start-Sleep 2; Shot '15-instalator'; Stop-Process $p -Force; Start-Sleep 1
Start-Process "$dir\Odinstaluj.exe" '/S' -Wait; Check 'odinstalowanie' (Wait 30 { -not (Test-Path $dir) }); Check 'autostart usuniety' (-not (Auto 'PakerTools')); Check 'procesy zamkniete' (-not (On 'Narzedzia')); Stop-Process $tp -Force -ErrorAction SilentlyContinue
if ($script:bad) { throw "Bledy: $($script:bad)" }
exit 0
