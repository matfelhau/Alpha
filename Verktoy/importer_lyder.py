"""Importerer lydene fra Import/lyder til /Game/Lyd. Lydene lages av Verktoy/lag_lyder.py.

UnrealEditor-Cmd.exe <Hordespill.uproject> -run=pythonscript -script="<mappe>/Verktoy/importer_lyder.py" -unattended -nosplash
Lyder som finnes fra før, byttes ut.
"""
import glob
import os

import unreal

ROT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAPPE = "/Game/Lyd"
filer = sorted(glob.glob(os.path.join(ROT, "Import", "lyder", "*.wav")))
if not filer:
    raise RuntimeError("LYD FEILET: ingen filer i Import/lyder. Kjør Verktoy/lag_lyder.py først.")

oppgaver = []
for fil in filer:
    oppgave = unreal.AssetImportTask()
    for felt, verdi in (("filename", fil), ("destination_path", MAPPE), ("destination_name", os.path.splitext(os.path.basename(fil))[0]),
                        ("automated", True), ("replace_existing", True), ("save", False)):
        oppgave.set_editor_property(felt, verdi)
    oppgaver.append(oppgave)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(oppgaver)

for oppgave in oppgaver:
    sti = MAPPE + "/" + oppgave.get_editor_property("destination_name")
    lyd = unreal.EditorAssetLibrary.load_asset(sti)
    if not isinstance(lyd, unreal.SoundWave):
        raise RuntimeError("LYD FEILET: " + sti)
    # Alle er korte og ligger i minnet, så ingen starter for sent.
    lyd.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.FORCE_INLINE)
    if not unreal.EditorAssetLibrary.save_asset(sti, only_if_is_dirty=False):
        raise RuntimeError("LYD FEILET: kunne ikke lagre " + sti)
unreal.log("LYD ferdig: %d filer" % len(oppgaver))
