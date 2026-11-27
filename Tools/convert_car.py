import bpy, sys, os
root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=os.path.join(root, 'Assets/CarConcept/CarConcept.glb'))
meshes=[obj for obj in bpy.context.scene.objects if obj.type == 'MESH']
if not meshes: raise RuntimeError('GLB contains no mesh objects')
bpy.ops.object.select_all(action='DESELECT')
for obj in meshes: obj.select_set(True)
bpy.context.view_layer.objects.active=meshes[0]
bpy.ops.object.join()
car=bpy.context.object
car.name='CarConcept'
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
output=os.path.join(root, 'Assets/CarConcept/CarConcept.fbx')
bpy.ops.export_scene.fbx(filepath=output, use_selection=True, object_types={'MESH'}, path_mode='COPY', embed_textures=True, bake_anim=False, add_leaf_bones=False)
print('Exported',output)
