# Czy opublikowany Menedżer Paker pokazuje program w „System i narzędzia” i potrafi go zainstalować.
param([string]$Out = 'men')
$ErrorActionPreference = 'Stop'; New-Item -ItemType Directory -Force $Out | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing, UIAutomationClient, UIAutomationTypes
Add-Type 'using System; using System.Runtime.InteropServices; public static class U { [DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e); [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y); [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); }'
[U]::SetProcessDPIAware() | Out-Null; $A = [System.Windows.Automation.AutomationElement]
function Shot($n) { $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height; $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\$Out\$n.png"); $g.Dispose(); $i.Dispose() }
function Klik($e) { $r = $e.Current.BoundingRectangle; [U]::SetCursorPos([int]($r.X + $r.Width / 2), [int]($r.Y + $r.Height / 2)) | Out-Null; Start-Sleep -Milliseconds 400; [U]::mouse_event(2,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 80; [U]::mouse_event(4,0,0,0,[UIntPtr]::Zero) }
$s = "$env:RUNNER_TEMP\men.exe"; Invoke-WebRequest 'https://github.com/jkusa87-art/Paker-Menedzer/releases/latest/download/Paker-Menedzer-Windows.exe' -OutFile $s; Start-Process $s '/S' -Wait; Start-Sleep 3
$exe = Get-ChildItem "$env:ProgramFiles", "${env:ProgramFiles(x86)}", "$env:LOCALAPPDATA\Programs" -Recurse -Depth 2 -Filter '*enedzer*.exe' -ErrorAction SilentlyContinue | Select-Object -First 1; Write-Host "Menedzer: $($exe.FullName) $($exe.VersionInfo.ProductVersion)"
$p = Get-Process | Where-Object { $_.Path -eq $exe.FullName } | Select-Object -First 1; if (-not $p) { $p = Start-Process $exe.FullName -PassThru }; Start-Sleep 25; Shot '1-start'
$p = Get-Process -Id $p.Id; $w = $A::FromHandle($p.MainWindowHandle); $all = $w.FindAll('Descendants', [System.Windows.Automation.Condition]::TrueCondition)
$all | ForEach-Object { "$($_.Current.ControlType.ProgrammaticName) | $($_.Current.Name) | $($_.Current.BoundingRectangle)" } | Out-File "$Out\elementy.txt"
$t = $all | Where-Object { $_.Current.Name -match '^(System & tools|System i narzędzia)' } | Select-Object -First 1; if (-not $t) { throw 'BLAD: brak zakladki System i narzedzia' }; Write-Host 'OK   zakladka System i narzedzia'
Klik $t; Start-Sleep 4; Shot '2-narzedzia'; $all = $w.FindAll('Descendants', [System.Windows.Automation.Condition]::TrueCondition)
$all | ForEach-Object { "$($_.Current.ControlType.ProgrammaticName) | $($_.Current.Name) | $($_.Current.BoundingRectangle)" } | Out-File "$Out\elementy2.txt"
$n = $all | Where-Object { $_.Current.Name -match 'Start Menu by Paker|Menu Start by Paker' -and -not $_.Current.IsOffscreen } | Select-Object -First 1; if (-not $n) { throw 'BLAD: brak Menu Start w zakladce' }; Write-Host "OK   Menu Start na liscie: $($n.Current.Name)"
$ny = $n.Current.BoundingRectangle; $b = $all | Where-Object { $q = $_.Current.BoundingRectangle; $_.Current.Name -match '^(Install|Zainstaluj)$' -and $q.Y -gt $ny.Y -and $q.Y -lt $ny.Y + 220 -and $q.X -gt $ny.X -and $q.X -lt $ny.X + 420 } | Sort-Object { $_.Current.BoundingRectangle.X } | Select-Object -First 1; if (-not $b) { throw 'BLAD: brak przycisku instalacji' }
Klik $b; for ($i = 0; $i -lt 60 -and -not (Test-Path "$env:ProgramFiles\Menu Start by Paker\MenuStart.exe"); $i++) { if ($i -eq 4) { Shot '3-instalacja' }; Start-Sleep 2 }; Start-Sleep 6; Shot '4-po-instalacji'
if (-not (Test-Path "$env:ProgramFiles\Menu Start by Paker\MenuStart.exe")) { throw 'BLAD: Menedzer nie zainstalowal programu' }; Write-Host "OK   zainstalowany przez Menedzera: $((Get-ItemProperty 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerMenuStart').DisplayVersion)"
