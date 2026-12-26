# Lists game windows and saves a picture of each (PrintWindow: only the game window, not the desktop)
param([string]$Out)
Add-Type -ReferencedAssemblies System.Drawing @'
using System;using System.Drawing;using System.Runtime.InteropServices;
public class W{ [StructLayout(LayoutKind.Sequential)] public struct R{public int l,t,r,b;}
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h,out R r);
[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint f);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
public static string Shot(IntPtr h,string f){ R r; GetWindowRect(h,out r); int w=r.r-r.l,k=r.b-r.t; if(w<=0||k<=0) return "no size";
 using(var b=new Bitmap(w,k)){ using(var g=Graphics.FromImage(b)){ var d=g.GetHdc(); PrintWindow(h,d,2); g.ReleaseHdc(d);} 
 using(var s=new Bitmap(b,new Size(960,960*k/w))) s.Save(f);} return r.l+","+r.t+" "+w+"x"+k; } }
'@
[void][W]::SetProcessDPIAware()
$i = 0
Get-Process | Where-Object { $_.ProcessName -like 'Journey*' -and $_.Path -like '*\test\*' } | Sort-Object StartTime | ForEach-Object { $i++; "$i pid $($_.Id) '$($_.MainWindowTitle)' responding=$($_.Responding) " + [W]::Shot($_.MainWindowHandle, "$Out\shot$i.png") }
