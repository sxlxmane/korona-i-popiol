# Buduje Paczka/KoronaIPopiol-Instalator.exe kompilatorem, który jest w każdym Windows; obrazy i czcionki bierze z gry.
# powershell -ExecutionPolicy Bypass -File KORONA/Tools/instalator/zbuduj.ps1
$ErrorActionPreference = 'Stop'
$T = $PSScriptRoot; $K = Split-Path (Split-Path $T); $Wy = Join-Path (Split-Path $K) 'Paczka\KoronaIPopiol-Instalator.exe'
$Tmp = Join-Path $K 'Intermediate\instalator'; New-Item -ItemType Directory -Force $Tmp | Out-Null
$F = @{ 'obrazy/tlo.jpg' = "$T\tlo.jpg"; 'obrazy/ikona.ico' = "$K\Build\Windows\Application.ico" }
foreach ($n in 'herb','tytul','iskra','panel','pole','tor','tor_pelny','galka','medalion','med_zamknij','przycisk_normal','przycisk_hover','przycisk_wcisniety','przycisk_martwy','przycisk_wybrany') { $F["obrazy/$n.png"] = "$K\Content\UI\Obrazy\$n.png" }
foreach ($n in 'AlegreyaSC-ExtraBold','CrimsonText-SemiBold','CrimsonText-Bold') { $F["fonty/$n.ttf".ToLower()] = "$K\Content\UI\Fonty\$n.ttf" }
$R = New-Object System.Resources.ResourceWriter "$Tmp\zasoby.resources"
foreach ($n in $F.Keys) { $S = New-Object IO.MemoryStream (,[IO.File]::ReadAllBytes($F[$n])); $R.AddResource($n, [IO.Stream]$S, $true) }
$R.Close()
$N = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319'
& "$N\csc.exe" /nologo /target:winexe /platform:x64 /optimize+ /utf8output /codepage:65001 "/out:$Wy" "/win32icon:$K\Build\Windows\Application.ico" "/win32manifest:$T\manifest.xml" "/resource:$Tmp\zasoby.resources,KoronaIPopiol-Instalator.g.resources" `
	"/lib:$N\WPF" /r:PresentationFramework.dll /r:PresentationCore.dll /r:WindowsBase.dll /r:System.Xaml.dll /r:System.Web.Extensions.dll "$T\Okno.cs" "$T\Pobieranie.cs"
if ($LASTEXITCODE) { exit 1 }
'{0} {1:n2} MB' -f $Wy, ((Get-Item $Wy).Length / 1MB)
