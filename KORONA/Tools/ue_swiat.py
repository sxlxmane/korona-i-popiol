"""Mapa świata /Game/Mapy/Swiat 8 x 8 km. Uruchamiać przez Tools/pomoc/swiat.py; dane robi swiat_teren.py i swiat_tekstury.py."""
import unreal, json, os
K_ = 'G:/KORONAIPOPIOLUE5/KORONA/'
exec(open(K_ + 'Tools/ue_scena.py', encoding='utf-8').read(), globals()); exec(open(K_ + 'Tools/ue_materialy.py', encoding='utf-8').read(), globals())
unreal.AssetRegistryHelpers.get_asset_registry().search_all_assets(True)
SW = '/Game/Swiat/Mapa8'; WD = K_ + 'Saved/Swiat/'; NAR = unreal.KoronaSwiatNarzedzia
TC = unreal.TextureCompressionSettings

def tekstura(plik, cel, srgb, komp_, mip=True, adres=None):
    t = unreal.AssetImportTask(); d, n = cel.rsplit('/', 1)
    ustaw(t, filename=plik, destination_path=d, destination_name=n, automated=True, replace_existing=True, save=False); AT.import_asset_tasks([t]); x = E.load_asset(cel); assert x, cel
    ustaw(x, srgb=srgb, compression_settings=komp_)
    if not mip: ustaw(x, mip_gen_settings=unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    if adres: ustaw(x, address_x=adres, address_y=adres)
    E.save_loaded_asset(x); return x
def mipy(a):      # tablica tekstur domyślnie nie ma mipmap; M_Grunt8 bierze z małych mipmap średnią kafla, bez nich znika cała wysokość warstw
    ustaw(a, mip_gen_settings=unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
def tablice():
    for r in 'AN': a = E.load_asset(SW + '/TA_Grunt_' + r); mipy(a); E.save_loaded_asset(a); print('KROK tablica', r, a.get_editor_property('mip_gen_settings'))
def tekstury(co='wszystko'):
    cl = unreal.TextureAddress.TA_CLAMP
    if co in ('wszystko', 'maski'):
        tekstura(WD + 'T_Swiat_M1.png', SW + '/T_Swiat_M1', False, TC.TC_BC7, False, cl); tekstura(WD + 'T_Swiat_M2.png', SW + '/T_Swiat_M2', False, TC.TC_BC7, False, cl); tekstura(WD + 'T_Swiat_Krainy.png', SW + '/T_Swiat_Krainy', True, TC.TC_BC7, True, cl)
    if co in ('wszystko', 'grunt'):
        tekstura(WD + 'T_Woda_N.png', SW + '/T_Woda_N', False, TC.TC_NORMALMAP)
        for r, s in (('A', True), ('N', False)):
            l = [tekstura(WD + 'Grunt/%s_%02d.png' % (r, i), SW + '/Grunt/%s_%02d' % (r, i), s, TC.TC_BC7) for i in range(16)]
            p = SW + '/TA_Grunt_' + r; a = E.load_asset(p) if E.does_asset_exist(p) else AT.create_asset('TA_Grunt_' + r, SW, unreal.Texture2DArray, unreal.Texture2DArrayFactory())
            ustaw(a, srgb=s, compression_settings=TC.TC_BC7, source_textures=l); mipy(a); E.save_loaded_asset(a); print('KROK tablica', r, a.get_editor_property('source_textures').__len__())
    if not E.does_asset_exist(SW + '/RT_Slady'):
        t = AT.create_asset('RT_Slady', SW, unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew()); ustaw(t, size_x=1024, size_y=1024, render_target_format=unreal.TextureRenderTargetFormat.RTF_RGBA8, clear_color=unreal.LinearColor(0, 0, 0, 0), address_x=cl, address_y=cl); E.save_loaded_asset(t)

# pas pola pod punktem: ten sam wzór co w swiat_teren.py; pole = rodzaj uprawy, e1 = kierunek zagonów, ed = metry do miedzy
POLA = '''float2 px_=W.xy/200+2016; float2 cs_=float2(cos(.22),sin(.22)); float2 uv_=float2(dot(px_,cs_),dot(px_,float2(-cs_.y,cs_.x))); float2 b_=floor(uv_/float2(88,66)); bool ob_=frac((b_.x+b_.y)*.5)>.25;
float pw_=ob_?uv_.y:uv_.x, wz_=ob_?uv_.x:uv_.y, dl_=ob_?88:66; float sp_=(floor(pw_/11)+.5)*11, p0_=floor(wz_/dl_)*dl_; float sw_=clamp(wz_,p0_+2,p0_+dl_-2); float2 uc_=ob_?float2(sw_,sp_):float2(sp_,sw_); float2 pc_=cs_*uc_.x+float2(-cs_.y,cs_.x)*uc_.y;
float pole=M1.Load(int3((pc_+.5)/4033*4096,0)).g; float2 e1=ob_?cs_:float2(-cs_.y,cs_.x), e2=ob_?float2(-cs_.y,cs_.x):cs_; float ed=2*min(5.5-abs(pw_-sp_),min(wz_-p0_,p0_+dl_-wz_)); if(ed<.35+q.n(W.xy*.012)*.7) pole=0;
'''
# kafel obracany i przesuwany płatami, żeby wzór się nie powtarzał
# SR = średnia barwa każdej warstwy (liniowo), policzona z Saved/Swiat/Grunt/A_*.png
KAFEL = '''static const float3 SR[16]={float3(0.3178,0.2336,0.1044),float3(0.4214,0.3003,0.1980),float3(0.0701,0.0455,0.0180),float3(0.2901,0.2468,0.1182),float3(0.1256,0.0855,0.0489),float3(0.0928,0.0726,0.0475),float3(0.0765,0.0453,0.0242),float3(0.2315,0.1945,0.1545),float3(0.2316,0.1448,0.0831),float3(0.2271,0.1953,0.1664),float3(0.0982,0.0511,0.0214),float3(0.1113,0.0750,0.0348),float3(0.1953,0.1161,0.0476),float3(0.3788,0.3783,0.3884),float3(0.0745,0.0610,0.0297),float3(0.2823,0.2307,0.1353)};
struct Kaf{
void jeden(Texture2DArray A,SamplerState As,Texture2DArray B,SamplerState Bs,float i,float2 u,float2 gx,float2 gy,float k,inout float4 c,inout float4 n){float s,o; sincos(k*2.4,s,o); float2x2 r=float2x2(o,-s,s,o); float2 w=mul(r,u)+frac(sin((k+1)*float2(12.7,78.2))*43.7); c=A.SampleGrad(As,float3(w,i),mul(r,gx),mul(r,gy)); n=B.SampleGrad(Bs,float3(w,i),mul(r,gx),mul(r,gy)); n.xy=mul(n.xy*2-1,r)*.5+.5;
 float ml=(i==8||i==9)?8.6:i==15?5.5:7.3; float4 lo=A.SampleLevel(As,float3(w,i),ml); c.rgb*=lerp(1,clamp(SR[(int)i]/max(lo.rgb,.01),.5,2),.75); c.a=saturate(.5+(c.a-lo.a)*1.45);}
void pob(Texture2DArray A,SamplerState As,Texture2DArray B,SamplerState Bs,float i,float2 u,float2 gx,float2 gy,float sz,inout float4 c,inout float4 n){float x=sz*7,k=floor(x),f=frac(x); if(f<.38){jeden(A,As,B,Bs,i,u,gx,gy,k,c,n);} else {float4 c2=0,n2=0; jeden(A,As,B,Bs,i,u,gx,gy,k+1,c2,n2); if(f>.62){c=c2;n=n2;} else {jeden(A,As,B,Bs,i,u,gx,gy,k,c,n); float t=saturate((f-.5)/.24*1.6+.5+(c2.a-c.a)*.8); c=lerp(c,c2,t); n=lerp(n,n2,t);}}}
} kf;
'''
# płaty łąki, wspólne dla barwy ziemi i gęstości trawy: su_l = sucha, ge_l = gęsta i ciemna, go_l = przerzedzona do ziemi
PLATY = '''float su_l=0, ge_l=0, go_l=0; [branch] if(LK_){float pla_=q.n(P*.031+q.n(P*.11)*1.1)*.8+q.n(P*.27+9.)*.2, plb_=q.n(P*.0125+19.)*.75+q.n(P*.06+2.)*.25, plc_=q.n(P*.083+3.+q.n(P*.3)*.8)*.72+q.n(P*.46)*.28;
su_l=smoothstep(.50,.66,pla_); ge_l=smoothstep(.52,.34,plb_)*(1-su_l); go_l=smoothstep(.62,.74,plc_);}
'''
# duża zmienność: du1 = krainy ok. 300 m (wilgotna i chłodna / sucha i ciepła), du2 = płaty ok. 80 m. Szum z czterech obróconych warstw, więc nie widać siatki.
# duz_l = mnożnik barwy łąki (ten sam dla ziemi i źdźbeł), duz_s = łagodniejszy dla skały, ziemi, dróg, pól i lasu
DUZE = '''struct Duz{float2 r(float2 p){return float2(p.x*.8-p.y*.6,p.x*.6+p.y*.8);} float f(F qq,float2 p){float s=0,a=.5333; for(int i=0;i<4;i++){s+=a*qq.n(p); p=r(p)*2.03+17.3; a*=.5;} return saturate((s-.5)*2.5+.5);}
// pojedyncze kępy ziół: najwyżej jedna w oczku siatki, losowa wielkość i miejsce
float k(F qq,float2 p,float ile){p=r(p); float2 c=floor(p); float h=qq.h(c+3.7); float2 o=(float2(qq.h(c+11.3),qq.h(c+27.1))-.5)*.5; float d=length(p-c-.5-o), ra=lerp(.10,.25,frac(h*7.3)); return h<ile?smoothstep(ra,ra*.35,d):0;} } du;
float2 dz_=float2(q.n(P*.0053+3.),q.n(P*.0053+51.)); float du1=du.f(q,P*.0031+dz_*1.1), du2=du.f(q,P*.0127+dz_*1.7+7.);
float3 duz_l=lerp(float3(.60,.82,.72),float3(1.30,1.05,.90),du1)*lerp(.64,1.28,du2), duz_s=lerp(float3(.90,.95,1.01),float3(1.10,1.02,.93),du1)*lerp(.84,1.16,du2);
'''
GRUNT = NOISE + KAFEL + '''
float2 P=W.xy*.01; float3 V=W-ResolvedView.TranslatedWorldCameraOrigin*0-Kam; float od=length(V)*.01; float nv=clamp(abs(dot(V,Gn))/max(length(V),1),.12,1);
float g=max(od,.3)*2/(ResolvedView.ViewSizeAndInvSize.y*ResolvedView.ViewToClip[1][1]); float2 kv=normalize(V.xy+.0001); float2 gx=kv*g/nv, gy=float2(-kv.y,kv.x)*g;
// próbnik silnika z anizotropią: własny próbnik tablicy jej nie ma i rozmazywał ziemię w poprzek patrzenia
#define POB(nr,uu,sc,kol,nor) {kol=0;nor=0;kf.pob(TA,Material.Wrap_WorldGroupSettings,TN,Material.Wrap_WorldGroupSettings,nr,(uu)/(sc),gx/(sc),gy/(sc),q.n((uu)/(sc)*.43+nr*17.3),kol,nor);}
#define ZAG(i,sc,barwa) {float2 g1=float2(dot(gx,e1),dot(gx,e2)),g2=float2(dot(gy,e1),dot(gy,e2)); float2 u=float2(dot(P,e1),dot(P,e2)); float4 c1,n1; if(i==11){float fx=abs(frac(u.x/(sc)*.5)*2-1); u=float2(.16+.68*fx,u.y/(sc));} else u/=(sc); g1/=(sc);g2/=(sc); c1=TA.SampleGrad(Material.Wrap_WorldGroupSettings,float3(u,i),g1,g2); n1=TN.SampleGrad(Material.Wrap_WorldGroupSettings,float3(u,i),g1,g2); float2 nw=n1.xy*2-1; n1.xy=(e1*nw.x+e2*nw.y)*.5+.5; float k=saturate(pk*2.4+(c1.a-C.a)*.6-.5); C=lerp(C,float4(c1.rgb*(barwa),c1.a),k); Q=lerp(Q,n1,k);}
// mieszanie po wysokości: każda warstwa ma swoją powierzchnię (waga + wysokość ze skanu), wygrywa wyższa. Mi = miękkość styku, rośnie z odległością. Cs = cień w styku
#define MIESZ(c1,n1,w,hn,barwa) {float ha=C.a+1-(w), hb=(hn)+(w); float mx=max(ha,hb)-Mi; float ba=max(ha-mx,0), bb=max(hb-mx,0); float k=bb/(ba+bb)*saturate((w)*12); Cs=lerp(Cs,0,k)+k*(1-k)*1.6*Bl; C=lerp(C,float4(c1.rgb*(barwa),c1.a),k); Q=lerp(Q,n1,k);}
#define PROB(i,sc) float4 c1,n1; POB(i,P,sc,c1,n1); if(od>60){float4 c2,n2; POB(i,P.yx+7.3,sc*5.7,c2,n2); float dl=saturate(od/260)*.75; c1=lerp(c1,c2,dl); n1=lerp(n1,n2,dl);}
// warunek przed odczytem: warstwa, która nawet najwyższym punktem nie przebije powierzchni, nie jest czytana
#define WAR(i,w,sc,barwa) {float wa=saturate(w); [branch] if(wa>.01&&2*wa>C.a-Mi){PROB(i,sc) MIESZ(c1,n1,wa,c1.a,barwa)}}
// warstwa zasypująca: pył, błoto i drobny żwir leżą w zagłębieniach, wystają z nich szczyty tego, co pod spodem
#define ZASYP(i,w,sc,barwa) {float wa=saturate(w); [branch] if(wa>.01&&2*wa>C.a+.38-Mi){PROB(i,sc) MIESZ(c1,n1,wa,.38+c1.a*.24,barwa)}}
// jeden rzut skały: waga mieszania zależy też od wysokości kamienia, żeby przejścia nie były rozmyte
#define SKAL(wg,uu,gA,gB,nmap) if((wg)>.001){float2 gx=gA, gy=gB; float2 su_=uu; float4 c1=0,n1=0,c2=0,n2=0; [branch] if(od<32) POB(8,su_,4.2,c1,n1) [branch] if(od>18) POB(8,su_.yx+2.1,13.,c2,n2) float ks=od<=18?0:od>=32?1:saturate((c2.a-c1.a)*2.2+lerp(-1.3,2.3,smoothstep(18,32,od))); c1=lerp(c1,c2,ks); n1=lerp(n1,n2,ks); float wk=(wg)*(.35+c1.a*c1.a); float2 rn=n1.xy*2-1; cs+=c1*wk; ns+=(nmap)*wk; qs+=n1.zw*wk; hs+=wk;}
// mapy mają piksel 2 m, więc ich brzegi byłyby prostymi odcinkami: miejsce odczytu faluje o ok. pół metra (duże i drobne fale)
float2 Fw=(float2(q.n(P*.85+3.1),q.n(P*.85+41.7))-.5)*1.7+(float2(q.n(P*3.3+7.9),q.n(P*3.3+23.3))-.5)*.75+(float2(q.n(P*11.+1.7),q.n(P*11.+57.))-.5)*.22;
float2 mu=((P+Fw)/2+2016.5)/4033; float4 m=M1.SampleLevel(M1Sampler,mu,0); float4 z=M2.SampleLevel(M2Sampler,mu,0);
'''+POLA+'''float a1=q.n(P*.0063), a2=q.n(P*.047), a3=q.n(P*.31), a4=q.n(P*1.9);
float wys=W.z*.01, pxm=g/nv, Bl=saturate(1.25-g/sqrt(nv)*14), Mi=lerp(.75,.11,Bl), Cs=0; float st=1-Gn.z;
float lk=saturate(1-m.b*2.6)*saturate(1-m.a*1.6)*saturate(1-max(max(z.r,z.g),max(z.b,z.a))*2.5)*(pole>.05?0:1)*saturate((Gn.z-.76)*9)*(1-saturate(m.r*1.3-.1)*.92); float fd=lk*smoothstep(10,60,od)*.94;
'''+PLATY.replace('LK_','z.a<.9&&m.b<.9&&m.r<.97')+DUZE+'''float b1=q.n(P*.13+31.), b2=q.n(P*.55+11.), b3=q.n(P*.021+5.), b4=q.n(P*.21+q.n(P*.9)*1.3)*.55+q.n(P*1.3+4.)*.28+q.n(P*3.7)*.17;
// łąka: na spodzie wilgotna ziemia, na niej darń, mech, sucha trawa i trochę liści
float4 C,Q; POB(4,P,2.7,C,Q); C.rgb*=float3(.50,.46,.36);
#define DARN lerp(float3(.20,.30,.085),float3(.34,.40,.15),saturate(a1*.7+b2*.5-.2))
// szary skan barwiony na nowo: bez pomarańczowego odcienia ziemi
#define SZARE(ile) (lerp(dot(c1.rgb,float3(.3,.59,.11)).xxx,c1.rgb,1-(ile))/max(c1.rgb,.01))
if(fd<.93&&z.a<.9&&m.b<.9&&m.r<.97&&(pole<.05||ed<1.2)){   // pod pełną drogą, skałą, lasem i polem nie liczymy łąki
WAR(0,.46+.25*(1-Bl)+b2*.25+(a3-.5)*.4+(b4-.5)*.8,1.9,SZARE(.45)*DARN*lerp(.75,1.75,q.n(P*4.7+b2*2)*.6+b4*.4))
WAR(3,saturate(a2*.8+b2*.9-.62),1.9,SZARE(.45)*DARN*1.15)
WAR(14,saturate(b1*1.1+b2*.6-.82)*.9,2.1,float3(.72,.86,.52))
WAR(1,saturate(b3*.5+b2*.8-.72+su_l*.45)*.85,2.0,float3(.34,.32,.17)) WAR(2,saturate(q.n(P*.7+13.)*.9+b1*.5-.55)*.72,1.7,float3(1.5,1.35,.85))
ZASYP(4,saturate(q.n(P*.83+3.)*1.3+b1*.5-1.10+go_l*.45)*.85,1.9,float3(.56,.50,.40))}
// las: igliwie, liście zbierają się w zagłębieniach i wychodzą na skraj łąki, prześwity ziemi i mchu
float lr=m.r+(b2-.5)*.30*smoothstep(0,.25,m.r); WAR(3,lr*.95+(a3-.5)*.3*smoothstep(0,.2,m.r),2.8,float3(.40,.40,.28)) WAR(14,saturate(m.r*(b1*1.3+a3*.5-.72)),2.3,float3(.66,.76,.50)) ZASYP(4,saturate(m.r*(b2*1.4+a2*.4-.75)),2.4,float3(.50,.46,.38))
WAR(2,saturate(lr*1.35-.22+(a2-.5)*.8+(a3-.5)*.55)*smoothstep(0,.15,m.r),1.9,float3(1.30,1.12,.92))
if(pole>.05){int tp=(int)round(pole*4); float pk=saturate((ed-.35)*1.4); float pl=lerp(.82,1.12,a2)*lerp(.92,1.08,q.h(floor(uc_/11)));
if(tp==1) ZAG(11,3.4,float3(.92,.80,.66)*pl) else if(tp==2) ZAG(10,3.1,float3(.95,.88,.80)*pl) else if(tp==3) ZAG(1,2.6,float3(.86,.72,.42)*lerp(1,float3(.46,.42,.20),smoothstep(90,230,od))*pl) else {ZAG(10,3.1,float3(.80,.82,.62)*pl) WAR(1,saturate(.16+a3*.22+b2*.25+b4*.3),2.9,float3(.50,.50,.27))}}
{float zi=smoothstep(.16,.42,m.a); WAR(4,saturate(zi*.95+(a3-.5)*.5*step(.05,zi)),2.7,float3(.70,.68,.62)) WAR(5,saturate(smoothstep(.34,.60,m.a)*.8+(a3-.5)*.5-.1),2.3,float3(.80,.78,.72))}
WAR(7,m.a*1.12+(a3-.5)*.9*smoothstep(.08,.3,m.a)*(1-smoothstep(.85,1,m.a)),2.4,float3(.80,.80,.78))
float pl9=saturate((a2*.5+b4*.8-.42)*1.5)*.62; WAR(4,z.r*1.2,2.7,float3(.30,.29,.30)) WAR(9,z.r*pl9*1.3,4.1,float3(.20,.20,.22))
WAR(4,z.g*1.2,2.7,lerp(float3(.98,.66,.52),float3(.82,.70,.60),a3)) WAR(9,z.g*pl9*1.3,4.1,float3(.74,.52,.43)) WAR(12,z.b*1.2,3.4,float3(1.12,.80,.58))
// goła skarpa poza skałą to ziemia z kamieniami; skała wychodzi dopiero na urwisku albo w złożu (z.a)
float zi2=smoothstep(.13,.25,st+(a2-.5)*.09+(b2-.5)*.07+(b4-.5)*.07)*(1-saturate(z.a*2.5))*(1-m.r*.45); WAR(10,zi2*1.15,2.4,SZARE(.35)*float3(.74,.74,.68)) WAR(5,zi2*saturate(a2*.6+b2*.9-.25),2.2,float3(1.12,1.06,.95)) ZASYP(4,zi2*saturate(b1*1.1+b2*.6-.62),2.7,float3(.74,.71,.62)) WAR(9,zi2*saturate(b1*.9+b2*.9-.62)*.9,2.6,float3(.46,.44,.38)) WAR(7,zi2*saturate(b2*1.3+(b4-.5)*1.3+a3*.4-.62)*.95,2.2,SZARE(.45)*float3(.70,.64,.55)) WAR(14,zi2*saturate(b1*1.5-.72)*(1-smoothstep(.22,.32,st)),2.2,float3(.80,.90,.62))
float wr=saturate(max(smoothstep(.40,.58,st+(a3-.5)*.14),z.a*1.15+(b2-.5)*.5*smoothstep(0,.3,z.a)*(1-smoothstep(.75,.95,z.a))));
// skała rzutowana z trzech stron (z góry i z boków), więc nie ciągnie się ani na płaskim, ani na zboczu
if(wr>.01){float3 bw=pow(abs(Gn),6); bw/=bw.x+bw.y+bw.z; bw=saturate(bw-.04); bw/=bw.x+bw.y+bw.z;
 float3 vd=V/max(length(V),1); float vg=dot(vd,Gn); vg=(vg<0?-1:1)*max(abs(vg),.12); float3 e1w=float3(-kv.y,kv.x,0)*g, e2w=float3(kv,0)*g;
 float3 d1=e1w-vd*(dot(e1w,Gn)/vg), d2=e2w-vd*(dot(e2w,Gn)/vg); float4 cs=0; float2 ns=0; float2 qs=0; float hs=0;
 SKAL(bw.z,W.xy*.01,d1.xy,d2.xy,float2(rn.x,rn.y))
 SKAL(bw.x,W.yz*.01,d1.yz,d2.yz,float2(-sign(Gn.x)*rn.y,rn.x))
 SKAL(bw.y,W.xz*.01+17.3,d1.xz,d2.xz,float2(rn.x,-sign(Gn.y)*rn.y))
 cs/=hs; qs/=hs; ns/=hs; float l=dot(cs.rgb,float3(.3,.59,.11)); cs.rgb=lerp(l.xxx,cs.rgb,.45)*.86; {float r1=du.f(q,P*.055+wys*.05), r2=du.f(q,float2(dot(P,normalize(float2(-Gn.y,Gn.x)+.0001))*.42,wys*.06)+31.); cs.rgb*=lerp(float3(.70,.74,.79),float3(1.15,1.06,.95),r1)*lerp(1,lerp(.68,1.10,r2),saturate(st*3)); qs.x=saturate(qs.x+(r1-.5)*.22);} MIESZ(cs,float4(ns*.5+.5,qs),wr,cs.a,1)
 // na płaskiej skale leży rumosz, żwir i pył; na stromej ich nie ma
 float pls=wr*saturate((Gn.z-.84+(b2-.5)*.10)*9); float3 sb=lerp(dot(SR[8],float3(.3,.59,.11)).xxx,SR[8],.45)*.86;
#define ZESK(nr,ile) (sb*lerp(dot(c1.rgb,float3(.3,.59,.11))/dot(SR[nr],float3(.3,.59,.11)),1,ile)/max(c1.rgb,.01))
 WAR(9,pls*saturate((b4+a2*.35-.38)*2.0),3.1,ZESK(9,.25)*.92) WAR(6,pls*saturate((b4*.8+b1*.5-.42)*1.9)*.85*(1-smoothstep(15,25,od)),1.9,ZESK(6,.45)*.84) ZASYP(4,pls*saturate((a3*.5+b4*.6+a2*.3-.45)*1.6)*.8,2.4,ZESK(4,.2)*1.04)}
// łąka z daleka: ziemia przechodzi w barwę i fakturę gęstej trawy (te same mapy, co w trawa_w_gruncie)
float2 gr=0; if(zi2>.02&&Bl>.01){ // bruzdy i grudy na gołej skarpie
 float2 kb=normalize(Gn.xy+.0001), ub=float2(dot(P,float2(-kb.y,kb.x))*1.9,dot(P,kb)*.55); float h0=q.n(ub)+q.n(P*3.1)*.35; gr=-(float2(-kb.y,kb.x)*(q.n(ub+float2(.25,0))+q.n((P+float2(-kb.y,kb.x)*.13)*3.1)*.35-h0)+kb*(q.n(ub+float2(0,.1))+q.n((P+kb*.13)*3.1)*.35-h0))*zi2*Bl*1.6; C.rgb*=lerp(1,lerp(.70,1.16,saturate(h0*.8)),zi2*Bl);}
{
 if(fd>.01){float w1=saturate(1.4-pxm*2.2),w2=saturate(1.4-pxm*.55); float n1=lerp(.5,q.n(P*2.3+q.n(P*.7)*2),w1),n2=lerp(.5,q.n(P*.61+7.),w2); float2 h1=float2(q.n(P*.61+float2(7.25,7.)),q.n(P*.61+float2(7.,7.25)))-q.n(P*.61+7.);
 float3 tr=lerp(float3(.074,.143,.024),float3(.120,.167,.033),saturate(a1*.7+a2*.5-.1))*lerp(.62,1.22,saturate(n1*.55+n2*.6-.08));
 float pxs=g/sqrt(nv), w3=saturate(1.4-pxs*.16); float n3=lerp(.5,du.f(q,P*.13+q.n(P*.31)*.5),w3);
 // kępy ziół (2, 5 i 13 m) dają dalekim wzgórzom drobny, ostry rysunek
 float k1=du.k(q,P*.42+(n2-.5)*.4,.75)*saturate(1.3-pxs*.30), k2=du.k(q,P*.17+(n3-.5)*.5+5.,.75)*saturate(1.5-pxs*.12), k3=du.k(q,P*.071+(n3-.5)*.7+9.,.6)*saturate(1.5-pxs*.05);
 tr*=lerp(.40,1.22,n3); tr=lerp(tr,tr*float3(1.26,.98,1.15),saturate(su_l*.85+st*1.3)); tr=lerp(tr,tr*float3(.42,.56,.52),ge_l*.9); tr=lerp(tr,float3(.092,.088,.046)*lerp(.75,1.2,n2),go_l*.42);
 // ziarno dobrane do wielkości piksela (ok. 2 i 7 pikseli), płynnie między oktawami: wzgórze ma rysunek z każdej odległości
 float pz=log2(max(g/pow(nv,.7),.02)*2.2), po=floor(pz), pt=pz-po; float fq=exp2(-po); float zr=lerp(q.n(du.r(P)*fq),q.n(du.r(P)*fq*.5),pt), kz=lerp(du.k(q,P*fq*.3,.7),du.k(q,P*fq*.15,.7),pt);
 float zo=smoothstep(200,800,od)*.30; tr*=lerp(.42-zo,1.58+zo,zr)*lerp(1,.45-zo,kz);
 tr*=lerp(1,float3(.40,.52,.44),saturate(k1*.75+k2*.95)); tr*=lerp(1,float3(.42,.55,.46),k3*.8);
 h1+=(float2(q.n(P*.19+float2(.6,.0)),q.n(P*.19+float2(.0,.6)))-q.n(P*.19))*w3*.9;
 C.rgb=lerp(C.rgb,tr,fd); gr=-h1*w2*fd*.45; Q.b=lerp(Q.b,.90+(n3-.5)*.10+su_l*.06-ge_l*.06,fd);}}
// droga: mr = średnia maski 3 m wokół (sięga poza skraj), dn_ = kierunek do środka drogi, Dk_ rośnie od środka (0) do skraju (1); koleiny leżą ok. 0,7 m od środka. Place nie mają kolein
float dr=m.b, ko=0, sr_=0, blo=0; float2 m0=((P+Fw*.22)/2+2016.5)/4033; float4 nb=float4(M1.SampleLevel(M1Sampler,m0+float2(3.2,0)/8066,0).b,M1.SampleLevel(M1Sampler,m0-float2(3.2,0)/8066,0).b,M1.SampleLevel(M1Sampler,m0+float2(0,3.2)/8066,0).b,M1.SampleLevel(M1Sampler,m0-float2(0,3.2)/8066,0).b); float mr=dot(nb,.25);
[branch] if(mr>.01){
 float2 dn_=float2(nb.x-nb.y,nb.z-nb.w); float dl_=length(dn_); dn_/=max(dl_,.05); float Dk_=abs(M1.SampleLevel(M1Sampler,m0+dn_*3/8066,0).b-M1.SampleLevel(M1Sampler,m0-dn_*3/8066,0).b), wa_=(1-smoothstep(.74,.84,mr))*smoothstep(.35,.8,dr);
 ko=smoothstep(.36,.06,abs(Dk_-.68+(b2-.5)*.22))*wa_*smoothstep(.10,.30,dl_)*lerp(.45,1,smoothstep(.25,.6,a3*.5+b2*.5)); sr_=smoothstep(.42,.10,Dk_)*wa_;
 float mok=saturate(.42+(.5-du1)*.7+(a2-.5)*.9-st*4);      // gdzie droga jest grząska: wilgotne krainy, zagłębienia, płasko
 WAR(4,saturate(mr*1.7-.30+(b4-.5)*1.7+(a4-.5)*.6)*smoothstep(.02,.14,mr),2.1,float3(.66,.60,.50))
 ZASYP(15,(dr*.95+(b4-.5)*1.2+(a4-.5)*.5)*smoothstep(0,.30,dr)*(1-ko*.8),1.8,float3(.46,.43,.37))
 WAR(6,saturate(dr*.95-.52+(b4-.5)*1.6+(b1-.5)*.9+(a4-.5)*.4-ko*.45-mok*.15)*smoothstep(.1,.4,dr),2.4,SZARE(.55)*float3(1.06,.95,.80))
 WAR(0,sr_*saturate(b2*1.3+a3*.7-.62)*.85,1.9,SZARE(.45)*DARN*.9)
 blo=saturate(ko*(.45+mok*.9)+saturate(mok*1.5-.72+(b2-.5)*1.1+(b4-.5)*.6)*dr*.9); WAR(5,blo*1.05,2.3,float3(.74,.59,.42))
 WAR(7,saturate(dr*1.2-.4)*saturate(b2*1.3+(b4-.5)*.8-.80)*(1-ko),1.5,float3(.60,.52,.41))
 C.rgb*=1-.24*ko; gr+=dn_*clamp((Dk_-.68)*4,-1,1)*ko*.45*saturate(1.3-od/45); blo*=saturate(1.4-od/50)*.8;
}
float2 su=(P-Sl.xy)/max(Sl.z,1)+.5; float sw=0; float2 sg=0; if(all(su>.004)&&all(su<.996)){float2 e=float2(1./1024,0); float kr=saturate((.5-max(abs(su.x-.5),abs(su.y-.5)))*20); sw=RT.SampleLevel(RTSampler,su,0).r*kr; sg=float2(RT.SampleLevel(RTSampler,su+e.xy,0).r-RT.SampleLevel(RTSampler,su-e.xy,0).r,RT.SampleLevel(RTSampler,su+e.yx,0).r-RT.SampleLevel(RTSampler,su-e.yx,0).r)*kr;}
sw=saturate(sw*(1-pole*0)); WAR(4,sw*1.05+(a4-.5)*.35*step(.08,sw),2.1,float3(.72,.76,.74)) WAR(5,saturate(sw*1.4-.55)*saturate(Mo*1.5),2.0,float3(.85,.8,.75))
Sp=lerp(.25,.05,max(fd,saturate(m.b*2)*.9*(1-blo*.8))*(1-Mo)); /* łan trawy i sucha droga nie lśnią pod niskim słońcem */ float goly=saturate(max(dr,sw)*1.4); float mb=smoothstep(.72,.98,m.a+(a3-.5)*.12)*(1-Mo*.9);
float3 nn=float3((Q.xy*2-1)*float2(1,1),1); nn.xy*=lerp(1.15,.6,saturate(od/300))*(1+.6*Bl); nn.xy+=sg*float2(1,1)*.55+gr; Nn=normalize(nn);
C.rgb*=lerp(.88,1.10,a2)*lerp(duz_s,duz_l,lk)*lerp(1,Se.rgb,lk*.92); /* Se = pora roku i wilgoć łąki, ta sama barwa dla źdźbeł */ {float sz=lerp(1,lerp(.34,1.34,smoothstep(.15,.85,C.a)),Bl)*(1-saturate(Cs)*.45); C.rgb*=sz; Q.a*=lerp(1,sz,.5);} /* trawa nie schodzi poniżej .76: gładsza łapie odblask nieba i robi się szara */ Rr=clamp(Q.b*.9+.06+(du1-.5)*.12+(du2-.5)*.18+(a2-.5)*.08,lerp(lerp(.66,.50,wr),.76,lk),1); Ao=lerp(1,Q.a,.75)*(1-sw*.12); C.rgb*=lerp(1,.62,mb); Rr=lerp(Rr,.42,mb); Rr=lerp(Rr,.44+C.a*.2,blo*.75); C.rgb*=lerp(1,.80,blo);
float plask=saturate((Gn.z-.94)*18); float moc=Mo*.9; C.rgb*=lerp(1,lerp(.72,.55,goly),moc); Rr=lerp(Rr,.38,moc*lerp(.45,1,goly));
float kal=saturate((Ka*.62-.40+(a3-.5)*.9+(.45-C.a)*.8+sw*.25+ko*.45)*4)*plask*goly*saturate(Ka*5); kal=max(kal,saturate((Ka*.5+a2*.55+a3*.6-1.28)*6)*plask*(1-m.r)*saturate(Ka*5)*.8); C.rgb=lerp(C.rgb,C.rgb*.5,kal); Rr=lerp(Rr,.07,kal);
if(kal>.02&&od<40){float2 rip=0; for(int j=0;j<3;j++){float2 u=W.xy*(.042+.011*j)+j*7.7,ci=floor(u); float h=q.h(ci+j*3.1),a=frac(T*(1.1+.2*j)+h); float2 v=frac(u)-.5-(float2(q.h(ci+5.3),q.h(ci+9.1))-.5)*.4; float r=length(v); rip+=v/max(r,.001)*sin((r-a*.45)*42)*saturate(1-abs(r-a*.45)*14)*(1-a)*step(h,De*1.2+.05);} Nn=normalize(lerp(Nn,float3(rip*.3*saturate(De*4),1),kal));}
float sn=saturate((Sn*2.1-.45+(Gn.z-.80)*1.6*saturate(Sn*3)+(a3-.5)*.35-C.a*.25-m.r*.18+saturate((wys-250)/200)*.35*saturate(Sn*4))*3)*saturate(Sn*12)*(1-sw*.7)*saturate((Gn.z-.62)*6); if(sn>.01){float4 c1,n1; POB(13,P,3.,c1,n1); C.rgb=lerp(C.rgb,lerp(c1.rgb,.82,.6),sn); Nn=normalize(lerp(Nn,float3((n1.xy*2-1)*.5,1),sn)); Rr=lerp(Rr,.62,sn);}
C.rgb=lerp(C.rgb,float3(.021,.036,.013)*lerp(.55,1.35,q.n(P*.16+q.n(P*.05)*2.)),saturate(m.r*1.4-.2)*smoothstep(220,900,od)*.88*(1-saturate(Sn*1.5)*.7)); /* daleki las zwarty */ float4 kc=KR.SampleLevel(KRSampler,mu,0); C.rgb=lerp(C.rgb,kc.rgb*(.35+dot(C.rgb,.9)),kc.a*Dk*.72); return C.rgb;'''
def tobj(g, tex): return g.n('TextureObject', -1500, texture=E.load_asset(tex))
def grunt8():
    zbior(); m = nowy(SW + '/M_Grunt8'); g = G(m); o = lambda t: (tobj(g, SW + '/' + t), '')
    ins = {'W': (g.n('WorldPosition', -1500), ''), 'Kam': (g.n('CameraPositionWS', -1500), ''), 'Gn': (g.n('VertexNormalWS', -1500), ''), 'TA': o('TA_Grunt_A'), 'TN': o('TA_Grunt_N'), 'M1': o('T_Swiat_M1'), 'M2': o('T_Swiat_M2'), 'KR': o('T_Swiat_Krainy'), 'RT': o('RT_Slady'),
           'Mo': (pog(g, 'Mokro'), ''), 'Ka': (pog(g, 'Kaluze'), ''), 'De': (pog(g, 'Deszcz'), ''), 'T': (pog(g, 'Czas'), ''), 'Sn': (pog(g, 'Snieg'), ''), 'Dk': (pog(g, 'Krainy'), ''), 'Sl': (pog(g, 'Slady'), ''), 'Se': (pog(g, 'Laka'), '')}
    for k in ('TA', 'TN', 'M1', 'M2', 'KR', 'RT'): ins[k][0].set_editor_property('sampler_type', ST.SAMPLERTYPE_COLOR if k in ('TA', 'KR') else ST.SAMPLERTYPE_LINEAR_COLOR)
    e = g.custom(GRUNT, ins, 'CMOT_FLOAT3', (('Nn', 'CMOT_FLOAT3'), ('Rr', 'CMOT_FLOAT1'), ('Ao', 'CMOT_FLOAT1'), ('Sp', 'CMOT_FLOAT1')))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_NORMAL, 'Nn'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(e, MP.MP_AMBIENT_OCCLUSION, 'Ao'); g.out(e, MP.MP_SPECULAR, 'Sp')
    if E.does_asset_exist(SW + '/LGT_Laka'): trawa_w_gruncie(g, ins)
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE); MEL.layout_material_expressions(m)
    bl = MEL.recompile_material(m)      # zapis tylko po udanej kompilacji; przy błędzie stary plik zostaje
    if bl: t = ' | '.join(map(str, bl)).replace('\n', ' '); print('KROK BLAD M_Grunt8:', t[max(t.find('error'), 0):][:280]); raise RuntimeError('M_Grunt8 sie nie skompilowal')
    E.save_loaded_asset(m); print('KROK M_Grunt8 zapisany'); return m
def woda8():
    m = nowy(SW + '/M_Woda8'); g = G(m); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER); m.set_editor_property('two_sided', True)
    pr = g.n('ScalarParameter', -1000, parameter_name='Prad', default_value=1.0); N_ = tobj(g, SW + '/T_Woda_N'); N_.set_editor_property('sampler_type', ST.SAMPLERTYPE_NORMAL)
    e = g.custom(NOISE + '''
float2 P=W.xy*.01; float od=length(W-Kam)*.01; float g=max(od,.3)*2/(ResolvedView.ViewSizeAndInvSize.y*ResolvedView.ViewToClip[1][1])*2; float2 gx=float2(g,0),gy=float2(0,g);
#define F(u,s) (TN.SampleGrad(TNSampler,(u)/(s),gx/(s),gy/(s)).xy*2-1)
float2 n=0; if(Pr>.01){ float sr=1-pow(abs(U.x*2-1),2.5)*.7; float v=Pr*sr; float f0=frac(T*.12),f1=frac(T*.12+.5); float2 r=float2(U.x*Sz,U.y*10); float2 k0=float2(0,-f0*v*8.3),k1=float2(0,-f1*v*8.3); float w=abs(f0*2-1);
 float2 a=lerp(F(r+k0,3.1)+F(r*1.0+k0*1.2+3.1,9.7)*.8,F(r+k1+.37,3.1)+F(r+k1*1.2+.8,9.7)*.8,w); n=a*(.35+.5*Wi+.35*Pr); }
else n=F(P+T*.35*D.xy,4.3)*(.15+.55*Wi)+F(P-T*.22*D.yx,11.)*(.12+.45*Wi);
float2 rip=0; if(De>.02&&od<45) for(int j=0;j<3;j++){float2 u=W.xy*(.036+.011*j)+j*7.7,ci=floor(u); float h=q.h(ci+j*3.1),a=frac(T*(1.1+.2*j)+h); float2 v=frac(u)-.5; float r=length(v); rip+=v/max(r,.001)*sin((r-a*.45)*42)*saturate(1-abs(r-a*.45)*14)*(1-a)*step(h,De*1.2);}
n+=rip*.35; n*=lerp(1,.35,saturate(od/600)); Nn=normalize(float3(n*.26,1)); Rr=lerp(.045,.16,saturate(od/900));
// głębokość pod punktem w metrach: przy brzegu woda przechodzi miękko w żwir, na linii wody i w bystrzu zbiera się piana
float gl=clamp((Dn-Pd)*.01*abs(normalize(W-Kam).z)*1.15,0,20), bl_=saturate(1.3-od/140); float2 fp=Pr>.01?float2(U.x*Sz,U.y*10-T*Pr*.9):P+T*.07*D.xy; float f1_=q.n(fp*1.7)*.5+q.n(fp*4.3+3.1)*.32+q.n(fp*11.)*.18;
float pia=saturate(1-abs(gl-.07-.05*sin(T*.9+P.x*.7+P.y*.5))*19)*smoothstep(.46,.72,f1_)*.6; pia=max(pia,saturate((Pr-1.05)*1.6)*saturate(1.5-gl*2.2)*smoothstep(.60,.78,f1_)*.8); pia*=bl_;
Op=lerp(1,saturate(smoothstep(.0,.16,gl+(f1_-.5)*.07)+pia),bl_); Rr=lerp(Rr,.55,pia); return lerp(float3(.012,.02,.017),float3(.36,.385,.37),pia);''',
        {'W': (g.n('WorldPosition', -1500), ''), 'Kam': (g.n('CameraPositionWS', -1500), ''), 'U': (g.n('TextureCoordinate', -1500), ''), 'TN': (N_, ''), 'T': (g.n('Time', -1500), ''), 'De': (pog(g, 'Deszcz'), ''), 'Wi': (pog(g, 'Wiatr'), ''), 'D': (pog(g, 'KierunekWiatru'), ''), 'Pr': (pr, ''), 'Sz': (g.n('ScalarParameter', -1000, parameter_name='Szerokosc', default_value=40.0), ''), 'Dn': (g.n('SceneDepthWithoutWater', -1500), ''), 'Pd': (g.n('PixelDepth', -1500), '')}, 'CMOT_FLOAT3', (('Nn', 'CMOT_FLOAT3'), ('Rr', 'CMOT_FLOAT1'), ('Op', 'CMOT_FLOAT1')))
    g.out(e, MP.MP_OPACITY, 'Op'); g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_NORMAL, 'Nn'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(g.n('Constant', -300, r=.5), MP.MP_SPECULAR)
    # wizualna przezroczystość: lekko zielona górska rzeka, dno widać do ok. 1,5 m
    s = g.n('SingleLayerWaterMaterialOutput', -300); g.c(g.n('Constant3Vector', -600, constant=unreal.LinearColor(.0011, .0019, .0015, 0)), s, 'ScatteringCoefficients'); g.c(g.n('Constant3Vector', -600, constant=unreal.LinearColor(.0125, .0042, .0060, 0)), s, 'AbsorptionCoefficients')
    g.koniec(); mi(SW + '/MI_Jezioro', m, skal={'Prad': 0.0}); mi(SW + '/MI_Rzeka', m, skal={'Prad': 1.0, 'Szerokosc': 70.0}); mi(SW + '/MI_Potok', m, skal={'Prad': 1.4, 'Szerokosc': 14.0}); return m

DS = json.load(open(K_ + 'Data/swiat.json', encoding='utf-8')); DW = json.load(open(WD + 'wody.json')) if os.path.exists(WD + 'wody.json') else {}
BEZ = str.maketrans('ąćęłńóśźżĄĆĘŁŃÓŚŹŻ', 'acelnoszzACELNOSZZ')
def siec():
    for r in DW['rzeki']:
        K, v = r['K'], r['v']; n = len(v) // K; tr = []
        for i in range(n - 1):
            for j in range(K - 1): a = i * K + j; tr += [a, a + 1, a + K, a + 1, a + K + 1, a + K]
        nz = 'Woda_' + r['nazwa'].translate(BEZ).replace(' ', '_'); NAR.zrob_siatke(SW + '/' + nz, [V(p[0], p[1], p[2]) for p in v], [unreal.Vector2D(p[3], p[4]) for p in v], tr, E.load_asset(SW + ('/MI_Rzeka' if K and nz in ('Woda_Srebrna', 'Woda_Bystra') else '/MI_Potok')))
        print('KROK woda', nz, len(tr) // 3)
    import math
    p, t = [V(0, 0, 0)], []
    for k in range(8):
        for i in range(48): a = i / 48 * 2 * math.pi; p.append(V(math.cos(a) * 100 * (k + 1) / 8, math.sin(a) * 100 * (k + 1) / 8, 0))
    for i in range(48): t += [0, 1 + i, 1 + (i + 1) % 48]
    for k in range(7):
        for i in range(48): a, b = 1 + k * 48 + i, 1 + k * 48 + (i + 1) % 48; t += [a, a + 48, b, b, a + 48, b + 48]
    NAR.zrob_siatke(SW + '/Woda_Jezioro', p, [unreal.Vector2D(q.x, q.y) for q in p], t, E.load_asset(SW + '/MI_Jezioro'))
def miejsce_(nr, nazwa, x, y, yaw=-90):
    a = aktor(unreal.TargetPoint, 'Miejsce ' + nazwa, 'Przenoszenie', V(x, y, 0), R(0, 0, yaw)); ustaw(a, tags=['Teleport', '%02d %s' % (nr, nazwa), 'NaZiemi']); return a
LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); MAPA8 = '/Game/Mapy/Swiat'
def mapa():
    if E.does_asset_exist(MAPA8):      # mapa jest w całości robiona skryptem: czyścimy i robimy od nowa
        assert LES.load_level(MAPA8); [EAS.destroy_actor(a) for a in EAS.get_all_level_actors() if not isinstance(a, unreal.WorldSettings)]
    else: assert LES.new_level(MAPA8, False)
    swiatlo(); do_gry(); mx = {m['nazwa']: m for m in DS['miejsca']}
    for a in EAS.get_all_level_actors():
        n = a.get_actor_label()
        if n == 'StartKrola': m = mx['Miasto']; a.set_actor_location(V(m['x'], m['y'], m['z'] + 200), False, False)
        if n == 'KopulaNieba': a.set_actor_scale3d(V(4000, 4000, 4000))
        if n == 'Mgla': ustaw(a.get_component_by_class(unreal.ExponentialHeightFogComponent), fog_density=.006, fog_height_falloff=.035)
    t = NAR.zrob_teren(WD + 'teren.r16', E.load_asset(SW + '/M_Grunt8'), False); assert t; print('KROK teren', t.get_actor_label())
    for r in DW['rzeki']:
        nz = 'Woda_' + r['nazwa'].translate(BEZ).replace(' ', '_'); a = aktor(unreal.StaticMeshActor, nz, 'Woda'); c = a.static_mesh_component; c.set_static_mesh(E.load_asset(SW + '/' + nz)); c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); ustaw(c, cast_shadow=False)
    for i, j in enumerate(DW['jeziora']):
        a = aktor(unreal.StaticMeshActor, 'Jezioro_%d' % i, 'Woda', V(j['x'], j['y'], j['z'])); a.set_actor_scale3d(V(j['r'] / 100 * 1.25, j['r'] / 100, 1)); c = a.static_mesh_component; c.set_static_mesh(E.load_asset(SW + '/Woda_Jezioro')); c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); ustaw(c, cast_shadow=False)
    miejsce_(1, 'Miasto', mx['Miasto']['x'], mx['Miasto']['y']); miejsce_(2, 'Wzgórze zamkowe', mx['Wzgórze zamkowe']['x'], mx['Wzgórze zamkowe']['y'], 0)
    for i, k in enumerate(DS['krainy']): miejsce_(3 + i, k['nazwa'], k['x'], k['y'])
    print('KROK zapis', LES.save_current_level(), len(EAS.get_all_level_actors()))

# ---------- rośliny ----------
RO = '/Game/Swiat/Rosliny8'; ML = '/Game/Megaplant_Library'
SNIEG = 'float sn=saturate((Sn*1.7-.35+(q.n(W.xy*.021)+q.n(W.xy*.13)-1)*.7)*2.2)*saturate((GZ)*2.2)*saturate(Sn*8);'
def wspolne(g): return {'W': (g.n('WorldPosition', -1500), ''), 'O': (pien(g), ''), 'R': (g.n('PerInstanceRandom', -1500), ''), 'Mo': (pog(g, 'Mokro'), ''), 'Sn': (pog(g, 'Snieg'), '')}
def lisc8():
    """Liście i źdźbła: kolor z alfą, normalna; wiatr z porywami jak w dźwięku, moknie, trzyma śnieg, trawa znika na wydeptanym."""
    m = nowy(SW + '/M_Lisc8'); g = G(m); m.set_editor_property('two_sided', True); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE); m.set_editor_property('opacity_mask_clip_value', .36)
    a = par_tex(g, 'Kolor', BIALA, ST.SAMPLERTYPE_COLOR); n = par_tex(g, 'Normalna', SW + '/Grunt/N_00', ST.SAMPLERTYPE_LINEAR_COLOR); sk = lambda k, d: (g.n('ScalarParameter', -1000, parameter_name=k, default_value=d), '')
    ins = wspolne(g); ins.update({'A': (a, 'RGB'), 'B': (g.n('VectorParameter', -1000, parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1)), ''), 'N': (n, 'RGB'), 'K': sk('KuGorze', .15), 'Pr': sk('Przeswit', .8), 'Roz': sk('Rozne', .22), 'Zas': sk('Zasieg', 0), 'Lak': sk('Laka', 1), 'Sez': sk('Sezon', 1), 'Kw': sk('Kwiat', 0), 'Se': (pog(g, 'Laka'), '')})      # Laka=0: zboże, bez łąkowych płatów
    e = g.custom(NOISE + """float3 w=normalize(mul(float3(N.xy*2-1,.75),Parameters.TangentToWorld)); w*=Parameters.TwoSidedSign; w.z=lerp(w.z,abs(w.z),K); w=normalize(lerp(w,float3(0,0,1),K)); float GZ=w.z*.6+.45; """ + SNIEG + """
float pm=q.n(O.xy*.0009); float3 c=A*B*lerp(1-Roz,1+Roz,R)*lerp(float3(.92,1,.88),float3(1.14,1.03,.84),pm); float dr_=0; [branch] if(Zas>.5){""" + 'float2 P=O.xy*.01; ' + PLATY.replace('LK_', 'Lak>.5') + DUZE + """ c*=lerp(duz_s,duz_l*lerp(1,float3(1.15,.97,1.04),su_l*.8)*lerp(1,float3(.60,.72,.66),ge_l*.85),Lak); c*=lerp(1,Se.rgb,Sez*(1-Kw*.75)); dr_=(du2-.5)*.16+(du1-.5)*.10+su_l*.08-ge_l*.08;} c*=lerp(1,.70,Mo); Ss=c*float3(.85,1,.42)*Pr*(1-sn*.8); c=lerp(c,.62,sn); Rr=lerp(lerp(.62+dr_,.30,Mo),.65,sn); Nn=w*Parameters.TwoSidedSign; return c;""", ins, 'CMOT_FLOAT3', (('Ss', 'CMOT_FLOAT3'), ('Rr', 'CMOT_FLOAT1'), ('Nn', 'CMOT_FLOAT3')))
    m.set_editor_property('tangent_space_normal', False); g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_SUBSURFACE_COLOR, 'Ss'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(e, MP.MP_NORMAL, 'Nn'); g.out(a, MP.MP_OPACITY_MASK, 'A'); g.out(g.n('Constant', -300, r=.28), MP.MP_SPECULAR)
    rt = tobj(g, SW + '/RT_Slady'); rt.set_editor_property('sampler_type', ST.SAMPLERTYPE_LINEAR_COLOR)
    m1 = tobj(g, SW + '/T_Swiat_M1'); m1.set_editor_property('sampler_type', ST.SAMPLERTYPE_LINEAR_COLOR)
    wiatr(g, True, """if(Zas>.5&&Sez>.5){v.z+=(W.z-O.z)*(Se.a-1); if(Kw>.5&&frac(los*7.31)>=Ki) v=O.xyz-W.xyz-float3(0,0,4);}      // pora roku: wysokość łąki i ile kwiatów kwitnie
if(Zn>.01){float2 su=(O.xy*.01-Sl.xy)/max(Sl.z,1)+.5; float sw=0; if(all(su>.004)&&all(su<.996)) sw=RT.SampleLevel(RTSampler,su,0).r; float zn=saturate(sw*2.4-.25)*Zn; float leg=saturate(sw*3)*(1-zn); v.z-=(W.z-O.z)*leg*.55; v=lerp(v,O.xyz-W.xyz,zn); v.z-=zn*4;}
if(Zn>.01){float2 mu=(O.xy/200+2016.5)/4033; float mr=M1.SampleLevel(M1Sampler,mu,0).b; for(int i=0;i<4;i++) mr+=M1.SampleLevel(M1Sampler,mu+float2(i==0?2.6:i==1?-2.6:0,i==2?2.6:i==3?-2.6:0)/8066,0).b; float zr=saturate(mr*.34-.04+(los-.5)*.7*saturate(mr*2))*.8; v=lerp(v,O.xyz-W.xyz,zr);}      // przy drodze niższa, przydeptana
if(Zas>.5){float od_=length(O.xyz-Kam.xyz)*.01; float zd=saturate((od_-Zas*(.55+.36*los))/(Zas*.09)); if(Od>.5) zd=max(zd,saturate(1-(od_-Od*(1+.5*los))/(Od*.25))); v=lerp(v,O.xyz-W.xyz,zd); v.z-=zd*4;}      // Od: tania daleka karta pokazuje się dopiero od tej odległości
""", {'Sez': sk('Sezon', 1), 'Kw': sk('Kwiat', 0), 'Se': (pog(g, 'Laka'), ''), 'Ki': (pog(g, 'Kwiaty'), ''), 'Od': sk('Od', 0), 'Zas': sk('Zasieg', 0), 'Kam': (g.n('CameraPositionWS', -1500), ''), 'Zn': sk('Znika', 0), 'RT': (rt, ''), 'M1': (m1, ''), 'Sl': (pog(g, 'Slady'), '')})
    for u in ('INSTANCED_STATIC_MESHES', 'NANITE', 'NANITE_ASSEMBLIES', 'VOXELS'): MEL.set_material_usage(m, getattr(unreal.MaterialUsage, 'MATUSAGE_' + u))
    g.koniec(); return m
# ile rudy żelaza jest przy skale (kanał g mapy M2, największa wartość z 9 punktów do 24 m wokół); całe kamienie mają jedną wartość
RUDA = '''{float2 mu=(O.xy/200+2016.5)/4033; for(int i=0;i<9;i++){float2 k=i==0?float2(0,0):float2(cos(i*.7854),sin(i*.7854))*(i%2?12:24)/8066; ru=max(ru,M2.SampleLevel(M2Sampler,mu+k,0).g);} ru=smoothstep(.12,.5,ru);}
'''
def kora8(nazwa='M_Kora8', wiatr_=True):
    m = nowy(SW + '/' + nazwa); g = G(m); a = par_tex(g, 'Kolor', BIALA, ST.SAMPLERTYPE_COLOR); n = par_tex(g, 'Normalna', SW + '/Grunt/N_00', ST.SAMPLERTYPE_LINEAR_COLOR)
    ins = wspolne(g); ins.update({'A': (a, 'RGB'), 'N': (n, 'RGB'), 'GN': (g.n('VertexNormalWS', -1500), '')})
    if not wiatr_:      # skały: przy rudzie żelaza jaśniejsze i rdzawe, bo ciemny skan z mchem wyglądał tam na czarny
        ins['M2'] = (tobj(g, SW + '/T_Swiat_M2'), ''); ins['M2'][0].set_editor_property('sampler_type', ST.SAMPLERTYPE_LINEAR_COLOR)
        ins['Py'] = (g.n('ScalarParameter', -1000, parameter_name='Pyl', default_value=0.0), '')      # drobne kamienie na skarpach: przykurzone i jaśniejsze, bez mchu
    ruda = '' if wiatr_ else RUDA
    e = g.custom(NOISE + """float3 t=float3(N.xy*2-1,0); t.z=sqrt(saturate(1-dot(t.xy,t.xy))); Nn=t; float GZ=GN.z-.15; float ru=0; """ + SNIEG + ruda + """
float mech=saturate((q.n(W.xy*.02+W.z*.013)-.42)*3)*saturate(1-(W.z-O.z)/160)*.7*(1-ru*.85)""" + ('' if wiatr_ else '*(1-Py*.8)') + """; float3 c=A*lerp(.85,1.12,R);""" + ('' if wiatr_ else ' c=lerp(c,pow(max(dot(A,float3(.3,.59,.11)),.012),.62)*lerp(float3(.92,.76,.60),float3(.90,.84,.74),frac(R*5.1)),Py);') + """ if(ru>.01){float l=max(dot(A,float3(.3,.59,.11)),.012); c=lerp(c,pow(l,.55)*lerp(float3(1.12,.76,.56),float3(1.02,.86,.72),R)*lerp(.88,1.12,frac(R*7.3)),ru);} c=lerp(c,dot(c,.33)*float3(.75,1.05,.32),mech); c*=lerp(1,.58,Mo); Rr=lerp(lerp(.86,.45,Mo),.65,sn); Ao=N.z; return lerp(c,.72,sn);""", ins, 'CMOT_FLOAT3', (('Nn', 'CMOT_FLOAT3'), ('Rr', 'CMOT_FLOAT1'), ('Ao', 'CMOT_FLOAT1')))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_NORMAL, 'Nn'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(e, MP.MP_AMBIENT_OCCLUSION, 'Ao')
    if wiatr_: wiatr(g, False)
    for u in ('INSTANCED_STATIC_MESHES', 'NANITE', 'NANITE_ASSEMBLIES', 'VOXELS'): MEL.set_material_usage(m, getattr(unreal.MaterialUsage, 'MATUSAGE_' + u))
    g.koniec(); return m
# plik z Fab: (nasza nazwa, wysokość największego w cm, ugięcie korony na wietrze w cm)
GAT = {'Norway_Spruce': ('Swierk', 2885, 16), 'European_Beech': ('Buk', 2622, 15), 'Silver_Birch': ('Brzoza', 1560, 24), 'Common_Hazel': ('Leszczyna', 539, 12), 'European_Beech_Sapling': ('Buczek', 294, 16), 'Bracken_Fern': ('Paproc', 113, 12)}
def nanit(s, trawa=False):
    n = s.get_editor_property('nanite_settings'); P_ = unreal.NaniteShapePreservation.PRESERVE_AREA
    if not n.get_editor_property('enabled') or trawa and n.get_editor_property('shape_preservation') != P_:
        n.set_editor_property('enabled', True)
        if trawa: n.set_editor_property('shape_preservation', P_)      # bez tego cienkie źdźbła znikały już ok. 35 m od kamery
        s.set_editor_property('nanite_settings', n)
def rosliny8():
    ml, mk = lisc8(), kora8(); szt = {}
    for t in E.list_assets(ML, True): t = t.split('.')[0]; szt[t.rsplit('/', 1)[1]] = t
    TX = lambda s: E.load_asset(szt[s]) if s in szt else None; spis = {}
    for p in sorted(E.list_assets(RO, False)):
        s = E.load_asset(p.split('.')[0])
        if not isinstance(s, unreal.StaticMesh): continue
        nz = s.get_name(); k = next((k for k in sorted(GAT, key=len, reverse=True) if k in nz or nz.startswith('SM_' + GAT[k][0])), None)
        if not k: continue
        lit = nz[-1]; on, H0, ug = GAT[k]; b = s.get_bounding_box(); h = b.max.z; ch = [] 
        for i, z in enumerate(s.static_materials):
            mm = z.material_interface.get_name() if z.material_interface else ''; rdz = mm.replace('MI_', 'T_').replace('Bark_Blend', 'Bark_Smooth')
            if mm.startswith('MI_8'): mm = 'MI_' + mm[4:-2]; rdz = mm.replace('MI_', 'T_').replace('Bark_Blend', 'Bark_Smooth')
            nowa = '%s/MI_8%s_%s' % (RO, mm[3:], lit)
            kol = next((TX(c) for c in (rdz + '_CA', rdz + '_C', rdz.replace('_01_Foliage', '_01_Foliage') + '_CA') if TX(c)), None); nor = next((TX(c) for c in (rdz + '_NT', rdz + '_NAH') if TX(c)), None)
            lisc = 'oliage' in mm or 'Fern' in mm
            if not kol: print('KROK BRAK TEKSTUR', nz, mm); continue
            x = mi(nowa, ml if lisc else mk, {'Kolor': kol, 'Normalna': nor}, BARW.get(on) if lisc else None, dict({'Wiatr': ug * h / H0, 'Wysokosc': h}, **({'Trzepot': .45, 'KuGorze': .12, 'Przeswit': .42} if lisc else {})))
            s.set_material(i, x); ch.append(mm)
        s.set_editor_property('body_setup', s.get_editor_property('body_setup')) if False else None
        nanit(s); E.save_loaded_asset(s); nowa = '%s/SM_%s_%s' % (RO, on, lit)
        if p.split('.')[0] != nowa and not E.does_asset_exist(nowa): E.rename_asset(p.split('.')[0], nowa)
        print('KROK roslina', on, lit, round(h), 'pien %.0f' % NAR.promien_pnia(s), ch)
BARW = {'Swierk': (.50, .78, .46), 'Buk': (.72, .84, .56), 'Buczek': (.76, .88, .58), 'Brzoza': (.78, .84, .58), 'Leszczyna': (.70, .82, .54), 'Paproc': (.62, .80, .46)}
KEPY = {'Trawa_A': ('grass_medium_02', 57, (.62, .95, .42)), 'Trawa_B': ('grass_medium_02', 45, (.66, .98, .42)), 'Trawa_C': ('grass_medium_02', 34, (.60, .98, .40)), 'Murawa': ('grass_bermuda_01', 31, (1.15, 1.3, .85)), 'Mlecz': ('dandelion_01', 17, (1, 1, 1)), 'Pokrzywa': ('nettle_plant', 63, (1, 1.05, .9)), 'Ziele': ('weed_plant_02', 10, (1, 1, 1)), 'Jaskier': ('celandine_01', 20, (1, 1, 1)), 'Krzewinka': ('shrub_03', 65, (1, 1, 1))}
# zasięg w metrach: kępy maleją do zera pojedynczo między 55 a 100% zasięgu, więc łąka nie kończy się kreską
ZASIEG = {'Trawa_A': 110, 'Trawa_B': 110, 'Trawa_C': 90, 'Murawa': 45, 'Mlecz': 50, 'Jaskier': 50, 'Ziele': 40, 'Pokrzywa': 60, 'Krzewinka': 60, 'Trawa_Dal': 450, 'Klosowka': 95, 'Sucha': 80, 'Turzyca': 90, 'Trzcina': 190, 'Palka': 150, 'Rumianek': 75, 'Mak': 85, 'Chaber': 75, 'Koniczyna': 50, 'Krwawnik': 75, 'Oset': 90, 'Lopian': 70, 'Zboze_A': 60, 'Zboze_B': 60, 'Zboze_Dal': 240}
def laka_zboze():      # samo dopisanie parametru do gotowych materiałów zboża, bez importu modeli
    for n in ('Zboze_A', 'Zboze_B', 'Zboze_Dal'): i = E.load_asset(RO + '/Trawa/MI_' + n); [MEL.set_material_instance_scalar_parameter_value(i, k_, 0.0) for k_ in ('Laka', 'Sezon')]; MEL.update_material_instance(i); E.save_loaded_asset(i); print('KROK zboze Laka', n, MEL.get_material_instance_scalar_parameter_value(i, 'Laka'))
def trawy8():
    ml = E.load_asset(SW + '/M_Lisc8')
    for z in sorted({v[0] for v in KEPY.values()}): tekstura(WD + 'Trawa/' + z + '_K.png', RO + '/Trawa/T_' + z + '_K', True, TC.TC_BC7); tekstura(WD + 'Trawa/' + z + '_N.png', RO + '/Trawa/T_' + z + '_N', False, TC.TC_BC7)
    for n, (z, h, bar) in KEPY.items():
        t = unreal.AssetImportTask(); ustaw(t, filename=WD + 'Trawa/' + n + '.glb', destination_path='/Game/Swiat/Rosliny8/Trawa/Imp_' + n, automated=True, replace_existing=True, save=False); AT.import_asset_tasks([t])
        s = next(E.load_asset(q.split('.')[0]) for q in E.list_assets(RO + '/Trawa/Imp_' + n, True) if isinstance(E.load_asset(q.split('.')[0]), unreal.StaticMesh))
        x = mi(RO + '/Trawa/MI_' + n, ml, {'Kolor': E.load_asset(RO + '/Trawa/T_' + z + '_K'), 'Normalna': E.load_asset(RO + '/Trawa/T_' + z + '_N')}, bar, {'Wiatr': h * .30, 'Wysokosc': h, 'Trzepot': 1.1, 'Ugina': 1.0, 'KuGorze': .55, 'Przeswit': .7, 'Znika': 1.0, 'Zasieg': ZASIEG[n]})
        nanit(s, True); s.set_material(0, x); cel = RO + '/Trawa/SM_' + n
        if E.does_asset_exist(cel): E.delete_asset(cel)
        E.rename_asset(s.get_path_name().split('.')[0], cel); s = E.load_asset(cel); E.save_loaded_asset(s); E.delete_directory(RO + '/Trawa/Imp_' + n); print('KROK kepa', n, s.get_num_triangles(0), round(s.get_bounding_box().max.z))
    daleka8()
    typy_lak(); zboze8()
def kepa8(n, plik, mat, h=True):
    """Jedna kępa z pliku glb: import do katalogu obok, Nanite, materiał, dopiero potem podmiana starej siatki."""
    D_ = RO + '/Trawa/'; t = unreal.AssetImportTask(); ustaw(t, filename=WD + 'Trawa/' + plik + '.glb', destination_path=D_ + 'Imp_' + n, automated=True, replace_existing=True, save=False); AT.import_asset_tasks([t])
    s = next(x for x in (E.load_asset(q.split('.')[0]) for q in E.list_assets(D_ + 'Imp_' + n, True)) if isinstance(x, unreal.StaticMesh)); nanit(s, True); s.set_material(0, mat); cel = D_ + 'SM_' + n
    if E.does_asset_exist(cel): E.delete_asset(cel)
    E.rename_asset(s.get_path_name().split('.')[0], cel); s = E.load_asset(cel); E.save_loaded_asset(s); E.delete_directory(D_ + 'Imp_' + n); print('KROK kepa', n, s.get_num_triangles(0), round(s.get_bounding_box().max.z)); return s
def daleka8():
    """Tania daleka warstwa: 30 źdźbeł po jednym trójkącie z swiat_ziola.py. Blisko (do ok. 40 m) ich nie widać, tam rosną prawdziwe kępy."""
    D_ = RO + '/Trawa/'; k = tekstura(WD + 'Trawa/trawa_dal_K.png', D_ + 'T_trawa_dal_K', True, TC.TC_BC7); no = tekstura(WD + 'Trawa/trawa_dal_N.png', D_ + 'T_trawa_dal_N', False, TC.TC_BC7); v = KEPY['Trawa_A']
    print('KROK trojkaty pelnej kepy', E.load_asset(D_ + 'SM_Trawa_A').get_num_triangles(0))
    kepa8('Trawa_Dal', 'Trawa_Karta', mi(D_ + 'MI_Trawa_Dal', E.load_asset(SW + '/M_Lisc8'), {'Kolor': k, 'Normalna': no}, v[2], {'Wiatr': v[1] * .30, 'Wysokosc': v[1], 'Trzepot': .8, 'Ugina': 0.0, 'KuGorze': .8, 'Przeswit': .45, 'Znika': 1.0, 'Zasieg': ZASIEG['Trawa_Dal'], 'Od': 34.0}))
# nasze rośliny z swiat_ziola.py: wysokość cm, barwa, czy kwitnie (kwiaty znikają poza sezonem)
ZIOLA = {'Klosowka': (90, (.95, 1.0, .85), 0), 'Sucha': (46, (.92, .92, .80), 0), 'Turzyca': (66, (.95, 1.05, .80), 0), 'Trzcina': (240, (.95, 1.0, .85), 0), 'Palka': (180, (.95, 1.05, .85), 0), 'Rumianek': (48, (1, 1, 1), 1), 'Mak': (60, (1, 1, 1), 1), 'Chaber': (60, (1, 1, 1), 1), 'Koniczyna': (25, (1, 1, 1), 1), 'Krwawnik': (56, (1, 1, 1), 1), 'Oset': (105, (1, 1, 1), 1), 'Lopian': (32, (1, 1.02, .9), 0)}
def ziola8():
    D_ = RO + '/Trawa/'; ml = E.load_asset(SW + '/M_Lisc8'); k = tekstura(WD + 'Trawa/ziola_K.png', D_ + 'T_ziola_K', True, TC.TC_BC7); no = tekstura(WD + 'Trawa/ziola_N.png', D_ + 'T_ziola_N', False, TC.TC_BC7)
    for n, (h, bar, kw) in ZIOLA.items():
        kepa8(n, n, mi(D_ + 'MI_' + n, ml, {'Kolor': k, 'Normalna': no}, bar, {'Wiatr': h * (.16 if h > 120 else .26), 'Wysokosc': h, 'Trzepot': .7, 'Ugina': 1.0, 'KuGorze': .5, 'Przeswit': .55, 'Rozne': .16, 'Znika': 1.0, 'Zasieg': ZASIEG[n], 'Laka': 0.0 if kw or h > 120 else 1.0, 'Kwiat': float(kw)}))
def typy_lak():
    paproc = [(RO + '/SM_Paproc_' + l, d) for l, d in (('A', 1.6), ('B', 2.2), ('C', 2.6), ('D', 2.0))]; T = lambda n: RO + '/Trawa/SM_' + n
    # (siatka, sztuk na 100 m2 (tak liczy silnik), skala od, do, zasięg m)
    typy = {'Laka': [(T('Trawa_A'), 90, .6, 1.1, 90), (T('Trawa_B'), 150, .6, 1.15, 90), (T('Trawa_C'), 320, .8, 1.4, 70), (T('Murawa'), 420, .9, 1.5, 32), (T('Mlecz'), 10, .8, 1.3, 50), (T('Jaskier'), 10, .8, 1.3, 50), (T('Ziele'), 16, .8, 1.4, 40), (T('Trawa_A'), 80, .9, 1.7, 110), (T('Trawa_Dal'), 60, .9, 1.7, 450)],
            'Las': [(p, d * 3.2, .7, 1.3, 110) for p, d in paproc if E.does_asset_exist(p)] + [(T('Murawa'), 70, .9, 1.5, 32), (T('Trawa_C'), 40, .7, 1.2, 50), (T('Krzewinka'), 5, .8, 1.3, 60)], 'Brzeg': [(T('Pokrzywa'), 22, .8, 1.5, 60), (T('Trawa_A'), 170, .9, 1.5, 80), (T('Turzyca'), 70, .8, 1.3, 90)],
            # krainy: kwietna łąka, skraj pól, suche wzgórza, szuwar nad wodą, pobocze
            'Kwiaty': [(T('Rumianek'), 60, .8, 1.25, 75), (T('Koniczyna'), 90, .8, 1.3, 50), (T('Krwawnik'), 34, .8, 1.25, 75), (T('Klosowka'), 45, .8, 1.2, 95)],
            'Polne': [(T('Mak'), 62, .85, 1.25, 85), (T('Chaber'), 62, .85, 1.2, 75), (T('Klosowka'), 40, .7, 1.1, 95)],
            'Sucha': [(T('Sucha'), 330, .8, 1.4, 80), (T('Klosowka'), 50, .7, 1.0, 95), (T('Krwawnik'), 6, .7, 1.0, 75)],
            'Szuwar': [(T('Trzcina'), 75, .8, 1.15, 190), (T('Palka'), 40, .8, 1.15, 150), (T('Turzyca'), 90, .9, 1.4, 90)],
            'Pobocze': [(T('Lopian'), 24, .8, 1.4, 70), (T('Oset'), 13, .75, 1.15, 90), (T('Pokrzywa'), 12, .7, 1.2, 60), (T('Koniczyna'), 26, .7, 1.1, 50)]}
    typy_traw(typy)
def typy_traw(typy, mat=None):
    for n, l in typy.items():
        p = SW + '/LGT_' + n; a = E.load_asset(p) if E.does_asset_exist(p) else AT.create_asset('LGT_' + n, SW, unreal.LandscapeGrassType, unreal.LandscapeGrassTypeFactory()); v = []
        for sc, d, s0, s1, zas in l:
            zas = ZASIEG.get(sc.rsplit('SM_', 1)[1], zas)
            g = unreal.GrassVariety(); ustaw(g, grass_mesh=E.load_asset(sc), grass_density=unreal.PerPlatformFloat(d), use_grid=True, placement_jitter=1.0, start_cull_distance=unreal.PerPlatformInt(int(zas * 98)), end_cull_distance=unreal.PerPlatformInt(int(zas * 100)), min_lod=-1, scaling=unreal.GrassScaling.UNIFORM, scale_x=unreal.FloatInterval(s0, s1), random_rotation=True, align_to_surface=True, cast_dynamic_shadow=n == 'Kamienie', override_materials=mat(sc) if mat else []); v.append(g)
        ustaw(a, grass_varieties=v); E.save_loaded_asset(a); print('KROK trawa', n, len(v))
def kamienie8():      # drobne kamienie na skarpach, w kamieniołomie i na poboczach: nasze gotowe skały w małej skali, bez kolizji
    S_ = lambda n: RO + '/Skaly/SM_' + n; mt = {}
    for q in ('rock_09', 'rock_moss_set_02'): mt[q] = mi(RO + '/Skaly/MI_Drobne_' + q, E.load_asset(SW + '/M_Skala8'), {'Kolor': E.load_asset(RO + '/Skaly/T_' + q + '_K'), 'Normalna': E.load_asset(RO + '/Skaly/T_' + q + '_N')}, None, {'Pyl': .8}); E.save_loaded_asset(mt[q])
    typy_traw({'Kamienie': [(S_('rock_09_A'), 420, .7, 3.2, 60), (S_('rock_moss_set_02_C'), 34, .07, .22, 120), (S_('rock_moss_set_02_B'), 22, .09, .34, 140), (S_('rock_moss_set_02_F'), 11, .09, .28, 140)]}, lambda sc: [mt['rock_09' if 'rock_09' in sc else 'rock_moss_set_02']])
def typy_na_mapie():
    """Teren pamięta listę rodzajów trawy w samej mapie. Po dodaniu albo przestawieniu rodzaju w M_Grunt8 trzeba ją odświeżyć, inaczej wagi trafiają do złych rodzajów."""
    assert LES.load_level(MAPA8); l = EAS.get_all_level_actors(); t = [a for a in l if isinstance(a, unreal.LandscapeProxy)]; assert t; ile = len(l)
    for a in t: a.set_editor_property('grass_types_overrides', {}); a.modify(True)
    print('KROK typy trawy na mapie', len(t), 'aktorow', ile, len(EAS.get_all_level_actors()), LES.save_current_level())
def zboze8():
    """Stojące zboże: własny model z swiat_zboze.py (łodygi, liście, kłosy). Dwie gęste kępy blisko, jedna szeroka daleko."""
    ml = E.load_asset(SW + '/M_Lisc8'); D_ = RO + '/Trawa/'; k = tekstura(WD + 'Trawa/zboze_K.png', D_ + 'T_zboze_K', True, TC.TC_BC7); no = tekstura(WD + 'Trawa/zboze_N.png', D_ + 'T_zboze_N', False, TC.TC_BC7)
    for n in ('Zboze_A', 'Zboze_B', 'Zboze_Dal'):
        t = unreal.AssetImportTask(); ustaw(t, filename=WD + 'Trawa/' + n + '.glb', destination_path=D_ + 'Imp_' + n, automated=True, replace_existing=True, save=False); AT.import_asset_tasks([t])
        s = next(x for x in (E.load_asset(q.split('.')[0]) for q in E.list_assets(D_ + 'Imp_' + n, True)) if isinstance(x, unreal.StaticMesh)); nanit(s, True)
        s.set_material(0, mi(D_ + 'MI_' + n, ml, {'Kolor': k, 'Normalna': no}, (.93, .97, 1.0), {'Wiatr': 13.0, 'Wysokosc': 115.0, 'Trzepot': .45, 'Ugina': 1.0, 'KuGorze': .45, 'Przeswit': .45, 'Rozne': .14, 'Znika': 1.0, 'Zasieg': ZASIEG[n], 'Laka': 0.0, 'Sezon': 0.0})); cel = D_ + 'SM_' + n
        if E.does_asset_exist(cel): E.delete_asset(cel)
        E.rename_asset(s.get_path_name().split('.')[0], cel); s = E.load_asset(cel); E.save_loaded_asset(s); E.delete_directory(D_ + 'Imp_' + n); print('KROK zboze', n, s.get_num_triangles(0), round(s.get_bounding_box().max.z))
    typy_traw({'Zboze': [(D_ + 'SM_Zboze_A', 500, .82, 1.05, 60), (D_ + 'SM_Zboze_B', 450, .85, 1.08, 60), (D_ + 'SM_Zboze_Dal', 250, .88, 1.06, 240)]})
def trawa_w_gruncie(g, ins):
    """Gdzie rośnie trawa: wagi liczone z tych samych map co kolor ziemi."""
    k = {x: ins[x] for x in ('W', 'Gn', 'M1', 'M2')}
    e = g.custom(NOISE + POLA + """float2 mu=(W.xy/200+2016.5)/4033; float4 m=M1.SampleLevel(M1Sampler,mu,0),z=M2.SampleLevel(M2Sampler,mu,0); float2 P=W.xy*.01; float a=q.n(P*.05),b=q.n(P*.31); """+PLATY.replace('LK_','true')+"""
float mr=0; for(int i=0;i<4;i++) mr+=M1.SampleLevel(M1Sampler,mu+float2(i==0?3.2:i==1?-3.2:0,i==2?3.2:i==3?-3.2:0)/8066,0).b*.25; float zm=max(max(z.r,z.g),max(z.b,z.a)), f1=q.n(P*.47+3.);
float goly=saturate(1.1-max(m.b*2.6,mr*1.9)+(f1-.5)*1.3*saturate(mr*7))*saturate(1-m.a*1.6)*saturate(1-zm*2.5+(f1-.5)*.9*smoothstep(0,.2,zm))*(pole>.05?0:1)*saturate((Gn.z-.76)*9+(f1-.5)*1.2*step(Gn.z,.90));
float st=1-Gn.z, sk_=saturate(q.n(P*.16+40.)*1.5+q.n(P*.6)*.7-.62); Kam=sk_*saturate(smoothstep(.07,.17,st+(a-.5)*.06)*1.2+smoothstep(.035,.08,st)*.05+z.a*.55+saturate(m.a*1.5)*.15+saturate(mr*3)*.06)*saturate(1-m.b*1.8)*(1-m.r*.5)*(pole>.05?0:1);
// krainy roślin: pf = pole do 14 m obok, mr6 = droga do 6 m obok, wo = woda (kanał zwir pełny), ws = skraj wody
float pf=0,mr6=0,wo=0; for(int i=0;i<4;i++){float2 k=float2(i==0?1:i==1?-1:0,i==2?1:i==3?-1:0); pf=max(pf,M1.SampleLevel(M1Sampler,mu+k*14/8066,0).g); mr6=max(mr6,M1.SampleLevel(M1Sampler,mu+k*6/8066,0).b); wo+=M1.SampleLevel(M1Sampler,mu+k*5/8066,0).a*.25;}
float l=saturate(m.r*1.3-.1), ot=goly*(1-l), wz=W.z*.01, kp=smoothstep(.56,.70,q.n(P*.043+q.n(P*.19)*.9+77.)), kg=.35+.65*smoothstep(.35,.65,q.n(P*.6+13.));
Suc=ot*saturate(max(su_l*.85,smoothstep(55,150,wz+(a-.5)*50)*.75))*(1-ge_l*.7); Kwi=ot*saturate(kp*kg+.05)*(1-Suc*.6)*(1-saturate(pf*3)); Pln=ot*kg*saturate(saturate(pf*4)*smoothstep(.34,.55,q.n(P*.07+51.))+su_l*smoothstep(.62,.74,q.n(P*.05+23.))*.6);
Pob=ot*saturate(mr6*4)*saturate(1-mr*1.7)*smoothstep(.38,.62,q.n(P*.16+61.)); Szu=(1-m.b)*saturate(1-mr6*3)*saturate((m.a-.42)*3)*saturate((.93-wo)*4)*smoothstep(.47,.60,q.n(P*.028+q.n(P*.13)*.8+31.))*saturate((Gn.z-.80)*8);
Las=goly*l*saturate(a*1.5+b*.6-.55); Brz=goly*saturate(m.a*4)*saturate(1-m.a*1.2)*saturate(a*2-.7); Zbo=(pole>.70&&pole<.80)?saturate((ed-.5)*1.5)*.97:0; return max(goly*(1-l*.92)*saturate(.62+a*.5+b*.2)*(1-su_l*.15)*(1-go_l*.45)*1.15,pole>.9?.35*b:0);""", k, 'CMOT_FLOAT1', tuple((w_, 'CMOT_FLOAT1') for w_ in ('Las', 'Brz', 'Zbo', 'Kam', 'Kwi', 'Pln', 'Suc', 'Szu', 'Pob')))
    def wej(n): i = unreal.GrassInput(); ustaw(i, name=n, grass_type=E.load_asset(SW + '/LGT_' + n)); return i
    o = g.n('LandscapeGrassOutput', -300, grass_types=[wej(n) for n in ('Kamienie', 'Laka', 'Las', 'Brzeg', 'Zboze', 'Kwiaty', 'Polne', 'Sucha', 'Szuwar', 'Pobocze')])      # silnik tworzy po jednej grupie na klatkę w tej kolejności: kamienie są tanie, więc pierwsze
    for n, w in (('Laka', 'return'), ('Las', 'Las'), ('Brzeg', 'Brz'), ('Zboze', 'Zbo'), ('Kamienie', 'Kam'), ('Kwiaty', 'Kwi'), ('Polne', 'Pln'), ('Sucha', 'Suc'), ('Szuwar', 'Szu'), ('Pobocze', 'Pob')): g.c(e, o, n, w)
def skaly8():
    """Skały, pnie i kłody z Saved/Swiat/Skaly: Nanite, mech, mokro i śnieg, kolizja z brył dopasowanych do kształtu."""
    m = kora8('M_Skala8', False); L = json.load(open(WD + 'Skaly/lista.json'))
    for q in sorted({v['zestaw'] for v in L.values()}):
        tekstura(WD + 'Skaly/' + q + '_K.png', RO + '/Skaly/T_' + q + '_K', True, TC.TC_BC7); tekstura(WD + 'Skaly/' + q + '_N.png', RO + '/Skaly/T_' + q + '_N', False, TC.TC_BC7)
        mi(RO + '/Skaly/MI_' + q, m, {'Kolor': E.load_asset(RO + '/Skaly/T_' + q + '_K'), 'Normalna': E.load_asset(RO + '/Skaly/T_' + q + '_N')})
    for n, v in L.items():
        imp = RO + '/Skaly/Imp_' + n; t = unreal.AssetImportTask(); ustaw(t, filename=WD + 'Skaly/' + n + '.glb', destination_path=imp, automated=True, replace_existing=True, save=False); AT.import_asset_tasks([t])
        s = next(x for x in (E.load_asset(q.split('.')[0]) for q in E.list_assets(imp, True)) if isinstance(x, unreal.StaticMesh)); nanit(s); s.set_material(0, E.load_asset(RO + '/Skaly/MI_' + v['zestaw'])); cel = RO + '/Skaly/SM_' + n
        if min(v['wym'][:2]) > 45 or max(v['wym']) > 250: NAR.zrob_bryle(s)
        if E.does_asset_exist(cel): E.delete_asset(cel)
        E.rename_asset(s.get_path_name().split('.')[0], cel); s = E.load_asset(cel); E.save_loaded_asset(s); E.delete_directory(imp); b = s.get_bounding_box(); print('KROK skala', n, [round(b.max.x - b.min.x), round(b.max.y - b.min.y), round(b.max.z)])
def dal8():
    """Pierścień odległych wzgórz za granicą mapy: jedna siatka Nanite i prosty materiał w barwach lasu i łąk, ze śniegiem i porami roku."""
    m = nowy(SW + '/M_Dal8'); g = G(m); ins = wspolne(g); ins['GN'] = (g.n('VertexNormalWS', -1500), '')
    e = g.custom(NOISE + """float3 t=float3(0,0,1); float GZ=GN.z; """ + SNIEG + """ float2 P=W.xy*.01; float l=q.n(P*.0045)*.6+q.n(P*.013+5)*.28+q.n(P*.045)*.14; float las=smoothstep(.40,.50,l+saturate((W.z*.01-60)/260)*.14); float z=q.n(P*.09)*.5+q.n(P*.21)*.5;
float3 c=lerp(float3(.075,.105,.022)*lerp(.8,1.2,z),float3(.018,.032,.012)*lerp(.5,1.45,z),las); c=lerp(c,float3(.5,.52,.55),sn*lerp(.95,.45,las)); Rr=.95; return c;""", ins, 'CMOT_FLOAT3', (('Rr', 'CMOT_FLOAT1'),))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE); g.koniec()
    imp = SW + '/Imp_Dal'; t = unreal.AssetImportTask(); ustaw(t, filename=WD + 'dal.glb', destination_path=imp, automated=True, replace_existing=True, save=False); AT.import_asset_tasks([t])
    s = next(x for x in (E.load_asset(q.split('.')[0]) for q in E.list_assets(imp, True)) if isinstance(x, unreal.StaticMesh)); nanit(s); s.set_material(0, m); cel = SW + '/SM_Dal'
    assert LES.load_level(MAPA8); [EAS.destroy_actor(a) for a in EAS.get_all_level_actors() if a.get_actor_label() == 'Dal']
    if E.does_asset_exist(cel): E.delete_asset(cel)
    E.rename_asset(s.get_path_name().split('.')[0], cel); s = E.load_asset(cel); unreal.EditorStaticMeshLibrary.remove_collisions(s); E.save_loaded_asset(s); E.delete_directory(imp); b = s.get_bounding_box(); print('KROK dal', b.min, b.max, 'bryl kolizji', unreal.EditorStaticMeshLibrary.get_simple_collision_count(s) + unreal.EditorStaticMeshLibrary.get_convex_collision_count(s))
    a = aktor(unreal.StaticMeshActor, 'Dal', 'Teren'); c = a.static_mesh_component; c.set_static_mesh(s); c.set_collision_profile_name('NoCollision'); ustaw(c, cast_shadow=False, affect_distance_field_lighting=False, affect_dynamic_indirect_lighting=False); print('KROK zapis', LES.save_current_level())
def sadz8():
    assert LES.load_level(MAPA8)
    for a in EAS.get_all_level_actors():
        if isinstance(a, unreal.KoronaLas): EAS.destroy_actor(a)
    aktor(unreal.KoronaLas, 'Las', 'Rosliny'); print('KROK zapis', LES.save_current_level())

def porownaj():
    """Mapa Porownanie: stare rośliny (z przodu z lewej) i nowe (z prawej) w tej samej skali, obok słupek 1,8 m."""
    P = '/Game/Mapy/Porownanie'
    if E.does_asset_exist(P): assert LES.load_level(P); [EAS.destroy_actor(a) for a in EAS.get_all_level_actors() if not isinstance(a, unreal.WorldSettings)]
    else: assert LES.new_level(P, False)
    swiatlo(); do_gry()
    def st(m, x, y, sk=1, kat=0, mat=None):
        a = aktor(unreal.StaticMeshActor, m.get_name(), 'Rosliny', V(x, y, 0), R(0, 0, kat)); a.set_actor_scale3d(V(sk, sk, sk)); a.static_mesh_component.set_static_mesh(m)
        if mat: a.static_mesh_component.set_material(0, mat)
        return a
    st(E.load_asset('/Engine/BasicShapes/Plane'), 0, 0, 400, 0, E.load_asset('/Game/Swiat/Grunt/M_Grunt') if E.does_asset_exist('/Game/Swiat/Grunt/M_Grunt') else None)
    ar = unreal.AssetRegistryHelpers.get_asset_registry(); sm = lambda d: {str(q.asset_name): q.get_asset() for q in ar.get_assets_by_path(d, True) if str(q.asset_class_path.asset_name) == 'StaticMesh'}
    stare, nowe = sm('/Game/Swiat/Rosliny'), sm(RO); zn = lambda d, *s: next((m for n, m in sorted(d.items()) if all(q.lower() in n.lower() or q.lower() in m.get_path_name().lower() for q in s)), None)
    pary = [(('fir_a',), 'SM_Swierk_A'), (('beech_a',), 'SM_Buk_A'), (('birch_b',), 'SM_Brzoza_A'), (('young',), 'SM_Buczek_A'), (('fern_02',), 'SM_Paproc_A'), (('grass_medium_01',), 'SM_Trawa_A')]
    for i, (s, n) in enumerate(pary):
        x = i * 6000; a, b = zn(stare, *s), nowe.get(n); d = 1100 if i < 3 else 220 if i == 3 else 90 if i == 4 else 60
        if i < 5: [st(m, x + zk * d, 0) for zk, m in ((-1, a), (1, b)) if m]
        else:
            import random; random.seed(1); [st(m, x + zk * d + random.uniform(-50, 50), random.uniform(-60, 60), 1, random.uniform(0, 360)) for zk, m in ((-1, a), (1, b)) if m for _ in range(14 if zk < 0 else 6)]
        c = st(E.load_asset('/Engine/BasicShapes/Cube'), x, 0); c.set_actor_scale3d(V(.06, .06, 1.8 if i < 4 else .5)); c.set_actor_location(V(x, 0, 90 if i < 4 else 25), False, False); print('KROK para', a.get_name() if a else None, n if b else 'BRAK ' + n)
    print('KROK zapis', LES.save_current_level())

def zwykle8(ile=3):
    """Tekstury z Fab są wirtualne, nasze materiały czytają zwykłe. Po trzy na jedno uruchomienie, bo przeliczanie bierze dużo pamięci."""
    for q in E.list_assets(ML, True):
        q = q.split('.')[0]; n = q.rsplit('/', 1)[1]
        if not n.startswith('T_') or 'PVE' in n: continue
        x = E.load_asset(q)
        if not isinstance(x, unreal.Texture2D) or not x.get_editor_property('virtual_texture_streaming'): continue
        if ile == 0: print('KROK jeszcze'); return
        x.modify(); ustaw(x, max_texture_size=4096); x.set_editor_property('virtual_texture_streaming', False); print('KROK zwykla', n, x.blueprint_get_size_x(), E.save_loaded_asset(x)); ile -= 1; del x; unreal.SystemLibrary.collect_garbage()
    if ile: print('KROK wszystkie')
