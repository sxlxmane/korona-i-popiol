# arkusz zdjęć 2x2: python Tools/pomoc/arkusz.py wynik.jpg zdj1 zdj2 ... (bez .png, z Saved/Proba)
import sys
from PIL import Image
o=Image.new('RGB',(1920,1080))
for i,x in enumerate(sys.argv[2:6]): o.paste(Image.open(f'Saved/Proba/{x}.png').convert('RGB').resize((960,540),3),((i%2)*960,i//2*540))
o.save('Saved/Proba/'+sys.argv[1],quality=88)
