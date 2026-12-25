"""
Grand Theft Antique (UE 5.9) — One-Click Custom 3D Asset Folder Setup & Status Checker
Run inside Unreal Editor via: Tools -> Execute Python Script... -> unreal/Scripts/setup_custom_assets.py
(Requires the built-in 'Python Editor Script Plugin' enabled in Edit -> Plugins.)
"""

import unreal

FOLDERS = [
    "/Game/CustomAssets/Megascans/Oaks",
    "/Game/CustomAssets/Megascans/Pines",
    "/Game/CustomAssets/Megascans/Palms",
    "/Game/CustomAssets/Megascans/Shrubs",
    "/Game/CustomAssets/Megascans/Grass",
    "/Game/CustomAssets/Megascans/Rocks",
    "/Game/CustomAssets/Megascans/Materials",
    "/Game/CustomAssets/Vehicles/Beetle",
    "/Game/CustomAssets/Vehicles/Bus",
    "/Game/CustomAssets/Vehicles/Baja",
    "/Game/CustomAssets/Vehicles/Samba",
    "/Game/CustomAssets/Vehicles/Westy",
    "/Game/CustomAssets/Vehicles/Pickup",
    "/Game/CustomAssets/Pappy",
]


def main():
    unreal.log("=== Grand Theft Antique: Setting up /Game/CustomAssets/ folders ===")
    created = 0
    for folder in FOLDERS:
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            unreal.EditorAssetLibrary.make_directory(folder)
            created += 1

    unreal.log(f"Folders verified ({created} newly created). Scanning imported assets:")

    asset_reg = unreal.AssetRegistryHelpers.get_asset_registry()
    for folder in FOLDERS:
        assets = asset_reg.get_assets_by_path(folder, recursive=True)
        count = len(assets) if assets else 0
        status = f"READY ({count} asset(s))" if count > 0 else "Empty (using procedural fallback)"
        unreal.log(f"  {folder:<44} -> {status}")

    unreal.log("=== Done! Drag Fab Megascans, Rodin/Meshy VW .fbx, or MetaHuman/Mixamo Pappy into any folder above and hit Play! ===")


if __name__ == "__main__":
    main()
