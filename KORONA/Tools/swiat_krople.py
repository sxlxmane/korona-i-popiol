"""Siatka kropel deszczu: Saved/Swiat/krople.glb. Każda kropla to pasek 2 x 50 cm; materiał M_Deszcz sam ją zwęża, rozrzuca i porusza.
Środki leżą na parzystych centymetrach, bo materiał losuje kroplę po numerze kratki. Wkłada ją Tools/pomoc/deszcz_mat.py."""
import numpy as np, json, struct
N = 16000; r = np.random.default_rng(11)
c = np.stack([r.integers(-600, 600, N) * 2, r.integers(-600, 600, N) * 2, r.integers(-350, 350, N) * 2], 1).astype(np.float64)
uv = np.array([[0, 0], [1, 0], [1, 1], [0, 1]], np.float32)
p = np.repeat(c, 4, 0); u = np.tile(uv, (N, 1)); p[:, 0] += (u[:, 0] - .5) * 2; p[:, 2] += (u[:, 1] - .5) * 50
P = np.stack([p[:, 0], p[:, 2], p[:, 1]], 1).astype(np.float32) / 100; I = (np.arange(N)[:, None] * 4 + np.array([0, 1, 2, 0, 2, 3])).astype(np.uint32).ravel()
NN = np.tile(np.float32([[0, 0, 1]]), (N * 4, 1)); B = P.tobytes() + NN.tobytes() + u.tobytes() + I.tobytes(); a, b = P.nbytes, NN.nbytes
J = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': 'SM_Krople'}], 'materials': [{'name': 'krople'}],
 'meshes': [{'name': 'SM_Krople', 'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1, 'TEXCOORD_0': 2}, 'indices': 3, 'material': 0}]}],
 'buffers': [{'byteLength': len(B)}], 'bufferViews': [{'buffer': 0, 'byteOffset': o, 'byteLength': l} for o, l in ((0, a), (a, b), (a + b, u.nbytes), (a + b + u.nbytes, I.nbytes))],
 'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': N * 4, 'type': 'VEC3', 'min': P.min(0).tolist(), 'max': P.max(0).tolist()}, {'bufferView': 1, 'componentType': 5126, 'count': N * 4, 'type': 'VEC3'}, {'bufferView': 2, 'componentType': 5126, 'count': N * 4, 'type': 'VEC2'}, {'bufferView': 3, 'componentType': 5125, 'count': N * 6, 'type': 'SCALAR'}]}
j = json.dumps(J).encode(); j += b' ' * (-len(j) % 4); B += b'\0' * (-len(B) % 4)
open('G:/KORONAIPOPIOLUE5/KORONA/Saved/Swiat/krople.glb', 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(j) + len(B)) + struct.pack('<II', len(j), 0x4E4F534A) + j + struct.pack('<II', len(B), 0x004E4942) + B); print('kropel', N)
