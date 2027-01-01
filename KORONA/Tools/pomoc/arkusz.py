import sys
from PIL import Image
P='G:/KORONAIPOPIOLUE5/KORONA/Saved/Proba/'; S='G:/KORONAIPOPIOLUE5/KORONA/Saved/Proba/'
n=sys.argv[2:]; w,c=800,2; h=450; o=Image.new('RGB',(w*c,h*((len(n)+c-1)//c)))
for i,x in enumerate(n): o.paste(Image.open(P+x+'.png').convert('RGB').resize((w,h),Image.LANCZOS),(i%c*w,i//c*h))
o.save(S+sys.argv[1],quality=90)
