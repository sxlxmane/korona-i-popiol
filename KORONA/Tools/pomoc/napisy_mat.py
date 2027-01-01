# obraz i materiał napisów na drogowskazach (po Tools/swiat_napisy.py): bash Tools/pomoc/skrypt.sh napisy_mat napisy -AllowCommandletRendering
exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/ue_swiat.py', encoding='utf-8').read(), globals())
tx = tekstura('G:/KORONAIPOPIOLUE5/KORONA/Saved/Swiat/napisy.png', SW + '/T_Napisy', False, TC.TC_MASKS, adres=unreal.TextureAddress.TA_CLAMP)
m = nowy(SW + '/M_Napis'); ustaw(m, blend_mode=unreal.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.42); g = G(m)
v = g.n('VectorParameter', -900, parameter_name='Miejsce', use_custom_primitive_data=True, primitive_data_index=0)
uv = g.custom('return V.xy+T*float2(V.z,A);', {'V': (v, ''), 'A': (v, 'A'), 'T': (g.n('TextureCoordinate', -900), '')}, 'CMOT_FLOAT2')
t = g.n('TextureSample', -100, texture=tx, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS); g.c(uv, t, 'UVs')
c = g.custom('return float3(.70,.52,.27)*lerp(.82,1,M);', {'M': (t, 'R')}, 'CMOT_FLOAT3')
g.out(c, MP.MP_BASE_COLOR); g.out(t, MP.MP_OPACITY_MASK, 'R'); r = g.n('Constant', -100, r=.75); g.out(r, MP.MP_ROUGHNESS); g.koniec(); print('KROK napisy ok')
