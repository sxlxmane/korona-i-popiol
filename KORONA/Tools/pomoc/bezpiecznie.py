"""Bezpieczna przebudowa materiałów: w miejscu, z zapisem dopiero po udanej budowie i kompilacji. Nieudana zostawia stary plik.
KORONA_AWARIA=<nazwa> psuje celowo przebudowę tego materiału (próba: Tools/pomoc/test_materialow.sh)."""
import os, unreal

def _zasob(sciezka, klasa, fabryka):
    E = unreal.EditorAssetLibrary
    if E.does_asset_exist(sciezka): a = E.load_asset(sciezka)
    else:
        d, n = sciezka.rsplit('/', 1); a = unreal.AssetToolsHelpers.get_asset_tools().create_asset(n, d, klasa, fabryka())
    if not a: raise RuntimeError('nie mozna wczytac ani utworzyc ' + sciezka)
    return a

def _awaria(sciezka): return os.environ.get('KORONA_AWARIA') == sciezka.rsplit('/', 1)[1]

def przebuduj_material(sciezka, buduj):
    """buduj(m) tworzy graf od zera i przy każdym błędzie rzuca wyjątek."""
    MEL = unreal.MaterialEditingLibrary
    try:
        m = _zasob(sciezka, unreal.Material, unreal.MaterialFactoryNew)
        MEL.delete_all_material_expressions(m)
        buduj(m)
        if _awaria(sciezka):      # celowo zły HLSL, żeby kompilacja się nie udała
            e = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -300, -300); e.set_editor_property('code', 'return celowa_awaria;')
            MEL.connect_material_property(e, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        bledy = MEL.recompile_material(m)      # czeka na shadery; bez -AllowCommandletRendering rzuca wyjątek
        if bledy:
            t = ' | '.join(str(x) for x in bledy).replace('\n', ' '); i = t.find('error')      # przed błędem stoją długie ścieżki
            raise RuntimeError('kompilacja: ' + t[max(i, 0):][:200])
        if not unreal.EditorAssetLibrary.save_loaded_asset(m): raise RuntimeError('zapis sie nie udal')
    except Exception as e:
        print('KROK BLAD %s: %s. Nie zapisano, stary material zostaje.' % (sciezka.rsplit('/', 1)[1], str(e).replace('\n', ' ')[:250])); raise
    return m

def przebuduj_instancje(sciezka, rodzic, tekstury=None, wektory=None, liczby=None):
    """Nazwy parametrów i tekstury są sprawdzane, zanim cokolwiek w starej instancji się zmieni."""
    MEL = unreal.MaterialEditingLibrary; tekstury, wektory, liczby = tekstury or {}, wektory or {}, liczby or {}
    try:
        for dane, nazwy in ((tekstury, MEL.get_texture_parameter_names), (wektory, MEL.get_vector_parameter_names), (liczby, MEL.get_scalar_parameter_names)):
            obce = set(dane) - {str(n) for n in nazwy(rodzic)}
            if obce: raise RuntimeError('rodzic nie ma parametrow %s' % sorted(obce))
        if not all(tekstury.values()): raise RuntimeError('brak tekstury')
        if _awaria(sciezka): raise RuntimeError('celowa awaria')
        i = _zasob(sciezka, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew)
        MEL.clear_all_material_instance_parameters(i); MEL.set_material_instance_parent(i, rodzic)
        for k, v in tekstury.items(): MEL.set_material_instance_texture_parameter_value(i, k, v)
        for k, v in wektory.items(): MEL.set_material_instance_vector_parameter_value(i, k, unreal.LinearColor(*v, 1.0))
        for k, v in liczby.items(): MEL.set_material_instance_scalar_parameter_value(i, k, float(v))
        MEL.update_material_instance(i)
        if not unreal.EditorAssetLibrary.save_loaded_asset(i): raise RuntimeError('zapis sie nie udal')
    except Exception as e:
        print('KROK BLAD %s: %s. Nie zapisano, stary material zostaje.' % (sciezka.rsplit('/', 1)[1], str(e)[:250])); raise
    return i
