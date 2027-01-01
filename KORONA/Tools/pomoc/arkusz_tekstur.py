"""Arkusz tekstur: python Tools/pomoc/arkusz_tekstur.py wynik.jpg nazwa ...   (każda powtórzona 2 x 2, oświetlona z boku)"""
import sys, numpy as np
from PIL import Image, ImageDraw
Z = 'G:/KORONAIPOPIOLUE5/KORONA/Modele/Tekstury/wlasne/'; L = sys.argv[2:]; k = 7; s = 256; W = Image.new('RGB', (k * s, ((len(L) - 1) // k + 1) * s)); d = ImageDraw.Draw(W)
for i, n in enumerate(L):
    D, Nn, M = (np.asarray(Image.open(Z + '%s_%s.png' % (n, r)).convert('RGB').resize((512, 512), Image.LANCZOS), 'f4') / 255 for r in 'DNM'); q = Nn * 2 - 1; l = np.array((-.55, -.5, .67)); sw = np.clip((q * l).sum(-1), 0, 1)[..., None]; hv = np.array((-.3, -.28, .91)); po = np.clip((q * hv).sum(-1), 0, 1)[..., None] ** (4 / (M[..., 1:2] ** 3 + .03)) * (1 - M[..., 1:2]) * .5
    a = np.clip(D ** 2.2 * (.35 + 1.1 * sw) * (.5 + .5 * M[..., :1]) + po, 0, 1) ** (1 / 2.2); a = np.tile(a, (2, 2, 1)) if n not in ('sloje', 'gobelin', 'dywan', 'choragiew') else a; im = Image.fromarray((a * 255).astype('u1')); im = im.crop((256, 256, 768, 768)) if im.size[0] > 600 else im; W.paste(im.resize((s - 2, s - 2), Image.LANCZOS), (i % k * s, i // k * s)); d.text((i % k * s + 4, i // k * s + 3), n, fill='yellow')
W.save(sys.argv[1], quality=88)
