# quiet.ps1 [-Level 0.001]: volume of the running test copies: too low to hear, enough to record (a muted copy records as silence). Afterwards: -Level 1 and mute.ps1
# mute.ps1 [-On]: silence the running test copies only (process ids from runtime/pid1..4); -On gives the sound back.
param([float]$Level=0.001)
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Collections.Generic;
[ComImport, Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class Enumerator {}
[Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IEnum { int a(); [PreserveSig] int GetDefaultAudioEndpoint(int flow,int role,out IDev d); }
[Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IDev { [PreserveSig] int Activate(ref Guid id,int ctx,IntPtr p,[MarshalAs(UnmanagedType.IUnknown)] out object o); }
[Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IMgr { int a(); int b(); [PreserveSig] int GetSessionEnumerator(out IList l); }
[Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IList { [PreserveSig] int GetCount(out int n); [PreserveSig] int GetSession(int i,out ICtl c); }
[Guid("bfb7ff88-7239-4fc9-8fa2-07c950be9c6d"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ICtl { int a(); int b(); int c(); int d(); int e(); int f(); int g(); int h(); int i(); int j(); int k(); [PreserveSig] int GetProcessId(out uint pid); }
[Guid("87CE5498-68D6-44E5-9215-6DA47EF883D8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IVol { [PreserveSig] int SetMasterVolume(float v,ref Guid c); [PreserveSig] int GetMasterVolume(out float v); [PreserveSig] int SetMute(bool m,ref Guid ctx); [PreserveSig] int GetMute(out bool m); }
public static class Quiet { public static void Set(uint[] ids,float lv){ IDev d; ((IEnum)new Enumerator()).GetDefaultAudioEndpoint(0,1,out d); Guid g=typeof(IMgr).GUID, z=Guid.Empty; object o; d.Activate(ref g,23,IntPtr.Zero,out o); IList l; ((IMgr)o).GetSessionEnumerator(out l); int n; l.GetCount(out n);
 for(int i=0;i<n;i++){ ICtl c; l.GetSession(i,out c); uint p; c.GetProcessId(out p); if(Array.IndexOf(ids,p)<0) continue; IVol v=(IVol)c; v.SetMasterVolume(lv,ref z); v.SetMute(false,ref z); float m; v.GetMasterVolume(out m); Console.WriteLine("copy "+p+" volume "+m); } } }
'@
$ids = 1..4 | ForEach-Object { $f="D:\DEV\JourneyTogether\runtime\pid$_"; if(Test-Path $f){ $p=Get-Process -Id ([int](Get-Content $f)) -ErrorAction SilentlyContinue; if($p -and $p.Path -like '*\JourneyTogether\*'){ [uint32]$p.Id } } }
if($ids){ [Quiet]::Set([uint32[]]$ids, $Level) } else { 'no test copies are running' }
