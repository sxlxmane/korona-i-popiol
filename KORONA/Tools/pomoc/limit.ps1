# uruchamia program z twardym limitem: 12 GB pamięci razem z dziećmi, połowa procesora, niski priorytet. Po przekroczeniu pada zadanie, nie komputer.
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class Zad {
 [StructLayout(LayoutKind.Sequential)] struct B { public long a, b; public uint F; public UIntPtr mn, mx; public uint ap; public UIntPtr Af; public uint Pr, Sc; }
 [StructLayout(LayoutKind.Sequential)] struct E { public B b; public ulong i1, i2, i3, i4, i5, i6; public UIntPtr PM, JM, pp, pj; }
 [DllImport("kernel32", CharSet = CharSet.Unicode)] static extern IntPtr CreateJobObject(IntPtr a, string n);
 [DllImport("kernel32", SetLastError = true)] static extern bool SetInformationJobObject(IntPtr j, int k, ref E e, int n);
 [DllImport("kernel32", SetLastError = true)] static extern bool AssignProcessToJobObject(IntPtr j, IntPtr p);
 [DllImport("kernel32")] static extern IntPtr GetCurrentProcess();
 public static bool Zaloz(ulong bajty, ulong rdzenie) { var j = CreateJobObject(IntPtr.Zero, null); var e = new E(); e.b.F = 0x200 | 0x10 | 0x20; e.b.Pr = 0x4000; e.b.Af = (UIntPtr)rdzenie; e.JM = (UIntPtr)bajty;
  return SetInformationJobObject(j, 9, ref e, Marshal.SizeOf(e)) && AssignProcessToJobObject(j, GetCurrentProcess()); } }
'@
if (-not [Zad]::Zaloz(12GB, 0x3F)) { Write-Output 'LIMIT NIE DZIALA, nie uruchamiam'; exit 97 }
$r = @($args | Select-Object -Skip 1 | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } })
$i = New-Object Diagnostics.ProcessStartInfo $args[0], ($r -join ' '); $i.UseShellExecute = $false
$p = [Diagnostics.Process]::Start($i); $p.WaitForExit(); exit $p.ExitCode
