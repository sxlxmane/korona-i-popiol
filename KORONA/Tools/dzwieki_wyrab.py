"""Dźwięki wyrębu liczone od zera: trzy uderzenia siekiery i padające drzewo -> Saved/Dzwieki/*.wav."""
import numpy as np, wave, os
R='G:/KORONAIPOPIOLUE5/KORONA/Saved/Dzwieki/'; os.makedirs(R,exist_ok=True); fs=44100; g=np.random.default_rng(5)
def pas(x,a,b):
    F=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/fs); return np.fft.irfft(F*(1/(1+(a/np.maximum(f,1))**4))*(1/(1+(f/b)**4)),len(x))
def zap(n,x,gl=.8):
    x=x/np.abs(x).max()*gl; w=wave.open(R+n+'.wav','wb'); w.setparams((1,2,fs,0,'NONE','')); w.writeframes((x*32767).astype('<i2').tobytes()); w.close()
def puk(dl,f0,s=1.):
    t=np.arange(int(dl*fs))/fs; x=pas(g.normal(size=len(t)),500,5200)*np.exp(-t*130)*1.5
    for k,a,d in ((1,1.,26),(2.31,.55,40),(3.87,.35,60),(5.6,.2,90)): x+=a*np.sin(2*np.pi*f0*k*t*(1-.02*t)+g.uniform(0,6))*np.exp(-t*d)
    return s*x*np.minimum(1,t*2500)
for i,f in enumerate((172,188,160),1):
    x=puk(.55,f); e=int(.13*fs); x[e:]+=.10*pas(x,150,1400)[:-e]; zap(f'siekiera_{i}',x)
n=int(6*fs); t=np.arange(n)/fs; x=np.zeros(n)
for c in np.sort(np.concatenate([g.uniform(0,1.6,16),g.uniform(1.,2.9,30)])):      # trzaski pękającego pnia
    k=puk(.25,g.uniform(210,520),g.uniform(.15,.6)); i=int(c*fs); x[i:i+len(k)]+=k[:n-i]
x+=.5*pas(g.normal(size=n),700,6500)*np.interp(t,[0,.8,2.6,3.0,3.6,6],[0,.05,.55,1,.3,0])      # szum gałęzi
u=int(2.95*fs); d=t[:n-u]; x[u:]+=2.6*np.sin(2*np.pi*46*d*(1-.1*d))*np.exp(-d*5)+1.8*pas(g.normal(size=n-u),40,420)*np.exp(-d*4.5)
zap('drzewo_pada',x,.9)
