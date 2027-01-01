"""Uruchamiany w edytorze Unreala: pogoda, teren, rośliny i chata na mapie /Game/Mapy/Osada. Dane robi scena_dane.py (wynik do KORONA/Saved/Scena)."""
import json, unreal
E = unreal.EditorAssetLibrary
EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
SDS = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
MAPA = '/Game/Mapy/Osada'
V, R = unreal.Vector, unreal.Rotator
D = json.load(open('G:/KORONAIPOPIOLUE5/KORONA/Saved/Scena/scena.json', encoding='utf-8'))

def ustaw(o, **kw):
    for k, v in kw.items(): o.set_editor_property(k, v)
def aktor(cls, nazwa, folder, loc=V(0, 0, 0), rot=R(0, 0, 0)):
    a = EAS.spawn_actor_from_class(cls, loc, rot); a.set_actor_label(nazwa); a.set_folder_path(folder); return a
def komp(a, cls, nazwa):
    h = SDS.k2_gather_subobject_data_for_instance(a)[0]
    p = unreal.AddNewSubobjectParams(parent_handle=h, new_class=cls, blueprint_context=None)
    nh, err = SDS.add_new_subobject(p)
    c = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(SDS.k2_find_subobject_data_from_handle(nh))
    assert c, str(err)
    return c
def T(t, s=1.0): return unreal.Transform(V(t[0], t[1], t[2]), R(0, 0, t[3]), V(s, s, s))
def siatka(plik, nazwa): return E.load_asset('/Game/Swiat/Rosliny/%s/%s/StaticMeshes/%s' % (plik, plik, nazwa))

def swiatlo():
    s = aktor(unreal.DirectionalLight, 'Slonce', 'Pogoda', V(0, 0, 3000), R(0, -36, -118))
    c = s.light_component; c.set_mobility(unreal.ComponentMobility.MOVABLE)
    ustaw(c, intensity=6.5, use_temperature=True, temperature=5700.0, atmosphere_sun_light=True, light_source_angle=.8,
          cast_cloud_shadows=True, cloud_shadow_strength=.6, volumetric_scattering_intensity=1.3)
    aktor(unreal.SkyAtmosphere, 'Niebo', 'Pogoda')
    k = aktor(unreal.SkyLight, 'SwiatloNieba', 'Pogoda', V(0, 0, 2000)).light_component
    k.set_mobility(unreal.ComponentMobility.MOVABLE); ustaw(k, real_time_capture=True, intensity=2.8)
    ch = aktor(unreal.VolumetricCloud, 'Chmury', 'Pogoda')
    cc = ch.get_component_by_class(unreal.VolumetricCloudComponent)
    mat = E.load_asset('/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst')
    if mat: ustaw(cc, material=mat)
    f = aktor(unreal.ExponentialHeightFog, 'Mgla', 'Pogoda', V(0, 0, -100)).get_component_by_class(unreal.ExponentialHeightFogComponent)
    ustaw(f, fog_density=.012, fog_height_falloff=.08, enable_volumetric_fog=True, volumetric_fog_scattering_distribution=.55,
          volumetric_fog_extinction_scale=1.0, volumetric_fog_distance=9000.0, start_distance=1500.0, fog_max_opacity=.75, sky_atmosphere_ambient_contribution_color_scale=unreal.LinearColor(.6, .65, .7, 1))
    p = aktor(unreal.PostProcessVolume, 'Obraz', 'Pogoda'); p.set_editor_property('unbound', True)
    q = p.get_editor_property('settings')
    for n, v in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_HISTOGRAM, auto_exposure_bias=.8, auto_exposure_min_brightness=.3, auto_exposure_max_brightness=.3,
                     film_toe=.38, film_slope=.86, local_exposure_shadow_contrast_scale=.65,
                     bloom_intensity=.45, vignette_intensity=.3, film_grain_intensity=0.0, color_saturation=unreal.Vector4(1.03, 1.03, 1.03, 1),
                     ambient_occlusion_intensity=.6, motion_blur_amount=.2, lens_flare_intensity=0.0).items():
        q.set_editor_property('override_' + n, True); q.set_editor_property(n, v)
    p.set_editor_property('settings', q)

def teren():
    a = aktor(unreal.StaticMeshActor, 'Teren', 'Mapa'); c = a.static_mesh_component
    c.set_static_mesh(E.load_asset('/Game/Swiat/Teren/Teren/StaticMeshes/Teren'))
    c.set_collision_profile_name('BlockAll')

def rosliny(co):
    ile = 0
    for rodzaj, lista in D['flora'].items():
        if (rodzaj.startswith('drzewo')) != (co == 'drzewa'): continue
        if rodzaj.startswith('drzewo'): sm = [siatka(rodzaj, rodzaj[7:] + '_LOD0')]
        else: sm = {'trawa': [siatka('grass_medium_01', 'grass_medium_01_%d' % i) for i in (3, 4, 5)], 'paproc': [siatka('fern_02', 'fern_02_%d' % i) for i in range(4)],
                    'kamien': [siatka('rock_07', 'rock_07')], 'kwiat': [siatka('dandelion_01', 'dandelion_01_%d' % i) for i in range(5)]}[rodzaj]
        a = aktor(unreal.Actor, rodzaj, 'Mapa/Rosliny')
        for i, m in enumerate(sm):
            assert m, rodzaj
            nan = m.get_editor_property('nanite_settings').enabled
            c = komp(a, unreal.InstancedStaticMeshComponent if nan else unreal.HierarchicalInstancedStaticMeshComponent, '%s_%d' % (rodzaj, i))
            c.set_static_mesh(m); c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            if rodzaj in ('trawa', 'kwiat'):
                c.set_cull_distances(3500, 6500); c.set_cast_shadow(False)
            c.add_instances([T(t[:4], t[4]) for t in lista[i::len(sm)]], False); ile += c.get_instance_count()
    return ile

def chata():
    a = aktor(unreal.Actor, 'Chata', 'Budynki'); grupy = {}
    for n, t in D['chata']: grupy.setdefault(n, []).append(T(t))
    for n, l in sorted(grupy.items()):
        m = E.load_asset('/Game/Budynki/Klocki/klocki/StaticMeshes/' + n); assert m, n
        c = komp(a, unreal.InstancedStaticMeshComponent, n); c.set_static_mesh(m); c.set_collision_profile_name('BlockAll'); c.add_instances(l, False)
    p = aktor(unreal.PointLight, 'OgienWChacie', 'Budynki', V(40, 0, 130)); q = p.point_light_component
    ustaw(q, intensity_units=unreal.LightUnits.LUMENS, intensity=8.0, use_temperature=True, temperature=2300.0, attenuation_radius=700.0)
    return {n: len(l) for n, l in grupy.items()}

def oko(loc, cel):
    r = unreal.MathLibrary.find_look_at_rotation(V(*loc), V(*cel)); unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(V(*loc), r); return r

RESZTA = ('window_', 'door_', 'okap_', 'bed')     # tego nie scala dom_bezszwowy.py
def chata_gladka(plan='hut'):
    for a in EAS.get_all_level_actors():
        if a.get_actor_label() == 'Chata': EAS.destroy_actor(a)
    a = aktor(unreal.StaticMeshActor, 'Chata', 'Budynki'); c = a.static_mesh_component; c.set_mobility(unreal.ComponentMobility.STATIC)
    c.set_static_mesh(E.load_asset('/Game/Budynki/Domy/Dom_%s/StaticMeshes/Dom_%s' % (plan, plan))); c.set_collision_profile_name('BlockAll'); grupy = {}
    for n, t in D['chata']:
        if n.startswith(RESZTA): grupy.setdefault(n, []).append(T(t))
    for n, l in sorted(grupy.items()):
        q = komp(a, unreal.InstancedStaticMeshComponent, n); q.set_static_mesh(E.load_asset('/Game/Budynki/Klocki/klocki/StaticMeshes/' + n)); q.set_collision_profile_name('NoCollision' if n.startswith('okap') else 'BlockAll'); q.add_instances(l, False)
    return {n: len(l) for n, l in grupy.items()}
def trawa_bez_lumena():
    """Gęsta trawa w scenie Lumena zasłania światło samej sobie i w cieniu robi się czarna. Zostaje oświetlana, ale już nie zasłania."""
    ile = 0
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        for q in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
            m = q.get_editor_property('static_mesh'); p = m.get_path_name() if m else ''
            if '/Rosliny/' in p and 'drzewo' not in p and 'rock' not in p:
                ustaw(q, affect_dynamic_indirect_lighting=False, affect_distance_field_lighting=False, visible_in_ray_tracing=False); ile += 1
    print('TEREN trawa bez lumena', ile)

def do_gry():
    for a in EAS.get_all_level_actors():
        if a.get_actor_label() in ('KopulaNieba', 'StartKrola'): EAS.destroy_actor(a)
    k = aktor(unreal.StaticMeshActor, 'KopulaNieba', 'Pogoda'); c = k.static_mesh_component; c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_static_mesh(E.load_asset('/Engine/EngineSky/SM_SkySphere')); c.set_material(0, E.load_asset('/Game/Pogoda/M_Niebo')); c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    ustaw(c, cast_shadow=False, affect_dynamic_indirect_lighting=False, visible_in_ray_tracing=False); k.set_actor_scale3d(V(400, 400, 400))
    aktor(unreal.PlayerStart, 'StartKrola', 'Mapa', V(0, 900, 160), R(0, 0, -90))
    n = 0
    for a in EAS.get_all_level_actors():
        if a.get_actor_label().startswith('drzewo_'):
            for q in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
                q.set_collision_profile_name('BlockAll'); q.set_collision_response_to_channel(unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionResponseType.ECR_IGNORE); n += 1
    return n
