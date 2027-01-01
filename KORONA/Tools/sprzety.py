"""Podłoga, stół, ława, półka i łąka próbna (GLB).  python sprzety.py <folder wyjściowy>"""
from pathlib import Path
exec((Path(__file__).parent / "pogoda_dane.py").read_text("utf-8").split("ROG =")[0])
SC = [((1, 0, 0), (0, 1, 0), (0, 0, 1)), ((-1, 0, 0), (0, -1, 0), (0, 0, 1)), ((0, 1, 0), (-1, 0, 0), (0, 0, 1)), ((0, -1, 0), (1, 0, 0), (0, 0, 1)), ((0, 0, 1), (1, 0, 0), (0, 1, 0)), ((0, 0, -1), (1, 0, 0), (0, -1, 0))]
def bryla(nazwa, deski):      # deska: środek, wymiary (m); słoje biegną wzdłuż najdłuższego boku
    P, N, U, T = [], [], [], []
    for sr, wym in deski:
        sr, h = np.array(sr, float), np.array(wym, float) / 2; dl = int(np.argmax(h)); los = rng.random(2)
        for n, u, v in SC:
            n, u, v = map(np.array, (n, u, v)); i = len(P)
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                p = n * h + u * a * h + v * b * h; P.append(sr + p); N.append(n)
                w = np.array([p @ np.abs(u), p @ np.abs(v)]); U.append((w if np.abs(v)[dl] else w[::-1]) + los)
            T += [[i, i + 1, i + 2], [i, i + 2, i + 3]]
    glb(nazwa, P, U, T, N)
r = lambda a: rng.uniform(-a, a)
bryla("podloga", [((-.4 + .2 * i, 0, .012 + r(.003)), (.194, 1.0, .03)) for i in range(5)])
NOGI = lambda x, y, h: [((sx * x, sy * y, h / 2), (.07, .07, h)) for sx in (-1, 1) for sy in (-1, 1)]
bryla("stol", [((0, -.26 + .175 * i, .75 + r(.003)), (1.3, .17, .04)) for i in range(4)] + NOGI(.55, .24, .73) + [((0, y, .66), (1.1, .035, .09)) for y in (-.24, .24)])
bryla("lawa", [((0, 0, .44), (1.25, .27, .045))] + NOGI(.5, .08, .42) + [((0, 0, .2), (1.0, .04, .05))])
bryla("polka", [((0, 0, z), (1.1, .24, .03)) for z in (0, .32)] + [((x, 0, .17), (.03, .24, .42)) for x in (-.5, .5)])
# łąka 24 x 12 m: kolor wierzchołka jak w terenie (R błoto, G ściółka, B skała); przez środek biegnie ścieżka
n = 49; g = np.stack(np.meshgrid(np.linspace(-12, 12, n), np.linspace(-6, 6, n)), -1).reshape(-1, 2)
q = (np.arange((n - 1) * n)[np.arange((n - 1) * n) % n < n - 1])[:, None]; T = np.concatenate([q + [0, 1, n + 1], q + [0, n + 1, n]])
bl = np.clip(1.4 - np.abs(g[:, 0]) / 1.1, 0, 1); C = np.stack([bl, 0 * bl, 0 * bl, 0 * bl + 1], 1)
glb("Laka", np.column_stack([g, 0 * bl]), g, T, C=C)
