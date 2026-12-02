"""Run in Unreal Editor with PythonScriptPlugin enabled to create the /Game level."""
import unreal

ASSET = "/Game/Maps/Homestead"

if not unreal.EditorAssetLibrary.does_asset_exist(ASSET):
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not editor.new_level(ASSET):
        raise RuntimeError(f"Could not create {ASSET}")
unreal.log(f"{ASSET} is ready. Open the level and press Play.")
