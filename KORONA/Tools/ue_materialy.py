import unreal
E = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
AT = unreal.AssetToolsHelpers.get_asset_tools()
ST = unreal.MaterialSamplerType

def nowy(path, cls=unreal.Material, fac=unreal.MaterialFactoryNew):
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        if cls is unreal.Material: MEL.delete_all_material_expressions(m)
        return m
    d, n = path.rsplit('/', 1)
    return AT.create_asset(n, d, cls, fac())

class G:
    """Skrót do budowania grafu materiału."""
    def __init__(s, m): s.m = m; s.y = 0
    def n(s, cls, x=-800, **kw):
        e = MEL.create_material_expression(s.m, getattr(unreal, 'MaterialExpression' + cls), x, s.y); s.y += 130
        for k, v in kw.items(): e.set_editor_property(k, v)
        return e
    def c(s, a, b, pin='', out=''):
        assert MEL.connect_material_expressions(a, out, b, pin), (a.get_name(), out, b.get_name(), pin)
        return b
    def custom(s, code, inputs, out_type, extra=()):
        e = s.n('Custom', -300, code=code, output_type=getattr(unreal.CustomMaterialOutputType, out_type))
        ins = []
        for nm in inputs:
            i = unreal.CustomInput(); i.set_editor_property('input_name', nm); ins.append(i)
        e.set_editor_property('inputs', ins)
        ex = []
        for nm, t in extra:
            o = unreal.CustomOutput(); o.set_editor_property('output_name', nm); o.set_editor_property('output_type', getattr(unreal.CustomMaterialOutputType, t)); ex.append(o)
        e.set_editor_property('additional_outputs', ex)
        for nm, (src, pin) in inputs.items(): s.c(src, e, nm, pin)
        return e
    def out(s, e, prop, pin=''):
        assert MEL.connect_material_property(e, pin, prop), (e.get_name(), pin, prop)
    def koniec(s):
        MEL.layout_material_expressions(s.m); MEL.recompile_material(s.m); E.save_loaded_asset(s.m)

NOISE = '''struct F { float h(float2 p){ p=frac(p*float2(.1031,.1030)); p+=dot(p,p.yx+33.33); return frac((p.x+p.y)*p.x*7.13+p.y*3.7);}
 float n(float2 p){ float2 i=floor(p),f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x),f.y);} } q;
'''

# ---------- wspólne parametry pogody; ustawia je AKoronaPogoda ----------
SKAL = dict(Snieg=0, Krainy=0, Czas=0, Mokro=0, Kaluze=0, Deszcz=0, Wiatr=.25, FazaWiatru=0, FazaWiatruP=0, Gwiazdy=0, Blysk=0, Kwiaty=1)
WEKT = dict(Laka=(1, 1, 1, 1), Slady=(0, 0, 0, 0), KierunekWiatru=(.9, .42, 0, 0), Gracz=(0, 0, -100000, 0), GraczP=(0, 0, -100000, 0), KolorDeszczu=(.4, .45, .5, 0), PrzesuniecieDeszczu=(0, 0, 0, 0), PredkoscDeszczu=(100, 0, -880, 0), DomMin=(0, 0, -90000, 0), DomMax=(0, 0, -90000, 0))
def zbior():
    c = nowy('/Game/Pogoda/MPC_Pogoda', unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew)
    # tylko dopisujemy brakujące: materiały pamiętają parametry po numerze, więc istniejących nie wolno tworzyć od nowa
    for pole, dane, typ, na in (('scalar_parameters', SKAL, unreal.CollectionScalarParameter, float), ('vector_parameters', WEKT, unreal.CollectionVectorParameter, lambda v: unreal.LinearColor(*v))):
        l = list(c.get_editor_property(pole)); sa = {str(q.get_editor_property('parameter_name')) for q in l}
        for n, v in dane.items():
            if n in sa: continue
            q = typ(); q.set_editor_property('parameter_name', n); q.set_editor_property('default_value', na(v)); l.append(q)
        c.set_editor_property(pole, l)
    E.save_loaded_asset(c)
    return c
def pog(g, n):
    return g.n('CollectionParameter', -1500, collection=E.load_asset('/Game/Pogoda/MPC_Pogoda'), parameter_name=n)
def pogp(g, n):   # wartość z poprzedniej klatki: bez niej silnik źle liczy ruch liści i rozmazuje je na wietrze
    s = g.n('PreviousFrameSwitch', -1200); g.c(pog(g, n), s, 'Current Frame'); g.c(pog(g, n + 'P'), s, 'Previous Frame'); return s
def pien(g):   # punkt zaczepienia pojedynczej rośliny (nie całej grupy)
    z_ = g.n('Constant3Vector', -1700, constant=unreal.LinearColor(0, 0, 0, 0))
    t = g.n('TransformPosition', -1500, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    return g.c(z_, t)
# Ten sam poryw liczy AKoronaPogoda::Poryw, stąd zgodność szumu z ruchem trawy.
PORYW = '''float s=dot(O.xy,D.xy)*.01-F, c=dot(O.xy,float2(-D.y,D.x))*.01;
float g=saturate(.5+.28*sin(s*.11+1.7*sin(c*.045))+.22*sin(s*.047+c*.03)+.15*sin(s*.31+c*.12));
float k=saturate((W.z-O.z)/H); k*=k; float los=frac(sin(dot(floor(O.xy),float2(.1298,.7823)))*4375.5);
float mach=S*Wi*(.30+1.35*g)+S*.05*sin(T*1.7+los*6.3);
float3 v=float3(D.xy*mach*k,-.25*abs(mach)*k*mach/max(H,1));
'''
def wiatr(g, trzepot, dod='', ins2=()):
    wp = g.n('WorldPosition', -1500); w = g.n('ScalarParameter', -1000, parameter_name='Wiatr', default_value=6.0); hh = g.n('ScalarParameter', -1000, parameter_name='Wysokosc', default_value=50.0)
    ins = {'W': (wp, ''), 'O': (pien(g), ''), 'H': (hh, ''), 'S': (w, ''), 'T': (g.n('Time', -1500), ''), 'D': (pog(g, 'KierunekWiatru'), ''), 'F': (pogp(g, 'FazaWiatru'), ''), 'Wi': (pog(g, 'Wiatr'), '')}
    kod = PORYW
    if trzepot:
        ins['Tr'] = (g.n('ScalarParameter', -1000, parameter_name='Trzepot', default_value=1.5), ''); ins['U'] = (g.n('ScalarParameter', -1000, parameter_name='Ugina', default_value=0.0), ''); ins['G'] = (pogp(g, 'Gracz'), '')
        kod += '''v+=Tr*(.12+Wi)*(.4+g)*saturate(k*4)*float3(sin(T*5.3+dot(W.xyz,float3(.06,.03,.05))+los*6),sin(T*4.6+dot(W.xyz,float3(.03,.07,.04))),.6*sin(T*6.1+dot(W.xyz,float3(.05,.05,.02))));
float2 od=O.xy-G.xy; float r=length(od); float n=U*saturate(1-r/65)*saturate(1-abs(O.z-G.z)/80)*k; v.xy+=od/max(r,1)*n*34; v.z-=n*16;
'''
    ins.update(dict(ins2)); e = g.custom(kod + dod + 'return v;', ins, 'CMOT_FLOAT3'); g.out(e, MP.MP_WORLD_POSITION_OFFSET)

def grunt():
    for i in range(9):
        t = E.load_asset('/Game/Swiat/Grunt/nr_%d' % i)
        t.set_editor_property('srgb', False)
        t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
        E.save_loaded_asset(t)
    m = nowy('/Game/Swiat/Teren/M_Grunt'); g = G(m)
    uv = g.n('TextureCoordinate', -1500)
    vc = g.n('VertexColor', -1500)
    wp = g.n('WorldPosition', -1500)
    ins = {'W': (wp, ''), 'V': (vc, ''), 'Mo': (pog(g, 'Mokro'), ''), 'Ka': (pog(g, 'Kaluze'), ''), 'De': (pog(g, 'Deszcz'), ''), 'T': (pog(g, 'Czas'), ''), 'Gn': (g.n('VertexNormalWS', -1500), '')}
    for nm, i, tile in (('G', 0, 3.1), ('G2', 0, 11.7), ('D', 3, 3.3), ('L', 5, 2.6), ('R', 6, 5.0)):
        mul = g.n('Multiply', -1300, const_b=1.0 / tile); g.c(uv, mul, 'A')
        a = g.n('TextureSample', -1000, texture=E.load_asset('/Game/Swiat/Grunt/alb_%d' % i), sampler_type=ST.SAMPLERTYPE_COLOR); g.c(mul, a, 'UVs')
        ins['a' + nm] = (a, 'RGBA')
        if nm != 'G2':
            b = g.n('TextureSample', -1000, texture=E.load_asset('/Game/Swiat/Grunt/nr_%d' % i), sampler_type=ST.SAMPLERTYPE_MASKS); g.c(mul, b, 'UVs')
            ins['n' + nm] = (b, 'RGB')
    e = g.custom(NOISE + '''
float2 p=W.xy*.01; float m1=q.n(p*.09), m2=q.n(p*.55), m3=q.n(p*2.3);
float3 gr=lerp(aG.rgb,aG2.rgb,.45); float gl=dot(gr,float3(.3,.59,.11));
gr=lerp(gl.xxx,gr,.75)*lerp(float3(.40,.50,.20),float3(.62,.62,.30),saturate(m1*.7+m2*.5-.1));
float3 di=aD.rgb*lerp(float3(.80,.72,.60),float3(1.25,1.1,.92),m2);
float3 li=aL.rgb*lerp(.75,1.2,m2);
float3 ro=aR.rgb*float3(.85,.85,.85);
float wd=saturate((V.r*1.5-.25+(aD.a-aG.a)*.9+(m3-.5)*.35)*3.2);
float wl=saturate((V.g*1.3-.2+(aL.a-aG.a)*.6)*3)*(1-wd);
float wr=saturate((V.b*1.7-.75+(aR.a-aG.a)*.5)*3);
float3 c=lerp(lerp(lerp(gr,li,wl),di,wd),ro,wr);
float3 n=lerp(lerp(lerp(nG,nL,wl),nD,wd),nR,wr);
float2 xy=(n.xy*2-1)*float2(1,-1); Nn=normalize(float3(xy,1));
float wet=wd*saturate((.44-aD.a)*4)*saturate(m2*1.6-.35);
float plask=saturate((Gn.z-.93)*16);
float kal=saturate((Ka*.55-.42+(m2-.5)*.95+(.45-aD.a)*.8)*4)*plask*wd*saturate(Ka*5);
kal=max(kal,saturate((Ka*.5+m1*.55+m2*.6-1.28)*6)*plask*(1-wl)*saturate(Ka*5)*.9);
float moc=saturate(max(wet,Mo*.9)); c*=lerp(1,lerp(.74,.60,wd),moc); c=lerp(c,c*.55,kal);
Rr=lerp(lerp(clamp(lerp(.82,n.z,.35),.55,.95),.42,moc*lerp(.45,1,wd)),.07,kal);
float2 rip=0; for(int j=0;j<3;j++){ float2 u=W.xy*(.042+.011*j)+j*7.7, ci=floor(u); float h=q.h(ci+j*3.1); float a=frac(T*(1.1+.2*j)+h);
 float2 v=frac(u)-.5-(float2(q.h(ci+5.3),q.h(ci+9.1))-.5)*.4; float r=length(v); rip+=v/max(r,.001)*sin((r-a*.45)*42)*saturate(1-abs(r-a*.45)*14)*(1-a)*step(h,De*1.2+.05); }
Nn=normalize(lerp(Nn,float3(rip*.30*saturate(De*4),1),kal)); Ao=lerp(1,saturate(.55+lerp(aG.a,aD.a,wd)),.6);
return c;''', ins, 'CMOT_FLOAT3', (('Nn', 'CMOT_FLOAT3'), ('Rr', 'CMOT_FLOAT1'), ('Ao', 'CMOT_FLOAT1')))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_NORMAL, 'Nn'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(e, MP.MP_AMBIENT_OCCLUSION, 'Ao')
    sp = g.n('Constant', -300, r=.25); g.out(sp, MP.MP_SPECULAR)
    g.koniec(); return m

def par_tex(g, name, tex, st):
    return g.n('TextureSampleParameter2D', -1000, parameter_name=name, texture=E.load_asset(tex), sampler_type=st)

BIALA, PLASKA = '/Engine/EngineResources/WhiteSquareTexture', '/Engine/EngineMaterials/DefaultNormal'

def klocek(sciezka='/Game/Budynki/M_Klocek', drzewo=False):
    m = nowy(sciezka); m.set_editor_property('two_sided', True); g = G(m)
    uv = g.n('TextureCoordinate', -1500); op = g.n('ObjectPositionWS', -1500); wp = g.n('WorldPosition', -1500)
    los = g.n('ScalarParameter', -1500, parameter_name='Losowe', default_value=0.0)
    off = g.custom('float3 p=floor(P*.04+.5); return U+L*frac(float2(dot(p,float3(.137,.271,.419)),dot(p,float3(.353,.117,.239))));', {'U': (uv, ''), 'P': (op, ''), 'L': (los, '')}, 'CMOT_FLOAT2')
    a = par_tex(g, 'Kolor', BIALA, ST.SAMPLERTYPE_COLOR); n = par_tex(g, 'Normalna', PLASKA, ST.SAMPLERTYPE_NORMAL)
    g.c(off, a, 'UVs'); g.c(off, n, 'UVs')
    b = g.n('VectorParameter', -1000, parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1))
    e = g.custom(NOISE + '''
float m=q.n(W.xy*.017+W.z*.013), m2=q.n(float2(W.x+W.y,W.z)*.06);
float3 c=A*B*(.84+.3*m);
float dol=saturate(1-(W.z-10)/75)*(.35+.65*m2); c=lerp(c,c*float3(.55,.47,.38),dol*.65);
float l=dot(A,float3(.3,.59,.11)); Rr=clamp(.93-.25*l+.1*(m2-.5),.55,.98); c*=V.rgb;
float gora=saturate(Gn.z*1.3+.15), mk=Mo*lerp(.45,1,gora)*lerp(.75,1.1,m2); c*=lerp(1,.58,mk); Rr=lerp(Rr,.34,mk*lerp(.5,.9,gora)); return c;''',
        {'A': (a, 'RGB'), 'B': (b, ''), 'W': (wp, ''), 'V': (g.n('VertexColor', -1500), ''), 'Mo': (pog(g, 'Mokro'), ''), 'Gn': (g.n('VertexNormalWS', -1500), '')}, 'CMOT_FLOAT3', (('Rr', 'CMOT_FLOAT1'),))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(n, MP.MP_NORMAL, 'RGB')
    sp = g.n('Constant', -300, r=.3); g.out(sp, MP.MP_SPECULAR)
    if drzewo: wiatr(g, False)
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)
    g.koniec(); return m

def roslina():
    m = nowy('/Game/Swiat/Rosliny/M_Roslina'); g = G(m)
    m.set_editor_property('two_sided', True); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE); m.set_editor_property('opacity_mask_clip_value', .38)
    a = par_tex(g, 'Kolor', BIALA, ST.SAMPLERTYPE_COLOR); n = par_tex(g, 'Normalna', PLASKA, ST.SAMPLERTYPE_NORMAL)
    b = g.n('VectorParameter', -1000, parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1))
    op = pien(g); rnd = g.n('PerInstanceRandom', -1500); mo = pog(g, 'Mokro')
    e = g.custom(NOISE + '''
float m=q.n(O.xy*.0011), l=dot(A,float3(.3,.59,.11));
float3 c=lerp(l.xxx,A,.85)*B*lerp(.72,1.25,R)*lerp(float3(.9,1,.85),float3(1.18,1.04,.8),m); c*=lerp(1,.72,Mo); Ss=c*float3(.75,.85,.35)*lerp(1,.8,Mo); Rr=lerp(.72,.42,Mo); Sp=lerp(.22,.30,Mo); return c;''',
        {'A': (a, 'RGB'), 'B': (b, ''), 'O': (op, ''), 'R': (rnd, ''), 'Mo': (mo, '')}, 'CMOT_FLOAT3', (('Ss', 'CMOT_FLOAT3'), ('Rr', 'CMOT_FLOAT1'), ('Sp', 'CMOT_FLOAT1')))
    wiatr(g, True)
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_SUBSURFACE_COLOR, 'Ss'); g.out(a, MP.MP_OPACITY_MASK, 'A'); g.out(e, MP.MP_ROUGHNESS, 'Rr')
    # źdźbła dostają światło jak łąka pod nimi (normalna ku górze), inaczej w cieniu robią się czarne; znak wyrównuje odwracanie tyłów przez silnik
    m.set_editor_property('tangent_space_normal', False); up = g.n('ScalarParameter', -1000, parameter_name='KuGorze', default_value=.35)
    no = g.custom('float3 w=normalize(mul(N,Parameters.TangentToWorld)); w*=Parameters.TwoSidedSign; w.z=lerp(w.z,abs(w.z),K); return normalize(lerp(w,float3(0,0,1),K))*Parameters.TwoSidedSign;', {'N': (n, 'RGB'), 'K': (up, '')}, 'CMOT_FLOAT3')
    g.out(no, MP.MP_NORMAL)
    g.out(e, MP.MP_SPECULAR, 'Sp')
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)
    g.koniec(); return m

def mi(path, parent, tex=(), barwa=None, skal=()):
    i = nowy(path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew)
    MEL.set_material_instance_parent(i, parent)
    for k, t in dict(tex).items():
        if t: MEL.set_material_instance_texture_parameter_value(i, k, t)
    if barwa: MEL.set_material_instance_vector_parameter_value(i, 'Barwa', unreal.LinearColor(*barwa, 1))
    for k, x in dict(skal).items(): MEL.set_material_instance_scalar_parameter_value(i, k, x)
    MEL.update_material_instance(i); E.save_loaded_asset(i); return i

# ---------- pogoda ----------
def swiecacy(sciezka, mieszanie):
    m = nowy(sciezka); g = G(m); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('blend_mode', mieszanie); m.set_editor_property('two_sided', True); return m, g
def deszcz():
    m, g = swiecacy('/Game/Pogoda/M_Deszcz', unreal.BlendMode.BLEND_TRANSLUCENT)
    uv, wp, ob, kam = (g.n(n, -1500) for n in ('TextureCoordinate', 'WorldPosition', 'ActorPositionWS', 'CameraPositionWS'))
    sk = g.n('ScalarParameter', -1000, parameter_name='Skala', default_value=1.0); kr = g.n('ScalarParameter', -1000, parameter_name='Krycie', default_value=.34)
    e = g.custom('''float3 L=W-Ob; float3 c=L-float3((U.x-.5)*2,0,(U.y-.5)*50); float3 B=float3(2400,2400,1400)*K;
float h=frac(sin(dot(floor(c*.5+.5),float3(12.99,78.23,37.72)))*4375.85); if(h>De*1.05) return Ob+float3(0,0,-90000)-W;
float3 p=C+(frac((c*K+Off.xyz-C)/B)-.5)*B; float3 d=normalize(V.xyz); float3 r=normalize(cross(d,p-C)); float dl=(15+17*h)*K;
if(all(p>D0.xyz)&&all(p<D1.xyz)) return Ob+float3(0,0,-90000)-W;
// kropla cieńsza od piksela znika, więc nigdy nie schodzi poniżej dwóch pikseli, a brzegi ma miękkie; węższa rozpadała się na kropki
float px=length(p-C)*2/(ResolvedView.ViewToClip[1][1]*ResolvedView.ViewSizeAndInvSize.y);
return p+r*(U.x-.5)*max(.24*K,2.2*px)+d*(U.y-.5)*dl-W;''', {'W': (wp, ''), 'Ob': (ob, ''), 'C': (kam, ''), 'U': (uv, ''), 'K': (sk, ''), 'De': (pog(g, 'Deszcz'), ''), 'Off': (pog(g, 'PrzesuniecieDeszczu'), ''), 'V': (pog(g, 'PredkoscDeszczu'), ''), 'D0': (pog(g, 'DomMin'), ''), 'D1': (pog(g, 'DomMax'), '')}, 'CMOT_FLOAT3')
    g.out(e, MP.MP_WORLD_POSITION_OFFSET); k = pog(g, 'KolorDeszczu'); g.out(k, MP.MP_EMISSIVE_COLOR)
    a = g.custom('float x=1-abs(U.x*2-1), y=1-abs(U.y*2-1); float od=length(W-C); return O*step(Pd,Sd)*smoothstep(0,1,x)*smoothstep(0,.6,y)*saturate((od-70)/160)*saturate(1.25-od/(1150*K));', {'U': (uv, ''), 'O': (kr, ''), 'W': (wp, ''), 'C': (kam, ''), 'K': (sk, ''), 'Sd': (g.n('SceneDepth', -1500), ''), 'Pd': (g.n('PixelDepth', -1500), '')}, 'CMOT_FLOAT1')      # po wygładzaniu obrazu silnik nie sprawdza głębi, więc krople za ścianą chowa materiał
    m.set_editor_property('translucency_pass', unreal.MaterialTranslucencyPass.MTP_AFTER_MOTION_BLUR)      # po wygładzaniu obrazu, które rozmywało krople
    g.out(a, MP.MP_OPACITY); g.koniec()
    mi('/Game/Pogoda/MI_DeszczTuz', m, skal={'Skala': .5, 'Krycie': .34}); mi('/Game/Pogoda/MI_DeszczTlo', m, skal={'Skala': 4.0, 'Krycie': .26})
    mi('/Game/Pogoda/MI_DeszczBlisko', m, skal={'Skala': 1.0, 'Krycie': .55}); mi('/Game/Pogoda/MI_DeszczDaleko', m, skal={'Skala': 2.0, 'Krycie': .42})
def rozprysk():
    m, g = swiecacy('/Game/Pogoda/M_Rozprysk', unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = g.n('TextureCoordinate', -1500); vc = g.n('VertexColor', -1500); cd = g.n('PerInstanceCustomData', -1500, data_index=0, const_default_value=-100.0)
    a = g.custom('''float a=(T-Ur)/.30; if(a<0||a>1) return 0; float2 p=U-.5; float r=length(p);
if(V.r>.5) return .50*(1-a)*smoothstep(.09,0,abs(r-(.08+.38*a)));
float s=0; for(int i=0;i<5;i++){ float x=(i-2)*(.06+.17*a), h=(.95-.13*abs(i-2)-.1*(i%2))*4*a*(1-a)*.8; s=max(s,smoothstep(.055,.015,length(float2(p.x-x,(1-U.y)-h)))); } return .75*s*(1-a);''',
        {'U': (uv, ''), 'V': (vc, ''), 'T': (pog(g, 'Czas'), ''), 'Ur': (cd, '')}, 'CMOT_FLOAT1')
    g.out(a, MP.MP_OPACITY); k = pog(g, 'KolorDeszczu'); g.out(k, MP.MP_EMISSIVE_COLOR)
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE); g.koniec()
def piorun():
    m, g = swiecacy('/Game/Pogoda/M_Piorun', unreal.BlendMode.BLEND_ADDITIVE); uv = g.n('TextureCoordinate', -1500)
    e = g.custom('float x=1-abs(U.x*2-1); return (float3(.55,.62,1)*pow(x,2.)*18+smoothstep(.55,.9,x)*160)*B*smoothstep(1,.72,U.y);', {'U': (uv, ''), 'B': (pog(g, 'Blysk'), '')}, 'CMOT_FLOAT3')
    g.out(e, MP.MP_EMISSIVE_COLOR); g.koniec()
    for i in range(3):
        sm = E.load_asset('/Game/Pogoda/Piorun_%d/StaticMeshes/Piorun_%d' % (i, i)); sm.set_material(0, m); E.save_loaded_asset(sm)
def niebo():
    m, g = swiecacy('/Game/Pogoda/M_Niebo', unreal.BlendMode.BLEND_OPAQUE); m.set_editor_property('is_sky', True)
    a = g.n('SkyAtmosphereViewLuminance', -1000); s0 = g.n('SkyAtmosphereLightDiskLuminance', -1000, light_index=0); s1 = g.n('SkyAtmosphereLightDiskLuminance', -1000, light_index=1); kam = g.n('CameraVectorWS', -1500)
    e = g.custom('''float3 d=-V; float3 st=0; for(int j=0;j<2;j++){ float3 p=d*(110+75*j)+j*17.3, i=floor(p); float3 h=frac(sin(float3(dot(i,float3(127.1,311.7,74.7)),dot(i,float3(269.5,183.3,246.1)),dot(i,float3(113.5,271.9,124.6))))*43758.55);
 float r=length(frac(p)-.5-(h-.5)*.5); st+=step(.90,h.x)*pow(saturate((h.x-.90)*10),2)*smoothstep(.20,.03,r)*lerp(float3(1,.82,.65),float3(.7,.82,1),h.y)*(.75+.25*sin(T*(2+4*h.z)+h.y*40)); }
return A+S0+S1+st*Gw*1.6*saturate(d.z*3.5);''', {'V': (kam, ''), 'A': (a, ''), 'S0': (s0, ''), 'S1': (s1, ''), 'Gw': (pog(g, 'Gwiazdy'), ''), 'T': (g.n('Time', -1500), '')}, 'CMOT_FLOAT3')
    g.out(e, MP.MP_EMISSIVE_COLOR); g.koniec()

# ---------- postać ----------
def postac(sciezka, dwustronny=False, wlosy=False):
    m = nowy(sciezka); g = G(m); m.set_editor_property('two_sided', dwustronny or wlosy)
    if wlosy: m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('opacity_mask_clip_value', .4)
    a = par_tex(g, 'Kolor', BIALA, ST.SAMPLERTYPE_COLOR); n = par_tex(g, 'Normalna', PLASKA, ST.SAMPLERTYPE_NORMAL); b = g.n('VectorParameter', -1000, parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1))
    r = g.n('ScalarParameter', -1000, parameter_name='Szorstkosc', default_value=.85); me = g.n('ScalarParameter', -1000, parameter_name='Metal', default_value=0.0)
    e = g.custom('Rr=lerp(R,R*.55,Mo*.8); return A*B*lerp(1,.75,Mo);', {'A': (a, 'RGB'), 'B': (b, ''), 'R': (r, ''), 'Mo': (pog(g, 'Mokro'), '')}, 'CMOT_FLOAT3', (('Rr', 'CMOT_FLOAT1'),))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(me, MP.MP_METALLIC); g.out(n, MP.MP_NORMAL, 'RGB')
    if wlosy: g.out(a, MP.MP_OPACITY_MASK, 'A')
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH); g.koniec(); return m

# ---------- budowanie i mapa próbna ----------
def uzycie(m):
    for u in (unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, unreal.MaterialUsage.MATUSAGE_NANITE): MEL.set_material_usage(m, u)
def puste():      # niewidoczny materiał: puste okno, ukryta połowa drzwi
    m = nowy('/Game/Budynki/M_Puste'); g = G(m); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); g.out(g.n('Constant', -300, r=0.0), MP.MP_OPACITY_MASK); uzycie(m); g.koniec(); return m
def duch():
    m, g = swiecacy('/Game/Budynki/M_Duch', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided', False)
    b = g.n('VectorParameter', -1000, parameter_name='Barwa', default_value=unreal.LinearColor(.2, .9, .35, 1)); f = g.n('Fresnel', -1000)
    e = g.custom('return B.rgb*(.35+1.3*F)*View.OneOverPreExposure*0.18;', {'B': (b, ''), 'F': (f, '')}, 'CMOT_FLOAT3'); g.out(e, MP.MP_EMISSIVE_COLOR)
    g.out(g.custom('return .38+.5*F;', {'F': (f, '')}, 'CMOT_FLOAT1'), MP.MP_OPACITY); uzycie(m); g.koniec()
def siatka_metrowa():
    m = nowy('/Game/Swiat/M_Siatka'); g = G(m); wp = g.n('WorldPosition', -1500)
    e = g.custom('''float2 p=W.xy*.01; float2 w=max(fwidth(p),.0005);
float2 a=abs(frac(p-.5)-.5)/w, b=abs(frac(p*.1-.5)-.5)/(w*.1); float f=saturate(1.2-max(w.x,w.y)*3);
float cie=1-saturate(min(a.x,a.y)-.6), gr=1-saturate(min(b.x,b.y)-1.6);
float3 c=lerp(.085,.11,fmod(abs(floor(p.x*.1)+floor(p.y*.1)),2)); c=lerp(c,.20,cie*f*.7); c=lerp(c,float3(.30,.21,.08),gr*saturate(1.3-max(w.x,w.y)*.6)); Rr=lerp(.85,.25,Mo); return c*lerp(1,.6,Mo);''', {'W': (wp, ''), 'Mo': (pog(g, 'Mokro'), '')}, 'CMOT_FLOAT3', (('Rr', 'CMOT_FLOAT1'),))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.koniec()
