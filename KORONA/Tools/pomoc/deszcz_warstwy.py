exec(open('G:/KORONAIPOPIOLUE5/KORONA/Tools/ue_materialy.py', encoding='utf-8').read(), globals())
m = E.load_asset('/Game/Pogoda/M_Deszcz')
for n, s, k in (('Tuz', .5, .34), ('Tlo', 4.0, .26)): mi('/Game/Pogoda/MI_Deszcz' + n, m, skal={'Skala': s, 'Krycie': k})
print('KROK mi ok')
