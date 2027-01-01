"""Klocki bez szwów: materiały liczone w świecie, dach zachowujący gęstość tekstury po przycięciu i siatki naroży dachu.

bash Tools/pomoc/skrypt.sh szwy szwy -EnablePlugins=GeometryScripting
Starych materiałów M_Klocek i MI_dom_* nie rusza, więc gładkie domy zostają takie, jakie były.
"""
import unreal
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/ue_materialy.py', encoding='utf-8').read(), globals())
KL = '/Game/Budynki/Klocki/klocki/StaticMeshes/'; MA = '/Game/Budynki/Materialy/'
BARWA_KLOCKA = '''
float m=q.n(W.xy*.017+W.z*.013), m2=q.n(float2(W.x+W.y,W.z)*.06);
float3 c=A*B.rgb*(.84+.3*m);
float dol=saturate(1-(W.z-10)/75)*(.35+.65*m2); c=lerp(c,c*float3(.55,.47,.38),dol*.65);
float l=dot(A,float3(.3,.59,.11)); Rr=clamp(.93-.25*l+.1*(m2-.5),.55,.98); c*=V.rgb;
float gora=saturate(Gn.z*1.3+.15), mk=Mo*lerp(.45,1,gora)*lerp(.75,1.1,m2); c*=lerp(1,.58,mk); Rr=lerp(Rr,.34,mk*lerp(.5,.9,gora)); return c;'''
def os_klocka(g):      # kierunek długości klocka w świecie
    x = g.n('Constant3Vector', -1700, constant=unreal.LinearColor(1, 0, 0, 0))
    return g.c(x, g.n('Transform', -1500, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD))
def koncz(g, m):
    g.out(g.n('Constant', -300, r=.3), MP.MP_SPECULAR); uzycie(m); g.koniec(); return m

def szew():
    """Rzut z trzech stron w układzie świata. Os: 0 mur i tynk, 1 włókna wzdłuż klocka, 2 włókna w pionie. V tekstury idzie wzdłuż włókien."""
    m = nowy('/Game/Budynki/M_KlocekSzew'); g = G(m); m.set_editor_property('two_sided', True); m.set_editor_property('tangent_space_normal', False)
    te = lambda n, t, s: g.n('TextureObjectParameter', -1000, parameter_name=n, texture=E.load_asset(t), sampler_type=s)
    p = lambda n, d: g.n('ScalarParameter', -1000, parameter_name=n, default_value=d)
    e = g.custom(NOISE + '''
float3 n=normalize(Gn), w=pow(abs(n),8); w/=dot(w,float3(1,1,1));
float r=InterleavedGradientNoise(Parameters.SvPosition.xy,View.StateFrameIndexMod8);
int k=r<w.x?0:(r<w.x+w.y?1:2);
float3 X=float3(1,0,0),Y=float3(0,1,0),Z=float3(0,0,-1);
float3 T=k==0?Y:X, U=k==2?Y:Z;
bool wzdlX=abs(normalize(Ax).x)>.5;
int gr=Os<.5?3:(Os>1.5?2:(wzdlX?0:1));
if(gr!=3&&gr!=k){ U=gr==0?X:(gr==1?Y:Z); int o=3-gr-k; T=o==0?X:(o==1?Y:Z); }
float3 P=W*(Ge*.01), px=ddx(P), py=ddy(P);
float2 uv=float2(dot(P,T),dot(P,U))+k*float2(.37,.21), dx=float2(dot(px,T),dot(px,U)), dy=float2(dot(py,T),dot(py,U));
float3 A=Texture2DSampleGrad(Tk,TkSampler,uv,dx,dy).rgb;
float3 t=UnpackNormalMap(Texture2DSampleGrad(Tn,TnSampler,uv,dx,dy)).xyz;
Nw=normalize(T*t.x+U*t.y+n*max(t.z,.2));''' + BARWA_KLOCKA,
        {'Tk': (te('Kolor', BIALA, ST.SAMPLERTYPE_COLOR), ''), 'Tn': (te('Normalna', PLASKA, ST.SAMPLERTYPE_NORMAL), ''), 'B': (g.n('VectorParameter', -1000, parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1)), ''),
         'W': (g.n('WorldPosition', -1500), ''), 'V': (g.n('VertexColor', -1500), ''), 'Mo': (pog(g, 'Mokro'), ''), 'Gn': (g.n('VertexNormalWS', -1500), ''), 'Ax': (os_klocka(g), ''), 'Os': (p('Os', 0.0), ''), 'Ge': (p('Gestosc', .62), '')},
        'CMOT_FLOAT3', (('Rr', 'CMOT_FLOAT1'), ('Nw', 'CMOT_FLOAT3')))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(e, MP.MP_NORMAL, 'Nw'); return koncz(g, m)

def dach():
    """Pokrycie: układ gontów i dachówek z siatki zostaje, a po przycięciu klocka gęstość wzdłuż okapu się nie zmienia."""
    m = nowy('/Game/Budynki/M_KlocekDach'); g = G(m); m.set_editor_property('two_sided', True)
    uv = g.custom('return U*float2(length(Ax),1);', {'U': (g.n('TextureCoordinate', -1500), ''), 'Ax': (os_klocka(g), '')}, 'CMOT_FLOAT2')
    a = par_tex(g, 'Kolor', BIALA, ST.SAMPLERTYPE_COLOR); n = par_tex(g, 'Normalna', PLASKA, ST.SAMPLERTYPE_NORMAL); g.c(uv, a, 'UVs'); g.c(uv, n, 'UVs')
    e = g.custom(NOISE + BARWA_KLOCKA, {'A': (a, 'RGB'), 'B': (g.n('VectorParameter', -1000, parameter_name='Barwa', default_value=unreal.LinearColor(1, 1, 1, 1)), ''), 'W': (g.n('WorldPosition', -1500), ''), 'V': (g.n('VertexColor', -1500), ''), 'Mo': (pog(g, 'Mokro'), ''), 'Gn': (g.n('VertexNormalWS', -1500), '')}, 'CMOT_FLOAT3', (('Rr', 'CMOT_FLOAT1'),))
    g.out(e, MP.MP_BASE_COLOR, 'return'); g.out(e, MP.MP_ROUGHNESS, 'Rr'); g.out(n, MP.MP_NORMAL, 'RGB'); return koncz(g, m)

def naroza(z=KL, do=KL, maty=range(3)):
    """Naroże i kosz: dwie połacie przycięte wzdłuż przekątnej. Opadają na +Y i +X."""
    A_, T_, B_, D_ = unreal.GeometryScript_AssetUtils, unreal.GeometryScript_MeshTransforms, unreal.GeometryScript_MeshBooleans, unreal.GeometryScript_MeshEdits
    V = unreal.Vector; ok = []
    def wczytaj(n):
        d = unreal.DynamicMesh(); A_.copy_mesh_from_static_mesh(E.load_asset(z + n), d, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD()); return d
    def tnij(d, nx, ny):      # znika strona, w którą patrzy (nx, ny)
        o = unreal.GeometryScriptMeshPlaneCutOptions(); o.set_editor_property('fill_holes', False)
        B_.apply_mesh_plane_cut(d, unreal.Transform(V(0, 0, 0), unreal.MathLibrary.make_rot_from_z(V(nx, ny, 0)), V(1, 1, 1)), o)
    for mat in maty:
        for cel, zrodlo, kosz in (('roofhip', 'roof_%d_0', False), ('roofvalley', 'roof_%d_0', True), ('okaphip', 'okap_%d', False)):
            zr = zrodlo % mat; pol = []
            if not E.does_asset_exist(z + zr): continue
            for druga in (False, True):
                d = wczytaj(zr); lic = d.get_triangle_count()
                if not kosz: D_.append_mesh(d, wczytaj(zr), unreal.Transform(V(-100 if druga else 100, 0, 0)))      # okap dochodzi do przekątnej
                if druga: T_.rotate_mesh(d, unreal.Rotator(roll=0, pitch=0, yaw=-90))
                s = -1 if druga else 1
                if kosz: s = -s
                tnij(d, s, -s); pol.append(d)
            D_.append_mesh(pol[0], pol[1], unreal.Transform())
            n = '%s_%d' % (cel, mat)
            if not E.does_asset_exist(do + n): E.duplicate_asset(z + zr, do + n)
            sm = E.load_asset(do + n); o = unreal.GeometryScriptCopyMeshToAssetOptions(); o.set_editor_property('enable_recompute_normals', False); o.set_editor_property('enable_recompute_tangents', True)
            A_.copy_mesh_to_static_mesh(pol[0], sm, o, unreal.GeometryScriptMeshWriteLOD()); E.save_loaded_asset(sm)
            b = sm.get_bounding_box(); ok.append((n, lic, pol[0].get_triangle_count(), [round(x) for x in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)]))
    return ok

def plot():
    """Słupek i żerdź płotu w prawdziwym rozmiarze, żeby dało się je podmienić bez ruszania słupów i belek."""
    A_, T_ = unreal.GeometryScript_AssetUtils, unreal.GeometryScript_MeshTransforms
    for mat in range(2):
        for n, zr, sk in (('fence_post_%d' % mat, 'post_%d_1' % mat, (.26, .26, .55)), ('fence_rail_%d' % mat, 'beam_short_%d_1' % mat, (1, .13, .22))):
            d = unreal.DynamicMesh(); A_.copy_mesh_from_static_mesh(E.load_asset(KL + zr), d, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
            T_.scale_mesh(d, unreal.Vector(*sk), unreal.Vector(0, 0, 0))
            if not E.does_asset_exist(KL + n): E.duplicate_asset(KL + zr, KL + n)
            sm = E.load_asset(KL + n); A_.copy_mesh_to_static_mesh(d, sm, unreal.GeometryScriptCopyMeshToAssetOptions(), unreal.GeometryScriptMeshWriteLOD()); E.save_loaded_asset(sm)
            b = sm.get_bounding_box(); print('KROK plot', n, [round(x) for x in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)])
MUR = {'tynk': .62, 'ciosana': .9, 'podmurowka': .62, 'skala': .71, 'ziemia': .62, 'glina': 1.39}
def podepnij(sz, da):
    zrobione = {}; ile = {}
    def odmiana(stary, rodzaj, **skal):      # te same tekstury i barwa, nowy sposób rzutowania
        n = stary.get_name().split('__')[0] + '__' + rodzaj
        if n not in zrobione:
            t = {k: MEL.get_material_instance_texture_parameter_value(stary, k) for k in ('Kolor', 'Normalna')}; b = MEL.get_material_instance_vector_parameter_value(stary, 'Barwa')
            zrobione[n] = mi(MA + n, da if rodzaj == 'dach' else sz, t, (b.r, b.g, b.b), skal)
        return zrobione[n]
    for a in E.list_assets(KL, True, False):
        sm = E.load_asset(str(a)); r = sm.get_name(); rodz = r.split('_')[0]; zm = 0
        for i, s in enumerate(sm.static_materials):
            m = s.material_interface; k = m.get_name() if m else ''
            if not k.startswith('MI_skan_'): continue
            co = k[8:].split('__')[0]; nowy_ = None
            if co in MUR: nowy_ = odmiana(m, 'mur', Os=0.0, Gestosc=MUR[co])
            elif rodz in ('beam', 'plank') and co in ('belka', 'drewno', 'deski'): nowy_ = odmiana(m, 'wzdluz', Os=1.0, Gestosc=.9)
            elif rodz == 'post' or (rodz in ('infill', 'cube', 'brace', 'bok', 'bokl') and co == 'deski'): nowy_ = odmiana(m, 'pion', Os=2.0, Gestosc=.9)
            elif rodz in ('roof', 'ridge', 'okap', 'roofhip', 'roofvalley', 'okaphip'): nowy_ = odmiana(m, 'dach')
            if nowy_ and nowy_ != m: sm.set_material(i, nowy_); zm += 1; ile[nowy_.get_name()] = ile.get(nowy_.get_name(), 0) + 1
        if zm: E.save_loaded_asset(sm)
    return ile
if globals().get('BUDUJ', True):
    for x in naroza(): print('KROK naroze', x)
    print('KROK podpiete', podepnij(szew(), dach()))
    plot()
