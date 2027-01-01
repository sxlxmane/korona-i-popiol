"""Napisy drogowskazów krojem z menu: Saved/Swiat/napisy.png i Data/napisy.json (miejsce każdego napisu na obrazie).
Silnikowy krój nie ma polskich liter (ż, ł, ń...). Uruchamiać po swiat_drogowskazy.py, potem: skrypt.sh napisy_mat napisy -AllowCommandletRendering"""
import json
from PIL import Image, ImageDraw, ImageFont
K = 'G:/KORONAIPOPIOLUE5/KORONA/'; S, KOL, WY = 2048, 4, 64
d = json.load(open(K + 'Data/drogowskazy.json', encoding='utf-8'))['drogowskazy']
t = sorted({'%s  %s km' % (r['napis'], ('%.1f' % r['km']).replace('.', ',')) for x in d for r in x['ramiona']})
f = ImageFont.truetype(K + 'Content/UI/Fonty/AlegreyaSC-Bold.ttf', 50); o = Image.new('L', (S, S)); p = ImageDraw.Draw(o); w = {}
assert len(t) <= KOL * (S // WY), len(t)
for i, n in enumerate(t):
    x, y = i % KOL * (S // KOL), i // KOL * WY; ff = f; dl = p.textlength(n, font=ff)
    while dl > S // KOL - 12: ff = ImageFont.truetype(f.path, ff.size - 1); dl = p.textlength(n, font=ff)
    p.text((x + 4, y + WY // 2), n, font=ff, fill=255, anchor='lm'); w[n] = [x / S, y / S, (dl + 8) / S, WY / S]
o.save(K + 'Saved/Swiat/napisy.png'); json.dump(w, open(K + 'Data/napisy.json', 'w', encoding='utf-8', newline='\n'), ensure_ascii=False, indent=0); print('napisow', len(t))
