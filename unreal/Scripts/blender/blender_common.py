"""
Shared Blender 4.0 PBR material, Catmull-Clark sculpting, FBX/GLB export, and preview render helpers
for Grand Theft Antique (UE 5.9).
"""

import math
import os
import bpy
import bmesh
from mathutils import Vector, Matrix, Euler


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = 1.0


def ensure_dir(path):
    os.makedirs(path, exist_ok=True)


def make_pbr_mat(
    name,
    color,
    roughness=0.5,
    metallic=0.0,
    coat=0.0,
    coat_roughness=0.08,
    alpha=1.0,
    emission_color=None,
    emission_strength=0.0,
    specular_ior=0.5,
):
    """Creates a clean Blender 4.0 Principled BSDF material that transfers cleanly via GLB/FBX into UE 5.9."""
    if name in bpy.data.materials:
        return bpy.data.materials[name]

    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (color[0], color[1], color[2], 1.0)
        bsdf.inputs["Metallic"].default_value = float(metallic)
        bsdf.inputs["Roughness"].default_value = float(roughness)
        if "Specular IOR Level" in bsdf.inputs:
            bsdf.inputs["Specular IOR Level"].default_value = float(specular_ior)
        if "Coat Weight" in bsdf.inputs:
            bsdf.inputs["Coat Weight"].default_value = float(coat)
        if "Coat Roughness" in bsdf.inputs:
            bsdf.inputs["Coat Roughness"].default_value = float(coat_roughness)
        if "Alpha" in bsdf.inputs:
            bsdf.inputs["Alpha"].default_value = float(alpha)
        if emission_color is not None and emission_strength > 0.0:
            if "Emission Color" in bsdf.inputs:
                bsdf.inputs["Emission Color"].default_value = (
                    emission_color[0], emission_color[1], emission_color[2], 1.0
                )
            if "Emission Strength" in bsdf.inputs:
                bsdf.inputs["Emission Strength"].default_value = float(emission_strength)
    if alpha < 0.99:
        mat.blend_method = 'BLEND'
    return mat


def assign_mat(obj, mat):
    if obj.data.materials:
        obj.data.materials[0] = mat
    else:
        obj.data.materials.append(mat)


def set_smooth(obj):
    if obj.type != 'MESH' or not obj.data:
        return
    for poly in obj.data.polygons:
        poly.use_smooth = True


def add_subsurf(obj, levels=2, render_levels=None):
    mod = obj.modifiers.new(name="Subsurf", type='SUBSURF')
    mod.levels = levels
    mod.render_levels = levels if render_levels is None else render_levels
    return mod


def add_bevel(obj, width=0.015, segments=2):
    mod = obj.modifiers.new(name="Bevel", type='BEVEL')
    mod.width = width
    mod.segments = segments
    mod.limit_method = 'ANGLE'
    mod.angle_limit = math.radians(30.0)
    return mod


def create_mesh_obj(name, verts, faces, mat=None, smooth=True):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    if mat is not None:
        assign_mat(obj, mat)
    if smooth:
        set_smooth(obj)
    # Fix normals outward
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    return obj


def add_loft_tube(name, rings, segs=20, mat=None, cap_start=True, cap_end=True, subsurf_levels=1):
    """
    Creates a smooth multi-ring sculpted tube.
    Each ring is a dict: {center:(x,y,z), rx, ry, pitch_deg=0, roll_deg=0, ripple_amp=0, ripple_freq=4, ripple_phase=0}
    """
    verts = []
    faces = []
    n_rings = len(rings)
    for r_idx, ring in enumerate(rings):
        c = Vector(ring["center"])
        rx = ring["rx"]
        ry = ring["ry"]
        rot = Euler((
            math.radians(ring.get("roll_deg", 0.0)),
            math.radians(ring.get("pitch_deg", 0.0)),
            math.radians(ring.get("yaw_deg", 0.0)),
        ), 'XYZ').to_matrix()
        amp = ring.get("ripple_amp", 0.0)
        freq = ring.get("ripple_freq", 4.0)
        phase = ring.get("ripple_phase", 0.0)
        for s in range(segs):
            ang = (s / segs) * math.tau
            rip = math.sin(ang * freq + phase) * amp if amp > 0.0 else 0.0
            local = Vector((math.cos(ang) * max(0.002, rx + rip), math.sin(ang) * max(0.002, ry + rip), 0.0))
            verts.append(c + (rot @ local))

    for r in range(n_rings - 1):
        b0 = r * segs
        b1 = (r + 1) * segs
        for s in range(segs):
            sn = (s + 1) % segs
            faces.append((b0 + s, b0 + sn, b1 + sn, b1 + s))

    if cap_start and n_rings > 0:
        c0 = len(verts)
        verts.append(Vector(rings[0]["center"]))
        for s in range(segs):
            sn = (s + 1) % segs
            faces.append((c0, sn, s))

    if cap_end and n_rings > 0:
        c1 = len(verts)
        verts.append(Vector(rings[-1]["center"]))
        base = (n_rings - 1) * segs
        for s in range(segs):
            sn = (s + 1) % segs
            faces.append((c1, base + s, base + sn))

    obj = create_mesh_obj(name, verts, faces, mat=mat, smooth=True)
    if subsurf_levels > 0:
        add_subsurf(obj, subsurf_levels)
    return obj


def apply_all_modifiers(objs):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objs:
        if obj.type != 'MESH':
            continue
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        for mod in list(obj.modifiers):
            try:
                bpy.ops.object.modifier_apply(modifier=mod.name)
            except RuntimeError:
                pass
        obj.select_set(False)


def join_and_ground(objs, name, target_ground_z=0.0, center_xy=False):
    """Applies modifiers, joins all mesh objects into one clean multi-material mesh, and grounds Min.Z cleanly."""
    mesh_objs = [o for o in objs if o and o.type == 'MESH']
    apply_all_modifiers(mesh_objs)
    bpy.ops.object.select_all(action='DESELECT')
    for o in mesh_objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = mesh_objs[0]
    if len(mesh_objs) > 1:
        bpy.ops.object.join()
    merged = bpy.context.view_layer.objects.active
    merged.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

    # Compute world-space bounding box and shift cleanly onto ground Z=0
    coords = [merged.matrix_world @ Vector(v.co) for v in merged.data.vertices]
    min_x = min(c.x for c in coords)
    max_x = max(c.x for c in coords)
    min_y = min(c.y for c in coords)
    max_y = max(c.y for c in coords)
    min_z = min(c.z for c in coords)

    shift_x = -(min_x + max_x) * 0.5 if center_xy else 0.0
    shift_y = -(min_y + max_y) * 0.5 if center_xy else 0.0
    shift_z = target_ground_z - min_z
    merged.location = Vector((shift_x, shift_y, shift_z))
    bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)
    set_smooth(merged)
    return merged


def export_glb(obj_list, filepath):
    ensure_dir(os.path.dirname(filepath))
    bpy.ops.object.select_all(action='DESELECT')
    for o in obj_list:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obj_list[0]
    bpy.ops.export_scene.gltf(
        filepath=filepath,
        export_format='GLB',
        use_selection=True,
        export_apply=True,
        export_materials='EXPORT',
        export_yup=True,
    )
    print(f"[Blender Export] Wrote GLB -> {filepath}")


def render_studio_preview(target_objs, image_path, cam_offset=(4.2, -3.8, 2.0), look_at=(0.0, 0.0, 0.75), res=(960, 720)):
    """Renders a crisp Cycles CPU studio preview PNG so we can visually inspect every generated 3D asset!"""
    ensure_dir(os.path.dirname(image_path))
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 28
    scene.cycles.use_denoising = False
    scene.render.resolution_x = res[0]
    scene.render.resolution_y = res[1]
    scene.render.film_transparent = False
    scene.render.filepath = image_path
    scene.render.image_settings.file_format = 'PNG'

    # Clean light-gray sky backdrop for high contrast
    world = bpy.data.worlds.new("PreviewWorld")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs["Color"].default_value = (0.76, 0.80, 0.86, 1.0)
        bg.inputs["Strength"].default_value = 0.85

    # Studio shadow-catcher floor
    bpy.ops.mesh.primitive_plane_add(size=40.0, location=(0.0, 0.0, -0.002))
    floor = bpy.context.active_object
    floor.name = "_PreviewFloor"
    assign_mat(floor, make_pbr_mat("_PreviewFloorMat", (0.64, 0.66, 0.68), roughness=0.82))

    # Key + Rim + Fill sun/area lights
    lights = []
    for lname, ltype, energy, loc, rot_deg in [
        ("_KeySun", 'SUN', 3.4, (4.0, -4.0, 6.0), (48.0, 10.0, 38.0)),
        ("_FillLight", 'AREA', 120.0, (-4.5, -3.5, 3.2), (62.0, 0.0, -48.0)),
        ("_RimLight", 'AREA', 160.0, (-3.0, 4.5, 3.5), (58.0, 0.0, -145.0)),
    ]:
        ldata = bpy.data.lights.new(name=lname, type=ltype)
        ldata.energy = energy
        if ltype == 'AREA':
            ldata.size = 3.5
        lobj = bpy.data.objects.new(name=lname, object_data=ldata)
        lobj.location = Vector(loc)
        lobj.rotation_euler = Euler(tuple(math.radians(a) for a in rot_deg), 'XYZ')
        bpy.context.collection.objects.link(lobj)
        lights.append(lobj)

    # Camera framed cleanly onto target
    cam_data = bpy.data.cameras.new("_PreviewCam")
    cam_data.lens = 48.0
    cam_obj = bpy.data.objects.new("_PreviewCam", cam_data)
    bpy.context.collection.objects.link(cam_obj)
    cam_obj.location = Vector(cam_offset)
    direction = Vector(look_at) - cam_obj.location
    cam_obj.rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()
    scene.camera = cam_obj

    bpy.ops.render.render(write_still=True)

    # Cleanup preview helpers so exports stay 100% pure
    for helper in [floor, cam_obj] + lights:
        bpy.data.objects.remove(helper, do_unlink=True)
    print(f"[Blender Preview] Rendered -> {image_path}")
