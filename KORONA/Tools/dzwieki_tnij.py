"""Nagrania z Zrodla/dzwieki -> gotowe pliki gry w Zrodla/dzwieki/gotowe/*.wav: pojedyncze kroki i uderzenia, pętle, wyrównana głośność.
Wymaga: pip install --target Saved/audio_pylib soundfile"""
import sys, glob, os
from pathlib import Path
P = Path(__file__).resolve().parents[1]
sys.path.append(str(P / "Saved" / "audio_pylib"))
import numpy as np, soundfile as sf
ZR = P / "Zrodla" / "dzwieki"; OUT = ZR / "gotowe"; OUT.mkdir(exist_ok=True)

def czytaj(k):
    x, r = sf.read(glob.glob(str(ZR / f"{k}_*.ogg"))[0], always_2d=True)
    return x, r

def rms(x): return float(np.sqrt((x ** 2).mean()))

def zapisz(n, x, r, glosnosc, szczyt=0.97, ostre=False):
    """glosnosc: docelowa średnia (RMS), jak w dawnych plikach, żeby miks w kodzie został. Pojedyncze szczyty łagodnie ściskane."""
    # krótkie ciosy i kroki (ostre) nie są dociskane ponad szczyt, żeby nie straciły uderzenia
    wzm = glosnosc / rms(x)
    x = x * (min(wzm, 0.9 / np.abs(x).max()) if ostre else wzm)
    prog = 0.7
    nad = np.abs(x) > prog
    x[nad] = np.sign(x[nad]) * (prog + (szczyt - prog) * np.tanh((np.abs(x[nad]) - prog) / (szczyt - prog)))
    sf.write(OUT / f"{n}.wav", x, r, subtype="PCM_16")
    print(f"{n:14s} {len(x)/r:6.2f} s  rms {rms(x):.3f}  szczyt {np.abs(x).max():.2f}")

def zanik(x, r, wej, wyj):
    a, b = int(wej * r), int(wyj * r)
    x = x.copy()
    x[:a] *= np.linspace(0, 1, a)[:, None]; x[-b:] *= np.linspace(1, 0, b)[:, None]
    return x

def uderzenia(x, r, ile, najdluzej, odstep, najkrocej=0.1):
    """Pojedyncze zdarzenia (krok, cios): najbardziej typowe i dobrze oddzielone od sąsiadów."""
    m = np.abs(x).max(1); h = int(0.005 * r)
    e = np.array([m[i:i + h].max() for i in range(0, len(m) - h, h)])
    prog = e.max() * 0.3
    start = []
    for i in range(1, len(e)):
        if e[i] > prog and (not start or i - start[-1] > odstep / 0.005): start.append(i)
    kandydaci = []
    for n, i in enumerate(start):
        szczyt = e[i:i + 60].max()
        a = i
        while a > max(0, i - 12) and e[a - 1] > szczyt * 0.06: a -= 1
        koniec = min(len(e), i + int(najdluzej / 0.005), start[n + 1] - 6 if n + 1 < len(start) else len(e))
        b = i + int(najkrocej / 0.005)
        while b < koniec and e[b:b + 10].max() > szczyt * 0.025: b += 1
        kandydaci.append((szczyt, max(0, a - 1) * h, min(b, koniec) * h))
    assert len(kandydaci) >= ile, (len(kandydaci), ile)
    med = np.median([k[0] for k in kandydaci])
    wyb = sorted(sorted(kandydaci, key=lambda k: abs(np.log(k[0] / med)))[:ile], key=lambda k: k[1])
    return [zanik(x[a:b], r, 0.004, min(0.08, (b - a) / r / 3)) for _, a, b in wyb]

def petla(x, r, dlugo, przejscie=3.0):
    """Najrówniejszy kawałek nagrania, zapętlony przenikaniem bez szwu."""
    n, f = int(min(dlugo + przejscie, len(x) / r - 0.5) * r), int(przejscie * r)
    krok = r // 2
    e = np.array([rms(x[i:i + krok]) for i in range(0, len(x) - krok, krok)])
    w = n // krok
    ocena = [(e[i:i + w].std() / e[i:i + w].mean() + 0.3 * abs(np.log(e[i:i + w].mean() / np.median(e))), i) for i in range(1, max(2, len(e) - w))]
    a = min(ocena)[1] * krok
    y = x[a:a + n].copy()
    t = np.linspace(0, np.pi / 2, f)[:, None]
    y[:f] = y[:f] * np.sin(t) + y[-f:] * np.cos(t)
    return y[:-f]

def start_od_dzwieku(x, r, ile=0.05):
    """Obcina ciszę z przodu, żeby grzmot i trzask padały w chwili, gdy gra je woła."""
    m = np.abs(x).max(1); i = int(np.argmax(m > m.max() * ile))
    return x[max(0, i - int(0.02 * r)):]

x, r = czytaj("step")
for i, k in enumerate(uderzenia(x, r, 4, 0.45, 0.3, 0.25), 1): zapisz(f"step_{i}", k, r, 0.052, ostre=True)
x, r = czytaj("mudstep")
for i, k in enumerate(uderzenia(x, r, 4, 0.7, 0.4, 0.3), 1): zapisz(f"mudstep_{i}", k, r, 0.075, ostre=True)
x, r = czytaj("axe")
for i, k in enumerate(uderzenia(x, r, 3, 0.7, 0.6, 0.45), 1): zapisz(f"siekiera_{i}", k, r, 0.06, ostre=True)
x, r = czytaj("treefall"); zapisz("drzewo_pada", zanik(start_od_dzwieku(x, r), r, 0.01, 0.6), r, 0.08)
x, r = czytaj("thunder"); zapisz("thunder_1", zanik(start_od_dzwieku(x, r, 0.15), r, 0.005, 2.0), r, 0.06)
x, r = czytaj("rumble"); zapisz("rumble_1", zanik(start_od_dzwieku(x, r), r, 0.05, 3.0), r, 0.07)
for klucz, nazwa, dlugo, glosnosc in (("wind", "wind_1", 60, 0.022), ("gale", "gale_1", 52, 0.016), ("grass", "trawa_szum", 60, 0.06),
                                      ("rainlight", "rainlight_1", 60, 0.045), ("rainheavy", "rainheavy_1", 60, 0.07), ("birds", "birds_1", 70, 0.022), ("dawn", "dawnbirds_1", 60, 0.022),
                                      ("crickets", "crickets_1", 45, 0.015)):
    x, r = czytaj(klucz); zapisz(nazwa, petla(x, r, dlugo), r, glosnosc)
