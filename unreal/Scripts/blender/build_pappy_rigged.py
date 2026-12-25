"""
Generates a Catmull-Clark subdivided, humanoid-rigged Pappy character SkeletalMesh + 4 baked animation loops
in FBX format ready for Unreal Engine 5.9 (Grand Theft Antique):
  - Pappy/SK_Pappy.fbx          (Rigged SkeletalMesh, 1.78m standing height, clean charcoal sweatshirt + Santa hat)
  - Pappy/Anim_Pappy_Idle.fbx   (Breathing & warm grandfather weight-shift loop)
  - Pappy/Anim_Pappy_Walk.fbx   (Brisk estate-sale stroll loop)
  - Pappy/Anim_Pappy_Run.fbx    (Energetic antique-heist jog loop)
  - Pappy/Anim_Pappy_Crouch.fbx (Stealthy HOA-sneak crouch walk loop)

Run: blender -b -P unreal/Scripts/blender/build_pappy_rigged.py
"""

import math
import os
import sys
import bpy
from mathutils import Vector, Euler

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

from blender_common import (
    reset_scene,
    ensure_dir,
    make_pbr_mat,
    assign_mat,
    set_smooth,
    add_subsurf,
    create_mesh_obj,
    add_loft_tube,
    apply_all_modifiers,
    render_studio_preview,
)

REPO_ROOT = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", ".."))
OUT_PAPPY = os.path.join(REPO_ROOT, "unreal", "RawAssets", "BlenderExports", "Pappy")
PREVIEW_DIR = os.path.join(REPO_ROOT, "unreal", "RawAssets", "BlenderPreviews")


def make_sculpted_head_mesh(name, base_z, mat):
    """Anatomically sculpted mid-70s male head facing +Y (standard Blender/Mixamo/UE SkeletalMesh front!)."""
    lat_steps = 30
    lon_steps = 40
    verts = []
    faces = []

    def gauss2d(dx, dy, sx, sy):
        return math.exp(-((dx * dx) / (2.0 * sx * sx) + (dy * dy) / (2.0 * sy * sy)))

    center_z = base_z + 0.148
    for la in range(lat_steps + 1):
        v = la / lat_steps  # 0 = crown, 1 = under-chin
        phi = v * math.pi
        sp = math.sin(phi)
        cp = math.cos(phi)
        for lo in range(lon_steps):
            u = lo / lon_steps
            # Theta = 0 faces +Y (front of character in Blender/Mixamo convention; UE rotates -90 yaw -> +X!)
            theta = (u - 0.5) * math.tau
            abs_t = abs(theta)
            ct = math.cos(theta)
            st = math.sin(theta)

            ry = 0.112  # front-back (+Y forward)
            rx = 0.095  # left-right (X)
            rz = 0.125  # vertical (Z)

            lower_t = max(0.0, min(1.0, (v - 0.50) / 0.50))
            rx *= (1.0 - lower_t * 0.25)

            if ct > 0.0:
                jaw_shelf = math.sin(max(0.0, min(1.0, (v - 0.55) / 0.40)) * math.pi)
                ry = ry * 0.96 + jaw_shelf * 0.019 * (ct ** 1.3)
            else:
                occ = gauss2d(abs_t - math.pi, v - 0.42, 0.95, 0.16)
                nape = max(0.0, min(1.0, (v - 0.60) / 0.40))
                ry *= (1.03 + occ * 0.07 - nape * 0.34)

            rx -= 0.007 * gauss2d(abs_t - 1.12, v - 0.38, 0.28, 0.10)
            rx += 0.009 * gauss2d(abs_t - 0.95, v - 0.73, 0.28, 0.09)

            p = Vector((sp * st * rx, sp * ct * ry, center_z + cp * rz))

            if ct > -0.15:
                fd = 0.0
                zd = 0.0
                # Brow ridge + glabella
                fd += 0.0105 * gauss2d(theta, v - 0.39, 0.54, 0.040)
                fd -= 0.0028 * gauss2d(theta, v - 0.40, 0.07, 0.032)
                # Orbital eye sockets
                fd -= 0.0165 * gauss2d(abs_t - 0.35, v - 0.475, 0.155, 0.050)
                # Cheekbones & laugh lines
                fd += 0.0125 * gauss2d(abs_t - 0.54, v - 0.575, 0.22, 0.068)
                fd += 0.0060 * gauss2d(abs_t - 0.33, v - 0.625, 0.13, 0.050)
                fold_t = 0.20 + max(0.0, min(1.0, (v - 0.58) / 0.18)) * 0.18
                fd -= 0.0034 * gauss2d(abs_t - fold_t, v - 0.66, 0.042, 0.065)
                # Sculpted nose bridge, tip & nostrils
                fd += 0.0145 * gauss2d(theta, v - 0.515, 0.105, 0.060)
                fd += 0.0235 * gauss2d(theta, v - 0.595, 0.115, 0.036)
                zd -= 0.0045 * gauss2d(theta, v - 0.605, 0.11, 0.030)
                fd += 0.0110 * gauss2d(abs_t - 0.145, v - 0.605, 0.065, 0.025)
                fd -= 0.0042 * gauss2d(theta, v - 0.655, 0.065, 0.024)
                # Warm friendly smile & lips
                smile_v = 0.718 - 0.022 * min(1.0, (abs_t / 0.27) ** 2)
                fd += 0.0085 * gauss2d(theta, v - (smile_v - 0.020), 0.20, 0.017)
                fd -= 0.0058 * gauss2d(theta, v - smile_v, 0.22, 0.009)
                fd += 0.0094 * gauss2d(theta, v - (smile_v + 0.022), 0.18, 0.019)
                # Chin cleft & masculine chin
                fd -= 0.0062 * gauss2d(theta, v - 0.775, 0.16, 0.022)
                fd += 0.0235 * gauss2d(theta, v - 0.845, 0.22, 0.055)
                # Forehead wisdom lines
                fd += 0.0014 * math.sin(v * 95.0) * gauss2d(theta, v - 0.295, 0.44, 0.055)

                face_dir = Vector((st * 0.45, ct, 0.0)).normalized()
                p += face_dir * fd
                p.z += zd

            verts.append(p)

    for la in range(lat_steps):
        b0 = la * lon_steps
        b1 = (la + 1) * lon_steps
        for lo in range(lon_steps):
            ln = (lo + 1) % lon_steps
            faces.append((b0 + lo, b0 + ln, b1 + ln, b1 + lo))

    obj = create_mesh_obj(name, verts, faces, mat=mat, smooth=True)
    add_subsurf(obj, 1)
    return obj


def prim_sphere(name, r, loc, scale=(1, 1, 1), mat=None, segs=18, rings=12):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segs, ring_count=rings, radius=r, location=loc)
    o = bpy.context.active_object
    o.name = name
    o.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if mat:
        assign_mat(o, mat)
    set_smooth(o)
    return o


def prim_torus(name, maj, minr, loc, rot_deg=(0, 0, 0), mat=None, maj_s=24, min_s=10):
    bpy.ops.mesh.primitive_torus_add(major_segments=maj_s, minor_segments=min_s, major_radius=maj, minor_radius=minr, location=loc)
    o = bpy.context.active_object
    o.name = name
    o.rotation_euler = Euler(tuple(math.radians(a) for a in rot_deg), 'XYZ')
    if mat:
        assign_mat(o, mat)
    set_smooth(o)
    return o


def prim_box(name, size, loc, rot_deg=(0, 0, 0), mat=None):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
    o = bpy.context.active_object
    o.name = name
    o.scale = size
    o.rotation_euler = Euler(tuple(math.radians(a) for a in rot_deg), 'XYZ')
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if mat:
        assign_mat(o, mat)
    return o


def add_weighted_part(parts_dict, bone_name, obj):
    parts_dict.setdefault(bone_name, []).append(obj)


def build_pappy_character_and_anims():
    """
    Constructs Pappy (1.78m tall, facing +Y in Blender -> -90 Yaw in UE5 = +X forward!)
    with clean charcoal sweatshirt, wire-frame glasses, salt-and-pepper hair, white mustache/goatee,
    draped Santa hat, relaxed jeans & retro sneakers, rigs him to a clean Armature, and exports SK + 4 Anim FBXs.
    """
    reset_scene()
    parts = {}

    # Locked-in Pappy PBR palette (CLEAN faded charcoal sweatshirt - NEVER dirty!)
    skin = make_pbr_mat("Pappy_Skin", (0.76, 0.56, 0.44), roughness=0.58)
    sweatshirt = make_pbr_mat("Pappy_CleanCharcoalSweatshirt", (0.20, 0.22, 0.25), roughness=0.86)
    sweatshirt_rib = make_pbr_mat("Pappy_SweatshirtRib", (0.25, 0.27, 0.30), roughness=0.88)
    undershirt = make_pbr_mat("Pappy_UndershirtWhite", (0.93, 0.93, 0.91), roughness=0.82)
    jeans = make_pbr_mat("Pappy_RelaxedJeans", (0.17, 0.30, 0.49), roughness=0.84)
    belt_leather = make_pbr_mat("Pappy_BeltLeather", (0.26, 0.13, 0.06), roughness=0.52)
    brass = make_pbr_mat("Pappy_Brass", (0.86, 0.68, 0.24), roughness=0.26, metallic=0.92)
    sneaker_white = make_pbr_mat("Pappy_SneakerWhite", (0.93, 0.93, 0.95), roughness=0.52)
    sneaker_navy = make_pbr_mat("Pappy_SneakerNavy", (0.09, 0.16, 0.36), roughness=0.60)
    sneaker_sole = make_pbr_mat("Pappy_SneakerSole", (0.22, 0.23, 0.25), roughness=0.82)
    hair_dark = make_pbr_mat("Pappy_HairSaltDark", (0.32, 0.34, 0.37), roughness=0.78)
    hair_silver = make_pbr_mat("Pappy_HairSilver", (0.68, 0.70, 0.73), roughness=0.72)
    white_beard = make_pbr_mat("Pappy_WhiteBeard", (0.94, 0.94, 0.96), roughness=0.74)
    eye_sclera = make_pbr_mat("Pappy_EyeSclera", (0.95, 0.94, 0.91), roughness=0.14, coat=1.0)
    eye_iris = make_pbr_mat("Pappy_EyeIris", (0.22, 0.42, 0.52), roughness=0.12, coat=1.0)
    eye_pupil = make_pbr_mat("Pappy_EyePupil", (0.03, 0.04, 0.05), roughness=0.08, coat=1.0)
    wire_gold = make_pbr_mat("Pappy_WireFrameGold", (0.82, 0.71, 0.44), roughness=0.18, metallic=0.95)
    santa_red = make_pbr_mat("Pappy_SantaRed", (0.68, 0.07, 0.09), roughness=0.82)
    santa_fleece = make_pbr_mat("Pappy_SantaFleece", (0.95, 0.94, 0.92), roughness=0.92)

    # --- 1. PELVIS & BELT ---
    pelvis_rings = [
        {"center": (0, 0, 0.84), "rx": 0.185, "ry": 0.135},
        {"center": (0, 0, 0.92), "rx": 0.195, "ry": 0.145},
        {"center": (0, 0, 0.98), "rx": 0.188, "ry": 0.140},
    ]
    add_weighted_part(parts, "Pelvis", add_loft_tube("Pappy_Pelvis", pelvis_rings, 18, jeans, True, True, 1))
    add_weighted_part(parts, "Pelvis", prim_torus("Pappy_Belt", 0.182, 0.018, (0, 0, 0.955), (0, 0, 0), belt_leather))
    add_weighted_part(parts, "Pelvis", prim_box("Pappy_Buckle", (0.055, 0.026, 0.042), (0, 0.165, 0.955), (0, 0, 0), brass))

    # --- 2. SPINE & CHEST (CLEAN LOOSE FADED CHARCOAL CREWNECK SWEATSHIRT!) ---
    torso_rings = [
        {"center": (0,  0.005, 0.94), "rx": 0.205, "ry": 0.155, "ripple_amp": 0.005, "ripple_freq": 5.0},
        {"center": (0,  0.012, 1.06), "rx": 0.218, "ry": 0.172, "ripple_amp": 0.006, "ripple_freq": 4.0, "ripple_phase": 1.1},
        {"center": (0,  0.010, 1.22), "rx": 0.228, "ry": 0.168, "ripple_amp": 0.005, "ripple_freq": 5.0, "ripple_phase": 2.2},
        {"center": (0,  0.004, 1.38), "rx": 0.238, "ry": 0.148, "ripple_amp": 0.004, "ripple_freq": 4.0, "ripple_phase": 3.0},
        {"center": (0,  0.002, 1.44), "rx": 0.115, "ry": 0.095},
    ]
    add_weighted_part(parts, "Spine", add_loft_tube("Pappy_Sweatshirt", torso_rings, 22, sweatshirt, True, True, 2))
    # Ribbed waist hem, crewneck collar & crisp white undershirt peek!
    add_weighted_part(parts, "Spine", prim_torus("Pappy_SweatHem", 0.196, 0.022, (0, 0.005, 0.945), (0, 0, 0), sweatshirt_rib))
    add_weighted_part(parts, "Chest", prim_torus("Pappy_CrewCollar", 0.092, 0.019, (0, 0.006, 1.435), (6, 0, 0), sweatshirt_rib))
    add_weighted_part(parts, "Chest", prim_torus("Pappy_WhiteUndershirt", 0.080, 0.012, (0, 0.008, 1.446), (6, 0, 0), undershirt))

    # --- 3. NECK & SCULPTED MID-70S HEAD ---
    neck_rings = [
        {"center": (0, 0.005, 1.42), "rx": 0.064, "ry": 0.064},
        {"center": (0, 0.008, 1.52), "rx": 0.056, "ry": 0.056},
    ]
    add_weighted_part(parts, "Neck", add_loft_tube("Pappy_Neck", neck_rings, 14, skin, True, True, 1))

    head_base_z = 1.46
    add_weighted_part(parts, "Head", make_sculpted_head_mesh("Pappy_Head", head_base_z, skin))

    # Ears, recessed living eyes, eyebrows, OPEN wire-frame glasses & sweeping mustache wings
    for side in (-1.0, 1.0):
        sx = side * 0.033
        # Ear
        add_weighted_part(parts, "Head", prim_sphere(f"Pappy_Ear_{side}", 0.026, (side * 0.094, -0.004, head_base_z + 0.152), (0.42, 0.85, 1.25), skin))
        # Recessed living eye (sclera + iris + pupil)
        add_weighted_part(parts, "Head", prim_sphere(f"Pappy_Sclera_{side}", 0.0145, (sx, 0.095, head_base_z + 0.158), (1.0, 0.88, 0.96), eye_sclera))
        add_weighted_part(parts, "Head", prim_sphere(f"Pappy_Iris_{side}",   0.0080, (sx, 0.104, head_base_z + 0.158), (1.0, 0.58, 1.0),  eye_iris))
        add_weighted_part(parts, "Head", prim_sphere(f"Pappy_Pupil_{side}",  0.0042, (sx, 0.107, head_base_z + 0.158), (1.0, 0.50, 1.0),  eye_pupil))
        # Expressive silver-gray brow
        add_weighted_part(parts, "Head", prim_box(f"Pappy_Brow_{side}", (0.036, 0.011, 0.010), (sx, 0.106, head_base_z + 0.186), (0, side * 6, side * 5), hair_silver))
        # OPEN brushed-gold wire-frame spectacles (NO opaque glass disk!)
        add_weighted_part(parts, "Head", prim_torus(f"Pappy_GlassRim_{side}", 0.027, 0.0024, (side * 0.036, 0.125, head_base_z + 0.158), (90, 0, side * 6), wire_gold))
        add_weighted_part(parts, "Head", prim_box(f"Pappy_GlassArm_{side}", (0.0038, 0.115, 0.0038), (side * 0.080, 0.062, head_base_z + 0.160), (0, 0, side * -12), wire_gold))
        # Sweeping white mustache wing
        m_rings = [
            {"center": (side * 0.003, 0.113, head_base_z + 0.088), "rx": 0.011, "ry": 0.010},
            {"center": (side * 0.026, 0.107, head_base_z + 0.081), "rx": 0.0095, "ry": 0.009},
            {"center": (side * 0.042, 0.092, head_base_z + 0.068), "rx": 0.004, "ry": 0.004},
        ]
        add_weighted_part(parts, "Head", add_loft_tube(f"Pappy_Mustache_{side}", m_rings, 10, white_beard, True, True, 1))

    # Nose bridge wire of glasses
    add_weighted_part(parts, "Head", prim_box("Pappy_GlassBridge", (0.020, 0.004, 0.004), (0.0, 0.126, head_base_z + 0.163), (0, 0, 0), wire_gold))

    # Sculpted white goatee
    goatee_rings = [
        {"center": (0, 0.097, head_base_z + 0.052), "rx": 0.030, "ry": 0.019},
        {"center": (0, 0.099, head_base_z + 0.032), "rx": 0.031, "ry": 0.021},
        {"center": (0, 0.086, head_base_z + 0.010), "rx": 0.015, "ry": 0.011},
    ]
    add_weighted_part(parts, "Head", add_loft_tube("Pappy_Goatee", goatee_rings, 12, white_beard, True, True, 1))

    # Layered scruffy salt-and-pepper hair locks & sideburns around sides and back
    for i in range(16):
        ang = math.radians(74.0 + (i / 15.0) * 212.0)  # around left/back/right (0 = +Y front)
        hx = math.sin(ang) * 0.096
        hy = math.cos(ang) * 0.102
        hmat = hair_dark if (i % 2 == 0) else hair_silver
        add_weighted_part(parts, "Head", prim_sphere(f"Pappy_HairLock_{i}", 0.024, (hx, hy, head_base_z + 0.180), (0.95, 0.95, 1.55), hmat))

    # Draped plush red-and-white fleece Santa hat + fluffy pom-pom
    hat_z = head_base_z + 0.222
    add_weighted_part(parts, "Head", prim_torus("Pappy_SantaCuff", 0.100, 0.025, (0, 0.008, hat_z + 0.004), (-9, 0, 0), santa_fleece))
    hat_rings = [
        {"center": ( 0.000,  0.006, hat_z + 0.012), "rx": 0.096, "ry": 0.100, "roll_deg": -9,  "ripple_amp": 0.004},
        {"center": ( 0.012, -0.018, hat_z + 0.085), "rx": 0.082, "ry": 0.085, "roll_deg": -22, "pitch_deg": -10, "ripple_amp": 0.006},
        {"center": ( 0.042, -0.062, hat_z + 0.148), "rx": 0.058, "ry": 0.060, "roll_deg": -44, "pitch_deg": -18, "ripple_amp": 0.005},
        {"center": ( 0.098, -0.115, hat_z + 0.170), "rx": 0.034, "ry": 0.036, "roll_deg": -72, "pitch_deg": -20},
        {"center": ( 0.152, -0.158, hat_z + 0.140), "rx": 0.012, "ry": 0.012, "roll_deg": -102, "pitch_deg": -14},
    ]
    add_weighted_part(parts, "Head", add_loft_tube("Pappy_SantaCrown", hat_rings, 18, santa_red, True, True, 2))
    add_weighted_part(parts, "Head", prim_sphere("Pappy_SantaPomPom", 0.036, (0.168, -0.172, hat_z + 0.125), (1, 1, 1), santa_fleece))

    # --- 4. CONTINUOUS SEAMLESS ARMS (LOOSE RELAXED A-POSE SWEATSHIRT SLEEVES + HANDS) ---
    blended_meshes = []  # list of (obj, [(bone_name, weight_fn), ...])
    for side, sfx in ((-1.0, "L"), (1.0, "R")):
        sh_in = Vector((side * 0.175, 0.0, 1.355))
        sh = Vector((side * 0.228, 0.0, 1.345))
        el = Vector((side * 0.345, -0.010, 1.11))
        wr = Vector((side * 0.435,  0.020, 0.89))

        arm_rings = [
            {"center": sh_in,            "rx": 0.088, "ry": 0.086},
            {"center": sh,               "rx": 0.082, "ry": 0.080, "ripple_amp": 0.004},
            {"center": sh.lerp(el, 0.50),"rx": 0.070, "ry": 0.068, "ripple_amp": 0.005, "ripple_phase": 1.2},
            {"center": el,               "rx": 0.062, "ry": 0.060, "ripple_amp": 0.004, "ripple_phase": 2.3},
            {"center": el.lerp(wr, 0.52),"rx": 0.054, "ry": 0.052, "ripple_amp": 0.004, "ripple_phase": 3.1},
            {"center": wr,               "rx": 0.042, "ry": 0.041},
        ]
        arm_obj = add_loft_tube(f"Pappy_Sleeve_{sfx}", arm_rings, 16, sweatshirt, True, True, 2)
        blended_meshes.append((arm_obj, "ARM", sfx, sh.z, el.z, wr.z))

        # Ribbed wrist cuff + sculpted hand with thumb
        add_weighted_part(parts, f"ForeArm_{sfx}", prim_sphere(f"Pappy_Cuff_{sfx}", 0.044, wr, (1.0, 1.0, 0.65), sweatshirt_rib))
        hand_c = wr + Vector((side * 0.022, 0.012, -0.052))
        add_weighted_part(parts, f"Hand_{sfx}", prim_sphere(f"Pappy_Hand_{sfx}", 0.042, hand_c, (0.72, 0.95, 1.32), skin))
        thumb_c = hand_c + Vector((-side * 0.024, 0.030, 0.008))
        add_weighted_part(parts, f"Hand_{sfx}", prim_sphere(f"Pappy_Thumb_{sfx}", 0.016, thumb_c, (0.85, 1.45, 0.85), skin))

    # --- 5. CONTINUOUS SEAMLESS RELAXED BLUE JEANS LEGS & RETRO WHITE/NAVY SNEAKERS ---
    for side, sfx in ((-1.0, "L"), (1.0, "R")):
        hip_top = Vector((side * 0.104, 0.0, 0.93))
        hip = Vector((side * 0.105, 0.0, 0.86))
        knee = Vector((side * 0.108, 0.012, 0.50))
        ankle = Vector((side * 0.108, -0.005, 0.095))

        leg_rings = [
            {"center": hip_top,            "rx": 0.104, "ry": 0.110},
            {"center": hip,                "rx": 0.099, "ry": 0.105, "ripple_amp": 0.004},
            {"center": hip.lerp(knee, 0.50),"rx": 0.090, "ry": 0.094, "ripple_amp": 0.005, "ripple_phase": 1.0},
            {"center": knee,               "rx": 0.083, "ry": 0.085, "ripple_amp": 0.005, "ripple_phase": 2.0},
            {"center": knee.lerp(ankle, 0.50),"rx": 0.077, "ry": 0.079, "ripple_amp": 0.004, "ripple_phase": 2.6},
            {"center": ankle,              "rx": 0.072, "ry": 0.074, "ripple_amp": 0.003, "ripple_phase": 3.4},
        ]
        leg_obj = add_loft_tube(f"Pappy_JeanLeg_{sfx}", leg_rings, 18, jeans, True, True, 2)
        blended_meshes.append((leg_obj, "LEG", sfx, hip.z, knee.z, ankle.z))

        # Sculpted white & navy retro dad sneaker
        foot_base = Vector((side * 0.108, 0.045, 0.048))
        add_weighted_part(parts, f"Foot_{sfx}", prim_sphere(f"Pappy_ShoeUpper_{sfx}", 0.062, foot_base, (0.90, 2.05, 0.85), sneaker_white))
        add_weighted_part(parts, f"Foot_{sfx}", prim_box(f"Pappy_ShoeSole_{sfx}", (0.106, 0.255, 0.026), (side * 0.108, 0.045, 0.013), (0, 0, 0), sneaker_sole))
        add_weighted_part(parts, f"Foot_{sfx}", prim_box(f"Pappy_ShoeStripe_{sfx}", (0.114, 0.048, 0.028), (side * 0.108, 0.050, 0.052), (0, 0, 0), sneaker_navy))

    # --- 6. APPLY MODIFIERS, ASSIGN SMOOTH VERTEX WEIGHTS PER BONE, & JOIN INTO SINGLE SKELETAL MESH ---
    all_mesh_objs = []
    for bone_name, obj_list in parts.items():
        apply_all_modifiers(obj_list)
        for o in obj_list:
            vg = o.vertex_groups.new(name=bone_name)
            vg.add(list(range(len(o.data.vertices))), 1.0, 'REPLACE')
            all_mesh_objs.append(o)

    def smoothstep(edge0, edge1, x):
        t = max(0.0, min(1.0, (x - edge0) / (edge1 - edge0)))
        return t * t * (3.0 - 2.0 * t)

    for o, kind, sfx, top_z, mid_z, bot_z in blended_meshes:
        apply_all_modifiers([o])
        if kind == "ARM":
            vg_chest = o.vertex_groups.new(name="Chest")
            vg_up = o.vertex_groups.new(name=f"UpperArm_{sfx}")
            vg_lo = o.vertex_groups.new(name=f"ForeArm_{sfx}")
            for v in o.data.vertices:
                z = v.co.z
                # Smooth elbow blend across +/- 4.5cm around elbow Z
                w_lo = 1.0 - smoothstep(mid_z - 0.045, mid_z + 0.045, z)
                # Smooth shoulder blend near inner torso X
                w_chest = 1.0 - smoothstep(0.185, 0.235, abs(v.co.x))
                w_up = max(0.0, 1.0 - w_lo - w_chest)
                tot = w_chest + w_up + w_lo
                if tot > 1e-5:
                    if w_chest > 0.001:
                        vg_chest.add([v.index], w_chest / tot, 'REPLACE')
                    if w_up > 0.001:
                        vg_up.add([v.index], w_up / tot, 'REPLACE')
                    if w_lo > 0.001:
                        vg_lo.add([v.index], w_lo / tot, 'REPLACE')
        else:
            vg_pelv = o.vertex_groups.new(name="Pelvis")
            vg_th = o.vertex_groups.new(name=f"Thigh_{sfx}")
            vg_sh = o.vertex_groups.new(name=f"Shin_{sfx}")
            for v in o.data.vertices:
                z = v.co.z
                w_sh = 1.0 - smoothstep(mid_z - 0.055, mid_z + 0.055, z)
                w_pelv = smoothstep(top_z - 0.02, top_z + 0.055, z)
                w_th = max(0.0, 1.0 - w_sh - w_pelv)
                tot = w_pelv + w_th + w_sh
                if tot > 1e-5:
                    if w_pelv > 0.001:
                        vg_pelv.add([v.index], w_pelv / tot, 'REPLACE')
                    if w_th > 0.001:
                        vg_th.add([v.index], w_th / tot, 'REPLACE')
                    if w_sh > 0.001:
                        vg_sh.add([v.index], w_sh / tot, 'REPLACE')
        all_mesh_objs.append(o)

    bpy.ops.object.select_all(action='DESELECT')
    for o in all_mesh_objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = all_mesh_objs[0]
    bpy.ops.object.join()
    pappy_mesh = bpy.context.view_layer.objects.active
    pappy_mesh.name = "SK_Pappy_Mesh"
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    set_smooth(pappy_mesh)

    # --- 7. BUILD CLEAN HUMANOID ARMATURE ---
    arm_data = bpy.data.armatures.new("SK_Pappy_Skeleton")
    arm_obj = bpy.data.objects.new("Armature", arm_data)
    bpy.context.collection.objects.link(arm_obj)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode='EDIT')

    eb = arm_data.edit_bones
    bone_defs = [
        ("Pelvis",     None,        (0.0, 0.0, 0.90),  (0.0, 0.0, 1.02)),
        ("Spine",      "Pelvis",    (0.0, 0.0, 1.02),  (0.0, 0.0, 1.24)),
        ("Chest",      "Spine",     (0.0, 0.0, 1.24),  (0.0, 0.0, 1.43)),
        ("Neck",       "Chest",     (0.0, 0.0, 1.43),  (0.0, 0.0, 1.50)),
        ("Head",       "Neck",      (0.0, 0.0, 1.50),  (0.0, 0.0, 1.76)),
        ("UpperArm_L", "Chest",     (-0.228, 0.0, 1.345), (-0.345, -0.01, 1.11)),
        ("ForeArm_L",  "UpperArm_L",(-0.345, -0.01, 1.11), (-0.435, 0.02, 0.89)),
        ("Hand_L",     "ForeArm_L", (-0.435, 0.02, 0.89), (-0.460, 0.03, 0.80)),
        ("UpperArm_R", "Chest",     ( 0.228, 0.0, 1.345), ( 0.345, -0.01, 1.11)),
        ("ForeArm_R",  "UpperArm_R",( 0.345, -0.01, 1.11), ( 0.435, 0.02, 0.89)),
        ("Hand_R",     "ForeArm_R", ( 0.435, 0.02, 0.89), ( 0.460, 0.03, 0.80)),
        ("Thigh_L",    "Pelvis",    (-0.105, 0.0, 0.90), (-0.108, 0.012, 0.50)),
        ("Shin_L",     "Thigh_L",   (-0.108, 0.012, 0.50), (-0.108, -0.005, 0.11)),
        ("Foot_L",     "Shin_L",    (-0.108, -0.005, 0.11), (-0.108, 0.14, 0.03)),
        ("Thigh_R",    "Pelvis",    ( 0.105, 0.0, 0.90), ( 0.108, 0.012, 0.50)),
        ("Shin_R",     "Thigh_R",   ( 0.108, 0.012, 0.50), ( 0.108, -0.005, 0.11)),
        ("Foot_R",     "Shin_R",    ( 0.108, -0.005, 0.11), ( 0.108, 0.14, 0.03)),
    ]
    created_bones = {}
    for bname, parent_name, head, tail in bone_defs:
        b = eb.new(bname)
        b.head = Vector(head)
        b.tail = Vector(tail)
        if parent_name:
            b.parent = created_bones[parent_name]
        created_bones[bname] = b

    bpy.ops.object.mode_set(mode='OBJECT')

    # Parent mesh to Armature with Armature modifier
    pappy_mesh.parent = arm_obj
    arm_mod = pappy_mesh.modifiers.new(name="Armature", type='ARMATURE')
    arm_mod.object = arm_obj

    # Render full-body studio preview of Pappy head-to-toe (Santa hat pom-pom down to retro sneakers!)
    render_studio_preview([pappy_mesh], os.path.join(PREVIEW_DIR, "preview_pappy_rigged.png"), cam_offset=(0.90, 3.25, 1.10), look_at=(0.0, 0.0, 0.94))

    # --- 8. EXPORT BASE SKELETAL MESH (SK_Pappy.fbx) ---
    ensure_dir(OUT_PAPPY)
    bpy.ops.object.select_all(action='DESELECT')
    arm_obj.select_set(True)
    pappy_mesh.select_set(True)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.export_scene.fbx(
        filepath=os.path.join(OUT_PAPPY, "SK_Pappy.fbx"),
        use_selection=True,
        object_types={'ARMATURE', 'MESH'},
        use_mesh_modifiers=True,
        add_leaf_bones=False,
        bake_anim=False,
        primary_bone_axis='Y',
        secondary_bone_axis='X',
        axis_forward='-Y',
        axis_up='Z',
        mesh_smooth_type='FACE',
    )
    print(f"[Blender Export] Wrote SK_Pappy.fbx -> {OUT_PAPPY}")

    # --- 9. BAKE & EXPORT 4 SMOOTH PROCEDURAL SKELETAL ANIMATION LOOPS ---
    scene = bpy.context.scene
    scene.render.fps = 30

    def export_anim_loop(anim_name, num_frames, pose_fn):
        if arm_obj.animation_data:
            arm_obj.animation_data_clear()
        action = bpy.data.actions.new(name=anim_name)
        arm_obj.animation_data_create()
        arm_obj.animation_data.action = action

        scene.frame_start = 1
        scene.frame_end = num_frames

        bpy.context.view_layer.objects.active = arm_obj
        bpy.ops.object.mode_set(mode='POSE')
        for pb in arm_obj.pose.bones:
            pb.rotation_mode = 'XYZ'

        for f in range(1, num_frames + 1):
            scene.frame_set(f)
            phase = ((f - 1) / float(num_frames)) * math.tau
            # Reset all pose bones
            for pb in arm_obj.pose.bones:
                pb.location = (0.0, 0.0, 0.0)
                pb.rotation_euler = (0.0, 0.0, 0.0)
            pose_fn(arm_obj.pose.bones, phase)
            for pb in arm_obj.pose.bones:
                pb.keyframe_insert(data_path="rotation_euler", frame=f)
                if pb.name == "Pelvis":
                    pb.keyframe_insert(data_path="location", frame=f)

        bpy.ops.object.mode_set(mode='OBJECT')
        bpy.ops.object.select_all(action='DESELECT')
        arm_obj.select_set(True)
        bpy.context.view_layer.objects.active = arm_obj
        out_fbx = os.path.join(OUT_PAPPY, f"{anim_name}.fbx")
        bpy.ops.export_scene.fbx(
            filepath=out_fbx,
            use_selection=True,
            object_types={'ARMATURE'},
            add_leaf_bones=False,
            bake_anim=True,
            bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False,
            primary_bone_axis='Y',
            secondary_bone_axis='X',
            axis_forward='-Y',
            axis_up='Z',
        )
        print(f"[Blender Export] Wrote {anim_name}.fbx")

    def rot(pb, x_deg=0.0, y_deg=0.0, z_deg=0.0):
        pb.rotation_euler = (math.radians(x_deg), math.radians(y_deg), math.radians(z_deg))

    # 1. Idle (warm breathing & grandfather weight-shift, relaxed arms)
    def pose_idle(bones, ph):
        s = math.sin(ph)
        c = math.cos(ph)
        bones["Pelvis"].location = (s * 0.008, 0.0, c * 0.006)
        rot(bones["Spine"], x_deg=s * 1.5, y_deg=c * 1.2)
        rot(bones["Chest"], x_deg=s * 2.0)
        rot(bones["Head"], x_deg=-s * 1.5, z_deg=math.sin(ph * 0.5) * 4.5)
        rot(bones["UpperArm_L"], z_deg=-24.0 + s * 1.5, x_deg=4.0)
        rot(bones["UpperArm_R"], z_deg= 24.0 - s * 1.5, x_deg=4.0)
        rot(bones["ForeArm_L"], x_deg=-14.0)
        rot(bones["ForeArm_R"], x_deg=-14.0)

    # 2. Walk (natural brisk grandfather stride)
    def pose_walk(bones, ph):
        s = math.sin(ph)
        c = math.cos(ph)
        bob = abs(s) * 0.028
        bones["Pelvis"].location = (0.0, 0.0, bob)
        rot(bones["Pelvis"], z_deg=s * 6.0)
        rot(bones["Spine"], x_deg=4.0, z_deg=-s * 8.0)
        rot(bones["Head"], x_deg=-3.0, z_deg=s * 4.0)
        # Legs alternating
        rot(bones["Thigh_L"], x_deg= s * 28.0)
        rot(bones["Shin_L"],  x_deg=max(0.0, -c) * 34.0 + 6.0)
        rot(bones["Foot_L"],  x_deg=-s * 12.0)
        rot(bones["Thigh_R"], x_deg=-s * 28.0)
        rot(bones["Shin_R"],  x_deg=max(0.0,  c) * 34.0 + 6.0)
        rot(bones["Foot_R"],  x_deg= s * 12.0)
        # Opposite arm swing
        rot(bones["UpperArm_L"], z_deg=-22.0, x_deg=-s * 26.0)
        rot(bones["ForeArm_L"],  x_deg=-18.0 - max(0.0, -s) * 14.0)
        rot(bones["UpperArm_R"], z_deg= 22.0, x_deg= s * 26.0)
        rot(bones["ForeArm_R"],  x_deg=-18.0 - max(0.0,  s) * 14.0)

    # 3. Run (energetic estate-sale power-jog!)
    def pose_run(bones, ph):
        s = math.sin(ph)
        c = math.cos(ph)
        bob = abs(s) * 0.055
        bones["Pelvis"].location = (0.0, 0.0, bob)
        rot(bones["Pelvis"], z_deg=s * 10.0)
        rot(bones["Spine"], x_deg=11.0, z_deg=-s * 14.0)
        rot(bones["Head"], x_deg=-8.0)
        rot(bones["Thigh_L"], x_deg= s * 46.0)
        rot(bones["Shin_L"],  x_deg=max(0.0, -c) * 62.0 + 12.0)
        rot(bones["Thigh_R"], x_deg=-s * 46.0)
        rot(bones["Shin_R"],  x_deg=max(0.0,  c) * 62.0 + 12.0)
        rot(bones["UpperArm_L"], z_deg=-20.0, x_deg=-s * 44.0)
        rot(bones["ForeArm_L"],  x_deg=-52.0)
        rot(bones["UpperArm_R"], z_deg= 20.0, x_deg= s * 44.0)
        rot(bones["ForeArm_R"],  x_deg=-52.0)

    # 4. Crouch (stealthy HOA-sneak crouch walk!)
    def pose_crouch(bones, ph):
        s = math.sin(ph)
        c = math.cos(ph)
        bones["Pelvis"].location = (0.0, 0.0, -0.22 + abs(s) * 0.018)
        rot(bones["Spine"], x_deg=20.0, z_deg=-s * 6.0)
        rot(bones["Head"], x_deg=-16.0)
        rot(bones["Thigh_L"], x_deg=-34.0 + s * 20.0)
        rot(bones["Shin_L"],  x_deg= 58.0 + max(0.0, -c) * 20.0)
        rot(bones["Thigh_R"], x_deg=-34.0 - s * 20.0)
        rot(bones["Shin_R"],  x_deg= 58.0 + max(0.0,  c) * 20.0)
        rot(bones["UpperArm_L"], z_deg=-18.0, x_deg=-16.0 - s * 14.0)
        rot(bones["ForeArm_L"],  x_deg=-34.0)
        rot(bones["UpperArm_R"], z_deg= 18.0, x_deg=-16.0 + s * 14.0)
        rot(bones["ForeArm_R"],  x_deg=-34.0)

    export_anim_loop("Anim_Pappy_Idle",   60, pose_idle)
    export_anim_loop("Anim_Pappy_Walk",   30, pose_walk)
    export_anim_loop("Anim_Pappy_Run",    22, pose_run)
    export_anim_loop("Anim_Pappy_Crouch", 34, pose_crouch)
    print("=== Rigged Pappy + 4 Animations Blender 4.0 generation complete! ===")


if __name__ == "__main__":
    build_pappy_character_and_anims()
