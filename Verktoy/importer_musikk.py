"""Importerer musikken fra Import/musikk til /Game/Lyd/Musikk. Den lages av Verktoy/lag_musikk.py.

UnrealEditor-Cmd.exe <Hordespill.uproject> -run=pythonscript -script="<mappe>/Verktoy/importer_musikk.py" -unattended -nosplash
Musikk som finnes fra før, byttes ut.
"""
import os

import unreal

ROT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAPPE = "/Game/Lyd/Musikk"
NAVN = ("music_menu", "music_run", "music_run_high", "music_boss")

oppgaver = []
for navn in NAVN:
    fil = os.path.join(ROT, "Import", "musikk", navn + ".wav")
    if not os.path.isfile(fil):
        raise RuntimeError("MUSIKK FEILET: mangler " + fil)
    oppgave = unreal.AssetImportTask()
    for felt, verdi in (("filename", fil), ("destination_path", MAPPE), ("destination_name", navn),
                        ("automated", True), ("replace_existing", True), ("save", False)):
        oppgave.set_editor_property(felt, verdi)
    oppgaver.append(oppgave)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(oppgaver)

for navn in NAVN:
    sti = MAPPE + "/" + navn
    lyd = unreal.EditorAssetLibrary.load_asset(sti)
    if not isinstance(lyd, unreal.SoundWave):
        raise RuntimeError("MUSIKK FEILET: " + sti)
    lyd.set_editor_property("looping", True)
    # Lange filer strømmes, men starten ligger klar så byttet kommer på slaget.
    lyd.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD)
    # Med musikken på 0 i Settings skal den fortsatt gå, så den er på rett sted når den skrus opp igjen.
    lyd.set_editor_property("virtualization_mode", unreal.VirtualizationMode.PLAY_WHEN_SILENT)
    if not unreal.EditorAssetLibrary.save_asset(sti, only_if_is_dirty=False):
        raise RuntimeError("MUSIKK FEILET: kunne ikke lagre " + sti)
unreal.log("MUSIKK ferdig: %d filer" % len(oppgaver))
