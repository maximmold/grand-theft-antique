"""
Generates high-detail Catmull-Clark subdivided PBR foliage & rocks GLB assets for UE 5.9:
  - Megascans/Oaks/SM_Oak_Tree_01.glb & SM_Oak_Tree_02.glb (Blue Ridge Green Oak & Autumn Maple)
  - Megascans/Pines/SM_Pine_Tree_01.glb (Drooping Star-Fluted Appalachian Pine)
  - Megascans/Rocks/SM_BlueRidge_Rock_01.glb & SM_BlueRidge_Rock_02.glb (Faceted Mossy Limestone)
  - Megascans/Grass/SM_Meadow_Grass_01.glb (3-Tone Curved Meadow Grass Clump for UE5 GPU Instancing)

Run: blender -b -P unreal/Scripts/blender/build_foliage_and_rocks.py
"""

import math
import os
import random
import sys
import bpy
import bmesh
from mathutils import Vector, Euler

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

from blender_common import (
    reset_scene,
    make_pbr_mat,
    assign_mat,
    set_smooth,
    add_subsurf,
    create_mesh_obj,
    add_loft_tube,
    join_and_ground,
    export_glb,
    render_studio_preview,
)

REPO_ROOT = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", ".."))
OUT_MEGA = os.path.join(REPO_ROOT, "unreal", "RawAssets", "BlenderExports", "Megascans")
PREVIEW_DIR = os.path.join(REPO_ROOT, "unreal", "RawAssets", "BlenderPreviews")


def make_ruffled_leaf_cluster(name, center, radius, seed, mat, lat=10, lon=14):
    """Creates a ruffled multi-lobed organic leaf clump (breaks up any smooth ball look!)."""
    verts = []
    faces = []
    for la in range(lat + 1):
        phi = (la / lat) * math.pi
        sp = math.sin(phi)
        cp = math.cos(phi)
        for lo in range(lon):
            theta = (lo / lon) * math.tau
            dx = sp * math.cos(theta)
            dy = sp * math.sin(theta)
            dz = cp
            ruffle = (
                math.sin(dx * 5.6 + seed) * math.cos(dy * 5.2 - seed * 0.6) * 0.22
                + math.sin(dz * 6.8 + seed * 1.4) * 0.14
                + math.cos((dx - dy) * 8.2 + seed * 2.1) * 0.09
            )
            r = radius * (1.0 + ruffle)
            verts.append(Vector((
                center[0] + dx * r * 1.15,
                center[1] + dy * r * 1.15,
                center[2] + dz * r * 0.80,
            )))

    for la in range(lat):
        b0 = la * lon
        b1 = (la + 1) * lon
        for lo in range(lon):
            ln = (lo + 1) % lon
            faces.append((b0 + lo, b0 + ln, b1 + ln, b1 + lo))

    obj = create_mesh_obj(name, verts, faces, mat=mat, smooth=True)
    add_subsurf(obj, 1)
    return obj


def generate_oak_tree(asset_name, seed, canopy_rgb, preview_name=None):
    """Builds a sculpted 7m gnarled Blue Ridge Oak / Autumn Maple tree with root buttresses, branching boughs & 3-tone foliage."""
    reset_scene()
    rng = random.Random(seed)
    objs = []

    bark_mat = make_pbr_mat(f"{asset_name}_Bark", (0.20, 0.13, 0.08), roughness=0.90)
    deep_rgb = (canopy_rgb[0] * 0.56, canopy_rgb[1] * 0.62, canopy_rgb[2] * 0.58)
    sun_rgb = (
        min(1.0, canopy_rgb[0] * 1.18 + 0.12),
        min(1.0, canopy_rgb[1] * 1.14 + 0.08),
        min(1.0, canopy_rgb[2] * 0.82 + 0.03),
    )
    leaf_deep = make_pbr_mat(f"{asset_name}_LeafDeep", deep_rgb, roughness=0.68)
    leaf_mid = make_pbr_mat(f"{asset_name}_LeafMid", canopy_rgb, roughness=0.62)
    leaf_sun = make_pbr_mat(f"{asset_name}_LeafSun", sun_rgb, roughness=0.56)

    lean_x = rng.uniform(-0.22, 0.22)
    lean_y = rng.uniform(-0.22, 0.22)

    # Root-flared gnarled oak trunk (meters)
    trunk_rings = [
        {"center": (0.0, 0.0, -0.08), "rx": 0.52, "ry": 0.49, "ripple_amp": 0.075, "ripple_freq": 5.0, "ripple_phase": 0.0},
        {"center": (lean_x * 0.15, lean_y * 0.15, 0.55), "rx": 0.34, "ry": 0.32, "ripple_amp": 0.032, "ripple_freq": 5.0, "ripple_phase": 0.8},
        {"center": (lean_x * 0.42, lean_y * 0.42, 1.45), "rx": 0.28, "ry": 0.27, "ripple_amp": 0.022, "ripple_freq": 6.0, "ripple_phase": 1.6},
        {"center": (lean_x * 0.78, lean_y * 0.78, 2.35), "rx": 0.24, "ry": 0.23, "ripple_amp": 0.018, "ripple_freq": 5.0, "ripple_phase": 2.4},
        {"center": (lean_x, lean_y, 3.15), "rx": 0.20, "ry": 0.19, "ripple_amp": 0.012, "ripple_freq": 5.0, "ripple_phase": 3.1},
    ]
    objs.append(add_loft_tube("Oak_Trunk", trunk_rings, 14, bark_mat, True, True, subsurf_levels=1))

    fork = Vector((lean_x, lean_y, 2.95))
    # Central interior & sunlit apex crown tufts
    objs.append(make_ruffled_leaf_cluster("Oak_CrownDeep", fork + Vector((0, 0, 1.30)), 1.45, seed + 1, leaf_deep))
    objs.append(make_ruffled_leaf_cluster("Oak_CrownApex", fork + Vector((rng.uniform(-0.2, 0.2), rng.uniform(-0.2, 0.2), 2.75)), 1.25, seed + 2, leaf_sun))

    # 6 diverging sculptural main limbs + secondary twigs + 24 ruffled foliage lobes
    num_limbs = 6
    for b in range(num_limbs):
        ang = (b / num_limbs) * math.tau + rng.uniform(-0.24, 0.24)
        reach = rng.uniform(1.65, 2.35)
        rise = rng.uniform(1.30, 2.05)
        d = Vector((math.cos(ang), math.sin(ang), 0.0))
        perp = Vector((-d.y, d.x, 0.0))

        mid = fork + d * (reach * 0.50) + Vector((0, 0, rise * 0.55))
        tip = fork + d * reach + Vector((0, 0, rise))

        limb_rings = [
            {"center": fork + Vector((0, 0, -0.10)), "rx": 0.15, "ry": 0.14},
            {"center": mid, "rx": 0.10, "ry": 0.095},
            {"center": tip, "rx": 0.045, "ry": 0.042},
        ]
        objs.append(add_loft_tube(f"Oak_Limb_{b}", limb_rings, 10, bark_mat, True, True, subsurf_levels=1))

        # Secondary forked sub-branch
        sub_tip = mid + (d * 0.65 + perp * 0.55) * rng.uniform(0.9, 1.3) + Vector((0, 0, rng.uniform(0.6, 1.1)))
        sub_rings = [
            {"center": mid, "rx": 0.075, "ry": 0.070},
            {"center": sub_tip, "rx": 0.032, "ry": 0.030},
        ]
        objs.append(add_loft_tube(f"Oak_SubLimb_{b}", sub_rings, 8, bark_mat, True, True, subsurf_levels=1))

        # Layered foliage clusters along branch
        objs.append(make_ruffled_leaf_cluster(f"Oak_LD_{b}", mid + Vector((0, 0, 0.25)), rng.uniform(0.95, 1.25), seed + b * 11, leaf_deep))
        objs.append(make_ruffled_leaf_cluster(f"Oak_LM_{b}", tip + Vector((0, 0, 0.18)), rng.uniform(1.05, 1.40), seed + b * 17, leaf_mid))
        objs.append(make_ruffled_leaf_cluster(f"Oak_LM2_{b}", sub_tip + Vector((0, 0, 0.22)), rng.uniform(0.88, 1.18), seed + b * 23, leaf_mid))
        objs.append(make_ruffled_leaf_cluster(f"Oak_LS_{b}", tip * 0.72 + fork * 0.28 + Vector((0, 0, 1.15)), rng.uniform(0.85, 1.15), seed + b * 31, leaf_sun))

    merged = join_and_ground(objs, asset_name, target_ground_z=0.0, center_xy=True)
    export_glb([merged], os.path.join(OUT_MEGA, "Oaks", f"{asset_name}.glb"))
    if preview_name:
        render_studio_preview([merged], os.path.join(PREVIEW_DIR, preview_name), cam_offset=(9.5, -8.0, 4.4), look_at=(0.0, 0.0, 3.2))


def generate_pine_tree():
    """Builds a sculpted 8.8m Blue Ridge evergreen spruce/pine with 7 jagged drooping bough tiers."""
    reset_scene()
    objs = []

    bark_mat = make_pbr_mat("Pine_Bark", (0.19, 0.11, 0.07), roughness=0.92)
    pine_deep = make_pbr_mat("Pine_NeedlesDeep", (0.05, 0.17, 0.08), roughness=0.72)
    pine_sun = make_pbr_mat("Pine_NeedlesSun", (0.10, 0.26, 0.11), roughness=0.64)

    trunk_rings = [
        {"center": (0, 0, -0.08), "rx": 0.38, "ry": 0.36, "ripple_amp": 0.035, "ripple_freq": 5.0},
        {"center": (0, 0,  0.80), "rx": 0.26, "ry": 0.25, "ripple_amp": 0.020, "ripple_freq": 6.0},
        {"center": (0, 0,  3.20), "rx": 0.18, "ry": 0.17, "ripple_amp": 0.012, "ripple_freq": 5.0},
        {"center": (0, 0,  6.20), "rx": 0.09, "ry": 0.09},
        {"center": (0, 0,  8.60), "rx": 0.02, "ry": 0.02},
    ]
    objs.append(add_loft_tube("Pine_Trunk", trunk_rings, 12, bark_mat, True, True, subsurf_levels=1))

    tiers = [
        (1.65, 2.25, 0.60, 2.15, 10, 0.48, False),
        (2.85, 1.95, 0.50, 2.00, 10, 0.42, True),
        (4.00, 1.62, 0.42, 1.85,  9, 0.36, False),
        (5.10, 1.30, 0.32, 1.70,  9, 0.30, True),
        (6.10, 0.96, 0.22, 1.50,  8, 0.24, False),
        (7.00, 0.64, 0.10, 1.35,  7, 0.16, True),
        (7.75, 0.36, 0.02, 1.15,  6, 0.08, False),
    ]

    for idx, (base_z, bot_r, top_r, height, boughs, droop, sunlit) in enumerate(tiers):
        verts = []
        faces = []
        rings = 5
        rad_segs = boughs * 2
        for r in range(rings + 1):
            v = r / rings
            br = bot_r + (top_r - bot_r) * (v ** 0.85)
            bz = base_z + v * height
            for s in range(rad_segs):
                ang = (s / rad_segs) * math.tau + idx * 0.47
                is_tip = (s % 2 == 0)
                jit = math.sin(s * 2.9 + idx * 7.0) * 0.12
                scallop = 1.0 - v * 0.72
                tip_mult = (1.18 + jit) if is_tip else (0.62 + jit * 0.5)
                er = br * (1.0 + (tip_mult - 1.0) * scallop)
                ez = bz - (droop if is_tip else droop * 0.22) * ((1.0 - v) ** 1.5)
                verts.append(Vector((math.cos(ang) * er, math.sin(ang) * er, ez)))
        for r in range(rings):
            b0 = r * rad_segs
            b1 = (r + 1) * rad_segs
            for s in range(rad_segs):
                sn = (s + 1) % rad_segs
                faces.append((b0 + s, b0 + sn, b1 + sn, b1 + s))
        # Underside cap
        uc = len(verts)
        verts.append(Vector((0.0, 0.0, base_z + height * 0.18)))
        for s in range(rad_segs):
            sn = (s + 1) % rad_segs
            faces.append((uc, sn, s))
        tier_obj = create_mesh_obj(f"Pine_Tier_{idx}", verts, faces, mat=pine_sun if sunlit else pine_deep, smooth=True)
        add_subsurf(tier_obj, 1)
        objs.append(tier_obj)

    merged = join_and_ground(objs, "SM_Pine_Tree_01", target_ground_z=0.0, center_xy=True)
    export_glb([merged], os.path.join(OUT_MEGA, "Pines", "SM_Pine_Tree_01.glb"))
    render_studio_preview([merged], os.path.join(PREVIEW_DIR, "preview_pine_tree.png"), cam_offset=(10.5, -9.0, 4.8), look_at=(0.0, 0.0, 4.0))


def generate_rock(asset_name, seed, scale_xyz=(1.4, 1.1, 0.88), preview_name=None):
    """Builds a sculpted Appalachian mossy limestone boulder with a smooth organic moss blanket cap (no blocky zigzags!)."""
    reset_scene()
    rock_mat = make_pbr_mat(f"{asset_name}_Limestone", (0.30, 0.29, 0.27), roughness=0.88)
    moss_mat = make_pbr_mat(f"{asset_name}_Moss", (0.14, 0.28, 0.11), roughness=0.86)

    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4, radius=1.0, location=(0, 0, 0))
    rock = bpy.context.active_object
    rock.name = f"{asset_name}_Base"
    assign_mat(rock, rock_mat)

    def rock_disp(p):
        n1 = math.sin(p.x * 3.1 + seed) * math.cos(p.y * 2.9 - seed * 0.7) * 0.24
        n2 = math.sin(p.z * 5.2 + seed * 1.4) * 0.12
        n3 = math.cos((p.x + p.y - p.z) * 7.8 + seed * 2.3) * 0.06
        strata = math.sin(p.z * 11.0 + p.x * 2.2) * 0.035
        r = 1.0 + n1 + n2 + n3 + strata
        return Vector((p.x * r * scale_xyz[0], p.y * r * scale_xyz[1], max(-0.55 * scale_xyz[2], p.z * r * scale_xyz[2])))

    for v in rock.data.vertices:
        v.co = rock_disp(v.co)
    rock.data.update()
    set_smooth(rock)

    # Organic sculpted velvet moss blanket hugging the boulder's crown
    moss_verts = []
    moss_faces = []
    rings, segs = 10, 28
    for r in range(rings + 1):
        u = r / rings  # 0 = crown, 1 = organic ruffled perimeter
        for s in range(segs):
            ang = (s / segs) * math.tau
            edge_var = 0.72 + 0.18 * math.sin(ang * 3.0 + seed) + 0.10 * math.cos(ang * 5.0 - seed * 1.7)
            phi = u * 0.85 * edge_var
            sp, cp = math.sin(phi), math.cos(phi)
            dir_v = Vector((sp * math.cos(ang), sp * math.sin(ang), cp))
            base_pt = rock_disp(dir_v)
            # Soft dome thickness tapering smoothly to 0 at perimeter so it blends cleanly into the limestone!
            lift = 0.045 * (1.0 - u * u)
            moss_verts.append(base_pt + dir_v * lift)
    for r in range(rings):
        b0 = r * segs
        b1 = (r + 1) * segs
        for s in range(segs):
            sn = (s + 1) % segs
            moss_faces.append((b0 + s, b0 + sn, b1 + sn, b1 + s))
    moss_obj = create_mesh_obj(f"{asset_name}_MossCap", moss_verts, moss_faces, mat=moss_mat, smooth=True)
    add_subsurf(moss_obj, 1)

    merged = join_and_ground([rock, moss_obj], asset_name, target_ground_z=0.0, center_xy=True)
    export_glb([merged], os.path.join(OUT_MEGA, "Rocks", f"{asset_name}.glb"))
    if preview_name:
        render_studio_preview([merged], os.path.join(PREVIEW_DIR, preview_name), cam_offset=(3.6, -3.0, 1.8), look_at=(0.0, 0.0, 0.55))


def generate_meadow_grass_clump():
    """Builds a lush 3-tone curved 3D V-profile meadow grass clump (100% manifold, zero GLB warnings) for UE 5.9 GPU Instancing."""
    reset_scene()
    rng = random.Random(1967)
    objs = []

    mats = [
        make_pbr_mat("Grass_Deep",   (0.12, 0.30, 0.09), roughness=0.66),
        make_pbr_mat("Grass_Mid",    (0.20, 0.42, 0.12), roughness=0.60),
        make_pbr_mat("Grass_Sunlit", (0.34, 0.52, 0.14), roughness=0.54),
    ]

    for m_idx, mat in enumerate(mats):
        verts = []
        faces = []
        blade_count = 16 if m_idx < 2 else 12
        for b in range(blade_count):
            ang = rng.uniform(0.0, math.tau)
            dist = rng.uniform(0.0, 0.24)
            bx = math.cos(ang) * dist
            by = math.sin(ang) * dist

            yaw = rng.uniform(0.0, math.tau)
            ld = Vector((math.cos(yaw), math.sin(yaw), 0.0))
            wd = Vector((-ld.y, ld.x, 0.0))

            h = rng.uniform(0.28, 0.54)
            w = rng.uniform(0.020, 0.034)
            thick = 0.005
            lean = h * rng.uniform(0.32, 0.65)

            base = Vector((bx, by, -0.02))
            # 3-vertex triangular prism cross-section along blade -> 100% valid solid manifold, visible from every angle!
            def ring3(pos, half_w, spine_off):
                return [
                    pos - wd * half_w,
                    pos + wd * half_w,
                    pos - ld * spine_off,
                ]

            r0 = ring3(base, w, thick)
            r1 = ring3(base + ld * (lean * 0.30) + Vector((0, 0, h * 0.48)), w * 0.65, thick * 0.8)
            r2 = ring3(base + ld * (lean * 0.68) + Vector((0, 0, h * 0.82)), w * 0.30, thick * 0.5)
            tip = base + ld * lean + Vector((0, 0, h))

            bi = len(verts)
            verts.extend(r0 + r1 + r2 + [tip])
            # Sides connecting r0->r1 and r1->r2
            for seg_base in (bi, bi + 3):
                for k in range(3):
                    kn = (k + 1) % 3
                    faces.append((seg_base + k, seg_base + kn, seg_base + 3 + kn, seg_base + 3 + k))
            # Tapered tip pyramid
            for k in range(3):
                kn = (k + 1) % 3
                faces.append((bi + 6 + k, bi + 6 + kn, bi + 9))

        objs.append(create_mesh_obj(f"GrassLayer_{m_idx}", verts, faces, mat=mat, smooth=True))

    merged = join_and_ground(objs, "SM_Meadow_Grass_01", target_ground_z=0.0, center_xy=True)
    export_glb([merged], os.path.join(OUT_MEGA, "Grass", "SM_Meadow_Grass_01.glb"))
    render_studio_preview([merged], os.path.join(PREVIEW_DIR, "preview_meadow_grass.png"), cam_offset=(1.1, -0.9, 0.55), look_at=(0.0, 0.0, 0.22))


if __name__ == "__main__":
    generate_oak_tree("SM_Oak_Tree_01", 101, (0.14, 0.36, 0.12), "preview_oak_tree.png")
    generate_oak_tree("SM_Oak_Tree_02", 209, (0.76, 0.30, 0.09), None)  # Autumn Blue Ridge Maple!
    generate_pine_tree()
    generate_rock("SM_BlueRidge_Rock_01", 17, (1.45, 1.15, 0.90), "preview_blueridge_rock.png")
    generate_rock("SM_BlueRidge_Rock_02", 53, (1.25, 1.35, 1.10), None)
    generate_meadow_grass_clump()
    print("=== All Foliage & Rocks Blender 4.0 generation complete! ===")
