# tile.ps1 [-Monitor n] [-Go]: the test copies in a 2x2 grid on one monitor (1 2 / 3 4), keeping their size (the game does not rescale: start them with run.ps1 -W 720 -H 480). Without -Go: only lists.
param([int]$Monitor = -1, [switch]$Go)
Add-Type -AssemblyName System.Windows.Forms
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class T { [StructLayout(LayoutKind.Sequential)] public struct R { public int L,T,Ri,B; }
[DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(IntPtr c);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
[DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int t, uint f); }
'@
[void][T]::SetProcessDpiAwarenessContext([IntPtr](-4))
$s = [System.Windows.Forms.Screen]::AllScreens
for ($i=0; $i -lt $s.Count; $i++) { "monitor $i $($s[$i].WorkingArea) primary $($s[$i].Primary)" }
if ($Monitor -lt 0) { $Monitor = [array]::IndexOf($s, ($s | Where-Object Primary)) }
$a = $s[$Monitor].WorkingArea; $w = [Math]::Min(1280, [int][Math]::Floor($a.Width/2)); $t = [int][Math]::Min([Math]::Floor($a.Height/2), $w*9/16+32)
for ($n=1; $n -le 4; $n++) {
  $p = Get-Process -Id (Get-Content "$PSScriptRoot\..\..\runtime\pid$n") -ErrorAction SilentlyContinue
  if (-not $p -or $p.ProcessName -notlike 'Journey*') { "copy ${n}: not running"; continue }
  if ($Go) { [void][T]::SetWindowPos($p.MainWindowHandle, [IntPtr]::Zero, $a.X+(($n-1)%2)*$w, $a.Y+[Math]::Floor(($n-1)/2)*($a.Height-519), 0, 0, 0x0011) }
  $r = New-Object T+R; [void][T]::GetWindowRect($p.MainWindowHandle, [ref]$r); "copy ${n}: $($r.L),$($r.T) $($r.Ri-$r.L)x$($r.B-$r.T)" }
