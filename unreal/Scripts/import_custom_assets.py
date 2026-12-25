"""
Grand Theft Antique — 1-Click UE 5.9 Custom 3D Asset Auto-Importer
===================================================================
Imports all pre-generated Blender 4.0 PBR 3D models & rigged Pappy animations from:
  unreal/RawAssets/BlenderExports/
directly into Unreal Engine's:
  /Game/CustomAssets/...
where Grand Theft Antique's C++ AssetRegistry auto-discovery loads them automatically!

How to run inside Unreal Engine 5.9 Editor:
  1. Open GrandTheftAntique.uproject in Unreal Engine 5.9.
  2. Click Tools -> Execute Python Script...
  3. Select: unreal/Scripts/import_custom_assets.py
  4. Wait ~15 seconds for all vehicles, foliage, rocks, and rigged Pappy + animations to import & save.
  5. Press Play (PIE) — every VW, Oak, Pine, Rock, Meadow Grass patch, and Pappy upgrades automatically!

Zero Blueprint wiring required. You can later drop Fab Megascans, Hyper3D Rodin/Meshy vehicles,
or a MetaHuman BP into the same /Game/CustomAssets/ folders to override any individual asset.
"""

import os
import unreal

FOLDERS = [
    "/Game/CustomAssets",
    "/Game/CustomAssets/Pappy",
    "/Game/CustomAssets/Vehicles",
    "/Game/CustomAssets/Vehicles/Beetle",
    "/Game/CustomAssets/Vehicles/Bus",
    "/Game/CustomAssets/Vehicles/Baja",
    "/Game/CustomAssets/Vehicles/Samba",
    "/Game/CustomAssets/Vehicles/Westy",
    "/Game/CustomAssets/Vehicles/Pickup",
    "/Game/CustomAssets/Megascans",
    "/Game/CustomAssets/Megascans/Grass",
    "/Game/CustomAssets/Megascans/Oaks",
    "/Game/CustomAssets/Megascans/Pines",
    "/Game/CustomAssets/Megascans/Palms",
    "/Game/CustomAssets/Megascans/Shrubs",
    "/Game/CustomAssets/Megascans/Rocks",
    "/Game/CustomAssets/Megascans/Materials",
]

# Static Mesh (.glb) mapping: (relative path under unreal/RawAssets/BlenderExports, destination /Game folder)
STATIC_MESH_IMPORTS = [
    ("Vehicles/Beetle/SM_VW_Beetle_67.glb", "/Game/CustomAssets/Vehicles/Beetle"),
    ("Vehicles/Bus/SM_VW_Bus_65.glb",       "/Game/CustomAssets/Vehicles/Bus"),
    ("Megascans/Oaks/SM_Oak_Tree_01.glb",   "/Game/CustomAssets/Megascans/Oaks"),
    ("Megascans/Oaks/SM_Oak_Tree_02.glb",   "/Game/CustomAssets/Megascans/Oaks"),
    ("Megascans/Pines/SM_Pine_Tree_01.glb", "/Game/CustomAssets/Megascans/Pines"),
    ("Megascans/Rocks/SM_BlueRidge_Rock_01.glb", "/Game/CustomAssets/Megascans/Rocks"),
    ("Megascans/Rocks/SM_BlueRidge_Rock_02.glb", "/Game/CustomAssets/Megascans/Rocks"),
    ("Megascans/Grass/SM_Meadow_Grass_01.glb",   "/Game/CustomAssets/Megascans/Grass"),
]

PAPPY_SK_FILE = "Pappy/SK_Pappy.fbx"
PAPPY_ANIM_FILES = [
    "Pappy/Anim_Pappy_Idle.fbx",
    "Pappy/Anim_Pappy_Walk.fbx",
    "Pappy/Anim_Pappy_Run.fbx",
    "Pappy/Anim_Pappy_Crouch.fbx",
]
PAPPY_DEST = "/Game/CustomAssets/Pappy"


def get_exports_root():
    proj_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
    exports_dir = os.path.normpath(os.path.join(proj_dir, "RawAssets", "BlenderExports"))
    return exports_dir


def ensure_folders():
    created = 0
    for folder in FOLDERS:
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            unreal.EditorAssetLibrary.make_directory(folder)
            created += 1
    unreal.log(f"[GTA Importer] Verified {len(FOLDERS)} /Game/CustomAssets folders ({created} created).")


def build_static_mesh_task(src_path, dest_path):
    task = unreal.AssetImportTask()
    task.filename = src_path
    task.destination_path = dest_path
    task.destination_name = os.path.splitext(os.path.basename(src_path))[0]
    task.automated = True
    task.replace_existing = True
    task.replace_existing_settings = True
    task.save = True
    return task


def import_static_meshes(exports_root):
    tasks = []
    for rel_path, dest_folder in STATIC_MESH_IMPORTS:
        full_path = os.path.join(exports_root, *rel_path.split("/"))
        if not os.path.isfile(full_path):
            unreal.log_warning(f"[GTA Importer] Missing file (skipped): {full_path}")
            continue
        tasks.append(build_static_mesh_task(full_path, dest_folder))

    if tasks:
        unreal.log(f"[GTA Importer] Importing {len(tasks)} PBR Static Mesh GLBs (Vehicles, Trees, Rocks, Grass)...")
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)


def find_pappy_skeleton():
    asset_paths = unreal.EditorAssetLibrary.list_assets(PAPPY_DEST, recursive=True, include_folder=False)
    for ap in asset_paths:
        obj = unreal.EditorAssetLibrary.load_asset(ap)
        if isinstance(obj, unreal.Skeleton):
            return obj
    return None


def import_pappy_skeletal_and_anims(exports_root):
    sk_path = os.path.join(exports_root, *PAPPY_SK_FILE.split("/"))
    if not os.path.isfile(sk_path):
        unreal.log_warning(f"[GTA Importer] Missing Pappy SkeletalMesh FBX: {sk_path}")
        return

    # 1. Import SK_Pappy.fbx (SkeletalMesh + Skeleton + PBR Materials)
    sk_opts = unreal.FbxImportUI()
    sk_opts.import_mesh = True
    sk_opts.import_as_skeletal = True
    sk_opts.import_animations = False
    sk_opts.import_materials = True
    sk_opts.import_textures = True
    sk_opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
    sk_opts.skeletal_mesh_import_data.import_morph_targets = True
    sk_opts.skeletal_mesh_import_data.update_skeleton_reference_pose = True
    sk_opts.skeletal_mesh_import_data.use_t0_as_ref_pose = True

    sk_task = unreal.AssetImportTask()
    sk_task.filename = sk_path
    sk_task.destination_path = PAPPY_DEST
    sk_task.destination_name = "SK_Pappy"
    sk_task.automated = True
    sk_task.replace_existing = True
    sk_task.replace_existing_settings = True
    sk_task.save = True
    sk_task.options = sk_opts

    unreal.log("[GTA Importer] Importing rigged Pappy SkeletalMesh (SK_Pappy.fbx)...")
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([sk_task])

    # 2. Locate generated USkeleton so all 4 animations bind cleanly to SK_Pappy
    pappy_skel = find_pappy_skeleton()
    if pappy_skel is None:
        unreal.log_warning(
            "[GTA Importer] Could not auto-detect SK_Pappy_Skeleton under /Game/CustomAssets/Pappy. "
            "If UE 5.9 Interchange imported it under a subfolder, re-run or import Anim_Pappy_*.fbx manually targeting SK_Pappy_Skeleton."
        )
        return

    unreal.log(f"[GTA Importer] Found Pappy Skeleton: {pappy_skel.get_path_name()}")

    # 3. Import the 4 baked Pappy Animation Sequences (Idle, Walk, Run, Crouch)
    anim_tasks = []
    for rel_anim in PAPPY_ANIM_FILES:
        anim_path = os.path.join(exports_root, *rel_anim.split("/"))
        if not os.path.isfile(anim_path):
            unreal.log_warning(f"[GTA Importer] Missing animation FBX (skipped): {anim_path}")
            continue

        anim_opts = unreal.FbxImportUI()
        anim_opts.import_mesh = False
        anim_opts.import_as_skeletal = True
        anim_opts.import_animations = True
        anim_opts.import_materials = False
        anim_opts.import_textures = False
        anim_opts.skeleton = pappy_skel
        anim_opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
        anim_opts.anim_sequence_import_data.animation_length = unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME
        anim_opts.anim_sequence_import_data.import_meshes_in_bone_hierarchy = False

        atask = unreal.AssetImportTask()
        atask.filename = anim_path
        atask.destination_path = PAPPY_DEST
        atask.destination_name = os.path.splitext(os.path.basename(anim_path))[0]
        atask.automated = True
        atask.replace_existing = True
        atask.replace_existing_settings = True
        atask.save = True
        atask.options = anim_opts
        anim_tasks.append(atask)

    if anim_tasks:
        unreal.log(f"[GTA Importer] Importing {len(anim_tasks)} Pappy animations (Idle, Walk, Run, Crouch)...")
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(anim_tasks)


def main():
    exports_root = get_exports_root()
    if not os.path.isdir(exports_root):
        unreal.log_error(f"[GTA Importer] Could not find BlenderExports folder at: {exports_root}")
        return

    ensure_folders()
    import_static_meshes(exports_root)
    import_pappy_skeletal_and_anims(exports_root)

    unreal.log("[GTA Importer] Saving all imported assets under /Game/CustomAssets ...")
    unreal.EditorAssetLibrary.save_directory("/Game/CustomAssets", only_if_is_dirty=False, recursive=True)

    # Summary audit
    all_assets = unreal.EditorAssetLibrary.list_assets("/Game/CustomAssets", recursive=True, include_folder=False)
    unreal.log(
        f"[GTA Importer] DONE! {len(all_assets)} assets are now ready in /Game/CustomAssets. "
        "Press Play (PIE) — Pappy, VW Beetle, VW Bus, Blue Ridge Oaks, Pines, Mossy Rocks, and Meadow Grass will load automatically!"
    )


if __name__ == "__main__":
    main()
