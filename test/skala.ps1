# Skalowanie 150%: czy menu i ustawienia mieszczą się na ekranie i są we właściwej skali.
param([string]$Exe, [string]$Out = 'win')
$ErrorActionPreference = 'Stop'; Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class D {
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Rr, B; }
  [StructLayout(LayoutKind.Sequential)] public struct MI { public int cb; public R mon, work; public uint f; }
  [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)] public struct DM { [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string n; public short a, b, size, extra; public int fields; public int x, y, o, fo; public short c1, c2, c3, c4, c5; [MarshalAs(UnmanagedType.ByValTStr, SizeConst=32)] public string form; public short lp; public int bpp, w, h, fl, hz, i1, i2, i3, i4, i5, i6, i7, i8; }
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int ChangeDisplaySettingsW(ref DM d, int f);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern bool EnumDisplaySettingsW(string n, int i, ref DM d);
  [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
  [DllImport("user32.dll")] static extern int GetDisplayConfigBufferSizes(uint f, out uint p, out uint m);
  [DllImport("user32.dll")] static extern int QueryDisplayConfig(uint f, ref uint p, byte[] pa, ref uint m, byte[] ma, IntPtr t);
  [DllImport("user32.dll")] static extern int DisplayConfigSetDeviceInfo(byte[] d);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
  [DllImport("user32.dll")] static extern IntPtr MonitorFromWindow(IntPtr h, uint f);
  [DllImport("user32.dll")] static extern bool GetMonitorInfoW(IntPtr h, ref MI m);
  [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
  public static int Res(int w, int h) { var d = new DM(); d.size = (short)Marshal.SizeOf(typeof(DM)); EnumDisplaySettingsW(null, -1, ref d); d.w = w; d.h = h; d.fields = 0x180000; return ChangeDisplaySettingsW(ref d, 0); }
  public static int Scale(int rel) { uint p, m; GetDisplayConfigBufferSizes(2, out p, out m); var pa = new byte[p * 72]; var ma = new byte[m * 64]; int e = QueryDisplayConfig(2, ref p, pa, ref m, ma, IntPtr.Zero); if (e != 0) return e; var b = new byte[24]; BitConverter.GetBytes(-4).CopyTo(b, 0); BitConverter.GetBytes(24).CopyTo(b, 4); Array.Copy(pa, 0, b, 8, 12); BitConverter.GetBytes(rel).CopyTo(b, 20); return DisplayConfigSetDeviceInfo(b); }
  public static R Work(IntPtr h) { var i = new MI(); i.cb = Marshal.SizeOf(typeof(MI)); GetMonitorInfoW(MonitorFromWindow(h, 2), ref i); return i.work; }
  public static R Mon(IntPtr h) { var i = new MI(); i.cb = Marshal.SizeOf(typeof(MI)); GetMonitorInfoW(MonitorFromWindow(h, 2), ref i); return i.mon; }
  public static void Win() { keybd_event(0x5B,0,1,UIntPtr.Zero); System.Threading.Thread.Sleep(60); keybd_event(0x5B,0,3,UIntPtr.Zero); }
}
'@
[D]::SetThreadDpiAwarenessContext([IntPtr](-4)) | Out-Null
$script:bad = 0; function Check($n, $ok) { if ($ok) { Write-Host "OK   $n" } else { Write-Host "::error::BLAD: $n"; $script:bad++ } }
function Shot($n) { $m = [D]::Mon([IntPtr]::Zero); $i = New-Object System.Drawing.Bitmap ($m.Rr - $m.L), ($m.B - $m.T); $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen(0, 0, 0, 0, $i.Size); $i.Save("$PWD\$Out\$n.png"); $g.Dispose(); $i.Dispose() }
function Win($c) { [D]::FindWindow($c, [NullString]::Value) }
Write-Host "rozdzielczosc: $([D]::Res(1920, 1080))"; Start-Sleep 3
foreach ($s in 1, 3) { # stopnie powyzej skali domyslnej
  Write-Host "skala: $([D]::Scale($s))"; Start-Sleep 5
  Start-Process $Exe '/lang=pl /settings'; Start-Sleep 6
  $h = Win 'PakerMenuSet'; $r = New-Object D+R; [D]::GetWindowRect($h, [ref]$r) | Out-Null; $w = [D]::Work($h); $dpi = [D]::GetDpiForWindow($h)
  Write-Host "ustawienia: dpi $dpi, okno $($r.L),$($r.T)-$($r.Rr),$($r.B), obszar $($w.L),$($w.T)-$($w.Rr),$($w.B)"
  Check "skala ustawiona ($([int]($dpi / 0.96))%)" ($dpi -gt 96); Check 'ustawienia mieszcza sie' ($r.L -ge $w.L -and $r.T -ge $w.T -and $r.Rr -le $w.Rr -and $r.B -le $w.B); Shot "20-skala-$dpi-ustawienia"
  [D]::Win(); Start-Sleep 2; $h = Win 'PakerMenuWnd'; [D]::GetWindowRect($h, [ref]$r) | Out-Null; $w = [D]::Work($h)
  Write-Host "menu: $($r.L),$($r.T)-$($r.Rr),$($r.B)"
  Check 'menu otwarte i miesci sie' ([D]::IsWindowVisible($h) -and $r.L -ge $w.L -and $r.T -ge $w.T -and $r.Rr -le $w.Rr -and $r.B -le $w.B); Check 'menu ma wlasciwa szerokosc' ([math]::Abs(($r.Rr - $r.L) - 570 * $dpi / 96) -le 3); Shot "21-skala-$dpi-menu"; [D]::Win(); Start-Sleep 1
}
Start-Process $Exe '/exit' -Wait; Start-Sleep 1; [D]::Scale(0) | Out-Null; [D]::Res(1024, 768) | Out-Null; Start-Sleep 3
if ($script:bad) { throw "Bledy skalowania: $($script:bad)" }
