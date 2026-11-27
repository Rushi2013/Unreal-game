import os
import unreal
root = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
source = os.path.join(root, 'Assets', 'CarConcept', 'CarConcept.fbx')
task = unreal.AssetImportTask()
task.filename = source
task.destination_path = '/Game/Car'
task.destination_name = 'CarConcept'
task.automated = True
task.replace_existing = True
task.save = True
options = unreal.FbxImportUI()
options.import_mesh = True
options.import_as_skeletal = False
options.import_materials = True
options.import_textures = True
options.static_mesh_import_data.combine_meshes = True
task.options = options
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
if not unreal.EditorAssetLibrary.does_asset_exist('/Game/Car/CarConcept'):
    raise RuntimeError('Car model import failed; no /Game/Car/CarConcept asset')
unreal.EditorAssetLibrary.make_directory('/Game/Maps')
if not unreal.EditorLevelLibrary.new_level('/Game/Maps/TestDrive'):
    raise RuntimeError('Could not create TestDrive map')
world = unreal.EditorLevelLibrary.get_editor_world()
unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0,0,150), unreal.Rotator(0,0,0))
unreal.EditorLevelLibrary.save_current_level()
unreal.EditorAssetLibrary.save_directory('/Game/Car', only_if_is_dirty=False, recursive=True)
unreal.log('CAR_DEMO_CONTENT_READY')
