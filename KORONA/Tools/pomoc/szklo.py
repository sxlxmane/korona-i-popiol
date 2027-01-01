"""Prawdziwa, przezroczysta szyba (M_Szklo). Wspólna dla okien i latarni; wywołują ją ue_budowa.py i ue_modele.py."""
import unreal
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/pomoc/bezpiecznie.py', encoding='utf-8').read())
def zrob_szklo(MA='/Game/Budynki/Budowa/'):
    return przebuduj_material(MA + 'M_Szklo', _graf_szkla)
def _graf_szkla(m):
    MEL = unreal.MaterialEditingLibrary; MP = unreal.MaterialProperty
    def wy(e, p):
        if not MEL.connect_material_property(e, '', p): raise RuntimeError('zle wyjscie szyby %s' % p)
    def pol(a, b, we):
        if not MEL.connect_material_expressions(a, '', b, we): raise RuntimeError('zle polaczenie szyby ' + we)
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); m.set_editor_property('two_sided', False)
    def st(v, y): e = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -500, y); e.set_editor_property('r', v); return e
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -500, 0); c.set_editor_property('constant', unreal.LinearColor(.020, .034, .028)); wy(c, MP.MP_BASE_COLOR)
    # na wprost prawie niewidoczna, pod ostrym kątem odbija niebo
    f = MEL.create_material_expression(m, unreal.MaterialExpressionFresnel, -700, 300); f.set_editor_property('exponent', 4.); f.set_editor_property('base_reflect_fraction', .04)
    l = MEL.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -400, 300); pol(st(.10, 400), l, 'A'); pol(st(.62, 500), l, 'B'); pol(f, l, 'Alpha'); wy(l, MP.MP_OPACITY)
    wy(st(.06, 150), MP.MP_ROUGHNESS); wy(st(.5, 220), MP.MP_SPECULAR)
