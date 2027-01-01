"""Wkłada klipy z anims.glb do pliku postaci (ten sam szkielet Bip01).  python krol_z_animacjami.py <folder modeli> <postać> <plik wyjściowy>"""
import json, struct, sys
D, KTO, OUT = sys.argv[1:4]
def czytaj(f):
    b = open(f, "rb").read(); n = struct.unpack("<I", b[12:16])[0]; return json.loads(b[20:20 + n]), b[28 + n:]
(k, kb), (a, ab) = czytaj(f"{D}/{KTO}.glb"), czytaj(f"{D}/anims.glb")
kb += b"\0" * (-len(kb) % 4); nr = {n["name"]: i for i, n in enumerate(k["nodes"])}; mapa = {}
def dostep(i):
    if i not in mapa:
        s = dict(a["accessors"][i]); v = dict(a["bufferViews"][s["bufferView"]]); v["byteOffset"] = v.get("byteOffset", 0) + len(kb); v["buffer"] = 0
        k["bufferViews"].append(v); s["bufferView"] = len(k["bufferViews"]) - 1; k["accessors"].append(s); mapa[i] = len(k["accessors"]) - 1
    return mapa[i]
k["animations"] = []; pominiete = set()
for an in a["animations"]:
    kan, sam = [], []
    for c in an["channels"]:
        n = a["nodes"][c["target"]["node"]]["name"]
        if n not in nr: pominiete.add(n); continue
        s = dict(an["samplers"][c["sampler"]]); s["input"], s["output"] = dostep(s["input"]), dostep(s["output"])
        kan.append({"sampler": len(sam), "target": {"node": nr[n], "path": c["target"]["path"]}}); sam.append(s)
    k["animations"].append({"name": an["name"], "channels": kan, "samplers": sam})
b = kb + ab; b += b"\0" * (-len(b) % 4); k["buffers"] = [{"byteLength": len(b)}]
j = json.dumps(k).encode(); j += b" " * (-len(j) % 4)
open(OUT, "wb").write(struct.pack("<III", 0x46546C67, 2, 28 + len(j) + len(b)) + struct.pack("<II", len(j), 0x4E4F534A) + j + struct.pack("<II", len(b), 0x004E4942) + b)
print(len(k["animations"]), "klipów; kości spoza postaci:", pominiete)
