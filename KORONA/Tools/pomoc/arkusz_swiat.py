# arkusz zdjęć: python Tools/pomoc/arkusz.py nazwa1 nazwa2 ...  -> Saved/Proba/ark.jpg
import cv2, sys, numpy as np
r = [cv2.resize(cv2.imread(f'Saved/Proba/{n}.png'), (800, 450), interpolation=cv2.INTER_AREA) for n in sys.argv[1:]]
if len(r) % 2: r.append(r[0] * 0)
cv2.imwrite('Saved/Proba/ark.jpg', np.vstack([np.hstack(r[i:i + 2]) for i in range(0, len(r), 2)]), [1, 88])
