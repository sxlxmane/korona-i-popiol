"""Pakuje pobrane tekstury gruntu: A = kolor + wysokość, N = normalna xy + szorstkość + cień. Wynik: Saved/Swiat/Grunt."""
import cv2, numpy as np, os
from concurrent.futures import ThreadPoolExecutor
G = 'G:/KORONAIPOPIOLUE5/KORONA/'; Z = G + 'Zrodla/Swiat/Tekstury/'; O = G + 'Saved/Swiat/Grunt/'; os.makedirs(O, exist_ok=True)
L = 'leafy_grass withered_grass forest_leaves_03 forrest_ground_01 dirt brown_mud_03 stony_dirt_path ganges_river_pebbles rock_face_03 rocks_ground_05 farm_soil farm_furrows clay_floor_001 snow_02 coast_sand_rocks_02 grass_path_2'.split()
def r(i):
    d = Z + L[i] + '/'; s = (2048, 2048); w = lambda n, f: cv2.resize(cv2.imread(d + n, f), s, interpolation=cv2.INTER_AREA)
    c = w('Diffuse.jpg', 1); n = w('nor_dx.jpg', 1); a = w('arm.jpg', 1); h = w('Displacement.png', cv2.IMREAD_UNCHANGED).astype(np.float32); h = h if h.ndim == 2 else h[..., 0]; lo, hi = np.percentile(h, (1, 99)); h = np.uint8(np.clip((h - lo) / max(hi - lo, 1e-3), 0, 1) * 255)
    cv2.imwrite(O + 'A_%02d.png' % i, np.dstack([c, h])); cv2.imwrite(O + 'N_%02d.png' % i, np.dstack([a[..., 1], n[..., 1], n[..., 2], a[..., 2]])); return i, L[i], c.reshape(-1, 3).mean(0)[::-1].round()
for x in ThreadPoolExecutor(6).map(r, range(16)): print(*x)
