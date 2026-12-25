"""
Generates high-detail Catmull-Clark subdivided, PBR-shaded 1967 VW Beetle and 1965 Split-Window VW Bus
GLB assets for Unreal Engine 5.9 (Grand Theft Antique) plus Cycles studio preview renders.

Run: blender -b -P unreal/Scripts/blender/build_vw_vehicles.py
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
    make_pbr_mat,
    assign_mat,
    set_smooth,
    add_subsurf,
    add_bevel,
    create_mesh_obj,
    join_and_ground,
    export_glb,
    render_studio_preview,
)

REPO_ROOT = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", ".."))
OUT_VEHICLES = os.path.join(REPO_ROOT, "unreal", "RawAssets", "BlenderExports", "Vehicles")
PREVIEW_DIR = os.path.join(REPO_ROOT, "unreal", "RawAssets", "BlenderPreviews")


def make_box(name, size, loc, rot_deg=(0, 0, 0), mat=None, bevel_w=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = (size[0], size[1], size[2])
    obj.rotation_euler = Euler(tuple(math.radians(a) for a in rot_deg), 'XYZ')
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if mat:
        assign_mat(obj, mat)
    if bevel_w > 0.0:
        add_bevel(obj, bevel_w, 2)
        set_smooth(obj)
    return obj


def make_cyl(name, radius, depth, loc, rot_deg=(0, 0, 0), verts=28, mat=None):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=radius, depth=depth, location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.rotation_euler = Euler(tuple(math.radians(a) for a in rot_deg), 'XYZ')
    if mat:
        assign_mat(obj, mat)
    set_smooth(obj)
    return obj


def make_sphere(name, radius, loc, scale=(1, 1, 1), segs=24, rings=16, mat=None):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segs, ring_count=rings, radius=radius, location=loc)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if mat:
        assign_mat(obj, mat)
    set_smooth(obj)
    return obj


def make_torus(name, major_r, minor_r, loc, rot_deg=(0, 0, 0), major_segs=32, minor_segs=14, mat=None):
    bpy.ops.mesh.primitive_torus_add(
        major_segments=major_segs,
        minor_segments=minor_segs,
        major_radius=major_r,
        minor_radius=minor_r,
        location=loc,
    )
    obj = bpy.context.active_object
    obj.name = name
    obj.rotation_euler = Euler(tuple(math.radians(a) for a in rot_deg), 'XYZ')
    if mat:
        assign_mat(obj, mat)
    set_smooth(obj)
    return obj


def make_variable_hull(name, stations, ring_pts=28, mat=None, subsurf_levels=2, cap_ends=True, super_exp=0.72):
    """
    Lofts a smooth automotive body shell across longitudinal stations along X (+X = front).
    Each station: (x, bot_z, top_z, bot_hy, mid_hy, top_hy, crown_z, bow_x)
    """
    verts = []
    faces = []
    n_st = len(stations)

    for st in stations:
        x, bot_z, top_z, bot_hy, mid_hy, top_hy, crown_z, bow_x = st
        mid_z = 0.5 * (bot_z + top_z)
        half_z = max(0.01, 0.5 * (top_z - bot_z))
        for p in range(ring_pts):
            t = p / ring_pts
            ang = t * math.tau
            sin_a = math.sin(ang)
            cos_a = -math.cos(ang)  # -1 bottom, 0 mid, +1 top
            abs_s = abs(sin_a)
            sign_s = 1.0 if sin_a >= 0.0 else -1.0

            if cos_a < 0.0:
                u = -cos_a
                hy = mid_hy + (bot_hy - mid_hy) * (u * u)
            else:
                u = cos_a
                hy = mid_hy + (top_hy - mid_hy) * (u ** 1.45)

            sh_sin = sign_s * (abs_s ** super_exp)
            sh_cos = (1.0 if cos_a >= 0.0 else -1.0) * (abs(cos_a) ** super_exp)

            y = sh_sin * hy
            z = mid_z + sh_cos * half_z
            center_w = max(0.0, 1.0 - abs_s * abs_s)
            if cos_a > 0.0:
                z += crown_z * center_w * cos_a
            vx = x + bow_x * center_w
            verts.append(Vector((vx, y, z)))

    for r in range(n_st - 1):
        b0 = r * ring_pts
        b1 = (r + 1) * ring_pts
        for p in range(ring_pts):
            pn = (p + 1) % ring_pts
            faces.append((b0 + p, b0 + pn, b1 + pn, b1 + p))

    if cap_ends:
        st0 = stations[0]
        c0 = len(verts)
        verts.append(Vector((st0[0] + st0[7], 0.0, 0.5 * (st0[1] + st0[2]))))
        for p in range(ring_pts):
            pn = (p + 1) % ring_pts
            faces.append((c0, pn, p))
        stn = stations[-1]
        cn = len(verts)
        verts.append(Vector((stn[0] + stn[7], 0.0, 0.5 * (stn[1] + stn[2]))))
        base = (n_st - 1) * ring_pts
        for p in range(ring_pts):
            pn = (p + 1) % ring_pts
            faces.append((cn, base + p, base + pn))

    obj = create_mesh_obj(name, verts, faces, mat=mat, smooth=True)
    if subsurf_levels > 0:
        add_subsurf(obj, subsurf_levels)
    return obj


def make_teardrop_fender(name, wx, wz, arch_r, out_front, out_top, out_rear, inner_y, outer_y, side, segs=22, mat=None):
    """Builds a smooth Catmull-Clark subdivided classic VW teardrop wheel-arch fender with true circular wheel cutout."""
    verts = []
    faces = []
    prof_pts = 5
    thick_y = max(0.02, outer_y - inner_y)

    for i in range(segs + 1):
        u = i / segs
        ang = math.radians(-12.0 + 204.0 * u)
        ca = math.cos(ang)
        sa = math.sin(ang)

        out_r = out_top + ((out_front if ca >= 0.0 else out_rear) - out_top) * (ca * ca)
        tip_tuck = 1.0 - 0.16 * (ca * ca)
        eff_out_y = inner_y + thick_y * tip_tuck
        eff_mid_y = inner_y + thick_y * (0.54 * tip_tuck)

        r0 = arch_r
        r1 = arch_r + 0.028
        r2 = r1 + (out_r - r1) * 0.58
        r3 = out_r
        r4 = r1 + (out_r - r1) * 0.88

        pts = [
            Vector((wx + ca * r0, side * (inner_y + 0.01), wz + sa * r0)),
            Vector((wx + ca * r1, side * eff_out_y, wz + sa * r1)),
            Vector((wx + ca * r2, side * (eff_out_y + 0.015), wz + sa * r2)),
            Vector((wx + ca * r3, side * eff_mid_y, wz + sa * r3)),
            Vector((wx + ca * r4, side * (inner_y - 0.025), wz + sa * r4)),
        ]
        verts.extend(pts)

    for i in range(segs):
        ra = i * prof_pts
        rb = (i + 1) * prof_pts
        for p in range(prof_pts - 1):
            faces.append((ra + p, ra + p + 1, rb + p + 1, rb + p))
        faces.append((ra + 4, ra + 0, rb + 0, rb + 4))

    for base in (0, segs * prof_pts):
        faces.append((base + 0, base + 1, base + 2, base + 3))
        faces.append((base + 0, base + 3, base + 4))

    obj = create_mesh_obj(name, verts, faces, mat=mat, smooth=True)
    add_subsurf(obj, 2)
    return obj


def make_wheel_arch_eyebrow(name, wx, wz, arch_r, tube_r, side_y, side, segs=18, mat=None):
    """Builds a clean upper 190-degree wheel-arch flare eyebrow (NO full 360-degree ring hitting the ground!)."""
    verts = []
    faces = []
    ring_s = 10
    for i in range(segs + 1):
        ang = math.radians(-8.0 + 196.0 * (i / segs))
        ca, sa = math.cos(ang), math.sin(ang)
        center = Vector((wx + ca * arch_r, side * side_y, wz + sa * arch_r))
        rad_dir = Vector((ca, 0.0, sa))
        lat_dir = Vector((0.0, side, 0.0))
        for j in range(ring_s):
            phi = (j / ring_s) * math.tau
            pt = center + rad_dir * (math.cos(phi) * tube_r) + lat_dir * (math.sin(phi) * tube_r * 1.35)
            verts.append(pt)
    for i in range(segs):
        b0 = i * ring_s
        b1 = (i + 1) * ring_s
        for j in range(ring_s):
            jn = (j + 1) % ring_s
            faces.append((b0 + j, b0 + jn, b1 + jn, b1 + j))
    obj = create_mesh_obj(name, verts, faces, mat=mat, smooth=True)
    add_subsurf(obj, 1)
    return obj


def build_vw_wheel(prefix, loc, side, radius, tire_mat, whitewall_mat, rim_mat, chrome_mat):
    """Creates a realistic classic VW wide-whitewall wheel + chrome beauty ring + domed baby-moon hubcap."""
    objs = []
    x, y, z = loc
    tube_r = radius * 0.30
    major_r = radius - tube_r
    objs.append(make_torus(f"{prefix}_Tire", major_r, tube_r, (x, y, z), (90, 0, 0), 36, 16, tire_mat))
    out_y = y + side * (tube_r * 0.72)
    objs.append(make_torus(f"{prefix}_Whitewall", radius * 0.67, radius * 0.11, (x, out_y, z), (90, 0, 0), 32, 10, whitewall_mat))
    objs.append(make_cyl(f"{prefix}_Rim", radius * 0.56, tube_r * 1.35, (x, y, z), (90, 0, 0), 28, rim_mat))
    objs.append(make_torus(f"{prefix}_BeautyRing", radius * 0.54, radius * 0.038, (x, y + side * (tube_r * 0.80), z), (90, 0, 0), 28, 10, chrome_mat))
    objs.append(make_sphere(f"{prefix}_Hubcap", radius * 0.34, (x, y + side * (tube_r * 0.84), z), (1.0, 0.38, 1.0), 24, 14, chrome_mat))
    return objs


def build_vw_roundel(prefix, center_loc, rot_deg, radius, chrome_mat, backing_mat):
    """Builds a real 3D embossed chrome Volkswagen circular emblem (ring + V + W bars)."""
    objs = []
    rot = Euler(tuple(math.radians(a) for a in rot_deg), 'XYZ').to_matrix()
    c = Vector(center_loc)

    def place_local(obj, local_pos, extra_rot_deg=(0, 0, 0)):
        obj.location = c + (rot @ Vector(local_pos))
        e = Euler(tuple(math.radians(a) for a in rot_deg), 'XYZ')
        e2 = Euler(tuple(math.radians(a) for a in extra_rot_deg), 'XYZ')
        obj.rotation_euler = (e.to_matrix() @ e2.to_matrix()).to_euler()
        objs.append(obj)

    disc = make_cyl(f"{prefix}_Back", radius * 0.94, 0.014, (0, 0, 0), (0, 0, 0), 28, backing_mat)
    place_local(disc, (0.0, 0.0, 0.0), (0, 90, 0))
    ring = make_torus(f"{prefix}_Ring", radius, radius * 0.11, (0, 0, 0), (0, 0, 0), 32, 10, chrome_mat)
    place_local(ring, (0.010, 0.0, 0.0), (0, 90, 0))

    bar_w = radius * 0.12
    bar_d = 0.018
    bars = [
        ((0.011, -radius * 0.19,  radius * 0.35), (bar_d, bar_w, radius * 0.78), ( 22, 0, 0)),
        ((0.011,  radius * 0.19,  radius * 0.35), (bar_d, bar_w, radius * 0.78), (-22, 0, 0)),
        ((0.011, -radius * 0.44, -radius * 0.08), (bar_d, bar_w, radius * 1.02), ( 20, 0, 0)),
        ((0.011,  radius * 0.44, -radius * 0.08), (bar_d, bar_w, radius * 1.02), (-20, 0, 0)),
        ((0.011, -radius * 0.15, -radius * 0.28), (bar_d, bar_w, radius * 0.68), (-22, 0, 0)),
        ((0.011,  radius * 0.15, -radius * 0.28), (bar_d, bar_w, radius * 0.68), ( 22, 0, 0)),
    ]
    for idx, (lpos, bsize, brot) in enumerate(bars):
        b = make_box(f"{prefix}_Bar{idx}", bsize, (0, 0, 0), (0, 0, 0), chrome_mat, bevel_w=0.003)
        place_local(b, lpos, brot)
    return objs


def make_strut(name, p_start, p_end, width_x, width_y, mat=None, bevel_w=0.008):
    """Creates a clean beveled structural bar connecting two exact 3D points (zero guesswork angles!)."""
    a = Vector(p_start)
    b = Vector(p_end)
    vec = b - a
    length = max(0.01, vec.length)
    mid = (a + b) * 0.5
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=mid)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = (width_x, width_y, length)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.rotation_euler = vec.normalized().to_track_quat('Z', 'Y').to_euler()
    if mat:
        assign_mat(obj, mat)
    if bevel_w > 0.0:
        add_bevel(obj, bevel_w, 2)
        set_smooth(obj)
    return obj


def generate_beetle_67():
    """Builds a sculpted, glossy cherry-red 1967 VW Beetle with crystal-clear glass greenhouse & flush A/B/C pillars."""
    reset_scene()
    objs = []

    paint_red = make_pbr_mat("VW_Beetle_CherryRed", (0.56, 0.035, 0.045), roughness=0.14, metallic=0.06, coat=1.0, coat_roughness=0.04)
    cream = make_pbr_mat("VW_Beetle_CreamWhitewall", (0.93, 0.91, 0.84), roughness=0.56)
    chrome = make_pbr_mat("VW_Chrome", (0.92, 0.94, 0.96), roughness=0.05, metallic=1.0)
    rubber = make_pbr_mat("VW_Rubber", (0.04, 0.04, 0.045), roughness=0.78)
    glass = make_pbr_mat("VW_TintedGlass", (0.04, 0.08, 0.11), roughness=0.03, metallic=0.18, coat=1.0)
    headlight_glass = make_pbr_mat("VW_HeadlightGlass", (0.98, 0.96, 0.88), roughness=0.08, coat=1.0, emission_color=(1.0, 0.94, 0.78), emission_strength=0.5)
    amber = make_pbr_mat("VW_AmberLens", (0.95, 0.50, 0.04), roughness=0.14, coat=0.9)
    tail_red = make_pbr_mat("VW_TailRed", (0.74, 0.03, 0.03), roughness=0.14, coat=0.9)
    dark_trim = make_pbr_mat("VW_DarkTrim", (0.05, 0.05, 0.06), roughness=0.42)

    # 1. Iconic Hourglass Beetle Lower Fuselage + Curved Bonnet & Sloping Rear Decklid
    lower_stations = [
        (-1.90, 0.30, 0.44, 0.38, 0.46, 0.36, 0.03, -0.08),
        (-1.74, 0.26, 0.72, 0.48, 0.56, 0.46, 0.06, -0.05),
        (-1.35, 0.24, 0.95, 0.52, 0.62, 0.54, 0.08,  0.00),
        (-0.82, 0.22, 0.99, 0.56, 0.68, 0.62, 0.04,  0.00),
        ( 0.05, 0.22, 0.99, 0.58, 0.70, 0.63, 0.03,  0.00),
        ( 0.72, 0.22, 0.98, 0.54, 0.64, 0.56, 0.05,  0.02),
        ( 1.26, 0.25, 0.89, 0.46, 0.52, 0.44, 0.08,  0.05),
        ( 1.72, 0.28, 0.70, 0.38, 0.43, 0.35, 0.06,  0.08),
        ( 1.94, 0.31, 0.46, 0.30, 0.36, 0.26, 0.03,  0.06),
    ]
    objs.append(make_variable_hull("Beetle_LowerBody", lower_stations, 28, paint_red, subsurf_levels=2))

    # 2. Iconic Beetle Greenhouse: Dark Glossy Tinted Glass Core + Smooth Painted Arched Roof Cap + Flush A/B/C Pillars!
    glass_stations = [
        (-1.24, 0.94, 1.08, 0.46, 0.45, 0.36, 0.04, -0.03),
        (-0.88, 0.95, 1.32, 0.53, 0.51, 0.42, 0.05, -0.01),
        (-0.30, 0.96, 1.41, 0.56, 0.54, 0.45, 0.04,  0.00),
        ( 0.36, 0.96, 1.37, 0.54, 0.52, 0.44, 0.04,  0.02),
        ( 0.70, 0.95, 1.03, 0.51, 0.49, 0.42, 0.03,  0.04),
    ]
    objs.append(make_variable_hull("Beetle_GlassGreenhouse", glass_stations, 28, glass, subsurf_levels=2, super_exp=0.76))

    # Painted Arched Beetle Roof Cap crowning cleanly ABOVE the windows & sweeping smoothly into the rear decklid!
    roof_stations = [
        (-1.42, 0.91, 1.00, 0.47, 0.46, 0.36, 0.04, -0.03),
        (-1.08, 1.15, 1.29, 0.50, 0.49, 0.42, 0.06, -0.01),
        (-0.62, 1.34, 1.46, 0.52, 0.51, 0.45, 0.07,  0.00),
        ( 0.00, 1.37, 1.50, 0.53, 0.52, 0.46, 0.07,  0.00),
        ( 0.40, 1.34, 1.43, 0.51, 0.50, 0.44, 0.05,  0.02),
    ]
    objs.append(make_variable_hull("Beetle_RoofCap", roof_stations, 26, paint_red, subsurf_levels=2, super_exp=0.78))

    # Mathematically Exact Point-to-Point A-Pillars, B-Pillars, C-Pillars + Chrome Window Trim!
    for side in (-1.0, 1.0):
        # A-pillar: base tucked into front cowl -> top tucked neatly inside roof cap edge
        objs.append(make_strut(
            f"Beetle_APillar_{side}",
            (0.66, side * 0.49, 0.97),
            (0.32, side * 0.42, 1.37),
            0.055, 0.048, paint_red, 0.012
        ))
        # B-pillar: vertical door divider slightly tucked inward toward roof
        objs.append(make_strut(
            f"Beetle_BPillar_{side}",
            (-0.18, side * 0.54, 0.97),
            (-0.20, side * 0.47, 1.39),
            0.056, 0.050, paint_red, 0.012
        ))
        # C-pillar: sweeping rear quarter sail panel tucked cleanly into roof arch & rear shoulder
        objs.append(make_strut(
            f"Beetle_CPillar_{side}",
            (-1.08, side * 0.50, 0.95),
            (-0.82, side * 0.43, 1.32),
            0.16, 0.060, paint_red, 0.016
        ))
        # Chrome vent-window mullion bar
        objs.append(make_strut(
            f"Beetle_VentBar_{side}",
            (0.34, side * 0.53, 0.98),
            (0.28, side * 0.46, 1.37),
            0.018, 0.024, chrome, 0.004
        ))
        # Chrome window sill trim along base of side glass
        objs.append(make_box(f"Beetle_WinSill_{side}", (1.36, 0.024, 0.022), (-0.12, side * 0.57, 0.98), (0, 0, 0), chrome, 0.004))
        # Chrome side beltline spear & door handle
        objs.append(make_box(f"Beetle_SideSpear_{side}", (1.38, 0.022, 0.022), (-0.08, side * 0.695, 0.91), (0, 0, 0), chrome, 0.005))
        objs.append(make_box(f"Beetle_Handle_{side}", (0.14, 0.032, 0.024), (-0.14, side * 0.70, 0.83), (0, 0, 0), chrome, 0.006))
        # Black textured running board + chrome outer strip
        objs.append(make_box(f"Beetle_RunBoard_{side}", (1.32, 0.24, 0.045), (-0.02, side * 0.67, 0.25), (0, 0, 0), rubber, 0.008))
        objs.append(make_box(f"Beetle_RunTrim_{side}", (1.33, 0.02, 0.025), (-0.02, side * 0.79, 0.25), (0, 0, 0), chrome, 0.004))
        # Round chrome side mirror
        objs.append(make_cyl(f"Beetle_MirrorStalk_{side}", 0.008, 0.11, (0.48, side * 0.64, 1.00), (side * 42, 0, 0), 12, chrome))
        objs.append(make_cyl(f"Beetle_MirrorHead_{side}", 0.055, 0.026, (0.48, side * 0.70, 1.05), (0, 90, 0), 20, chrome))

    # Chrome windshield base gasket trim + wipers + hood strip + rear louvers
    objs.append(make_box("Beetle_WSBotTrim", (0.03, 0.92, 0.025), (0.71, 0.0, 1.00), (0, -32, 0), rubber, 0.005))
    for wy in (-0.18, 0.18):
        objs.append(make_box(f"Beetle_Wiper_{wy}", (0.015, 0.26, 0.014), (0.69, wy, 1.06), (0, -34, 16), chrome))
    objs.append(make_box("Beetle_HoodStrip", (0.98, 0.024, 0.020), (1.30, 0.0, 0.87), (0, 19, 0), chrome, 0.005))
    objs.append(make_box("Beetle_HoodHandle", (0.12, 0.036, 0.032), (1.82, 0.0, 0.63), (0, 38, 0), chrome, 0.008))
    for i in range(5):
        objs.append(make_box(f"Beetle_Louver_{i}", (0.025, 0.44 - i * 0.03, 0.018), (-1.40 - i * 0.06, 0.0, 0.90 - i * 0.042), (0, -32, 0), dark_trim))
    objs.append(make_sphere("Beetle_PopesNose", 0.055, (-1.82, 0.0, 0.62), (0.9, 1.4, 0.8), 16, 12, chrome))

    # 3. Four Iconic Sculpted Teardrop Wheel-Arch Fenders + Headlights + Turn Signals + Taillights
    front_wx, rear_wx, wz = 1.24, -1.18, 0.33
    for side in (-1.0, 1.0):
        objs.append(make_teardrop_fender(
            f"Beetle_FenderF_{side}", front_wx, wz,
            arch_r=0.39, out_front=0.66, out_top=0.52, out_rear=0.58,
            inner_y=0.45, outer_y=0.80, side=side, segs=24, mat=paint_red
        ))
        objs.append(make_teardrop_fender(
            f"Beetle_FenderR_{side}", rear_wx, wz,
            arch_r=0.39, out_front=0.58, out_top=0.53, out_rear=0.68,
            inner_y=0.47, outer_y=0.81, side=side, segs=24, mat=paint_red
        ))
        hl_pos = (1.78, side * 0.62, 0.66)
        objs.append(make_cyl(f"Beetle_HeadlightBucket_{side}", 0.115, 0.16, (1.71, side * 0.62, 0.66), (0, 90, 0), 28, paint_red))
        objs.append(make_torus(f"Beetle_HeadlightBezel_{side}", 0.112, 0.018, hl_pos, (0, 90, 0), 28, 12, chrome))
        objs.append(make_sphere(f"Beetle_HeadlightLens_{side}", 0.102, (1.79, side * 0.62, 0.66), (0.40, 1.0, 1.0), 24, 14, headlight_glass))
        objs.append(make_sphere(f"Beetle_BulletTurn_{side}", 0.036, (1.42, side * 0.64, 0.85), (1.7, 0.85, 0.72), 16, 10, chrome))
        objs.append(make_sphere(f"Beetle_BulletLens_{side}", 0.025, (1.46, side * 0.64, 0.85), (0.9, 0.8, 0.65), 14, 10, amber))
        objs.append(make_sphere(f"Beetle_Taillight_{side}", 0.055, (-1.80, side * 0.64, 0.62), (0.65, 0.80, 1.45), 18, 12, tail_red))
        objs.append(make_torus(f"Beetle_TaillightRim_{side}", 0.058, 0.010, (-1.78, side * 0.64, 0.62), (0, 90, 0), 20, 8, chrome))
        objs.append(make_cyl(f"Beetle_Exhaust_{side}", 0.024, 0.24, (-1.94, side * 0.24, 0.26), (0, 90, 0), 16, chrome))

    # 4. Double-Rail Chrome Towel-Bar Bumpers
    for tag, bx, dir_x in (("Front", 2.02, 1.0), ("Rear", -2.00, -1.0)):
        objs.append(make_box(f"Beetle_BumperBlade_{tag}", (0.075, 1.50, 0.095), (bx, 0.0, 0.36), (0, 0, 0), chrome, 0.024))
        objs.append(make_cyl(f"Beetle_TowelRail_{tag}", 0.014, 1.44, (bx + dir_x * 0.01, 0.0, 0.48), (90, 0, 0), 16, chrome))
        for oy in (-0.42, 0.42):
            objs.append(make_box(f"Beetle_Overrider_{tag}_{oy}", (0.065, 0.055, 0.24), (bx + dir_x * 0.02, oy, 0.41), (0, 0, 0), chrome, 0.018))
            objs.append(make_cyl(f"Beetle_BumperBracket_{tag}_{oy}", 0.016, 0.22, (bx - dir_x * 0.11, oy, 0.35), (0, 90, 0), 12, dark_trim))

    # 5. Four Wide-Whitewall Vintage VW Wheels
    wheel_r = 0.33
    for wname, wx, side in [
        ("FL", front_wx, -1.0), ("FR", front_wx, 1.0),
        ("RL", rear_wx,  -1.0), ("RR", rear_wx,  1.0),
    ]:
        objs.extend(build_vw_wheel(f"Beetle_W_{wname}", (wx, side * 0.65, wheel_r), side, wheel_r, rubber, cream, paint_red, chrome))

    merged = join_and_ground(objs, "SM_VW_Beetle_67", target_ground_z=0.0, center_xy=True)
    export_glb([merged], os.path.join(OUT_VEHICLES, "Beetle", "SM_VW_Beetle_67.glb"))
    render_studio_preview([merged], os.path.join(PREVIEW_DIR, "preview_vw_beetle_67.png"), cam_offset=(4.3, -3.5, 1.75), look_at=(0.0, 0.0, 0.72))


def make_curved_v_fascia(name, mat):
    """Builds a smooth, flush pearl-cream V-chevron fascia plate hugging the bowed VW Bus front nose."""
    verts = []
    faces = []
    cols = 16
    rows = 8
    for r in range(rows + 1):
        v = r / rows  # 0 = bottom V-point, 1 = top beltline Z=1.05
        for c in range(cols + 1):
            u = (c / cols) * 2.0 - 1.0  # -1..+1 across width
            y = u * 0.64 * (0.04 + 0.96 * v)
            z_bot = 0.56 + abs(y) / 0.64 * (1.05 - 0.56)
            z = z_bot + (1.05 - z_bot) * v
            # Follow the exact bowed nose profile of Bus_UnifiedBody (+1.2cm proud for clean no-z-fight layer)
            center_w = max(0.0, 1.0 - (abs(y) / 0.80) ** 2)
            x = 2.085 + 0.072 * center_w
            verts.append(Vector((x, y, z)))
    for r in range(rows):
        for c in range(cols):
            i0 = r * (cols + 1) + c
            i1 = i0 + 1
            i2 = i0 + (cols + 1) + 1
            i3 = i0 + (cols + 1)
            faces.append((i0, i1, i2, i3))
    obj = create_mesh_obj(name, verts, faces, mat=mat, smooth=True)
    solid = obj.modifiers.new(name="Solidify", type='SOLIDIFY')
    solid.thickness = 0.018
    solid.offset = -1.0
    return obj


def generate_bus_65():
    """Builds a ONE-PIECE unified sculpted two-tone 1965 Split-Window VW Bus with crisp flush split windshield & smooth chrome-bordered V-chevron!"""
    reset_scene()
    objs = []

    turq = make_pbr_mat("VW_Bus_Turquoise", (0.14, 0.52, 0.50), roughness=0.16, metallic=0.05, coat=1.0, coat_roughness=0.05)
    cream = make_pbr_mat("VW_Bus_PearlCream", (0.94, 0.92, 0.84), roughness=0.18, metallic=0.02, coat=0.95, coat_roughness=0.06)
    chrome = make_pbr_mat("VW_Chrome", (0.92, 0.94, 0.96), roughness=0.05, metallic=1.0)
    rubber = make_pbr_mat("VW_Rubber", (0.04, 0.04, 0.045), roughness=0.78)
    glass = make_pbr_mat("VW_TintedGlass", (0.04, 0.08, 0.11), roughness=0.03, metallic=0.18, coat=1.0)
    headlight_glass = make_pbr_mat("VW_HeadlightGlass", (0.98, 0.96, 0.88), roughness=0.08, coat=1.0, emission_color=(1.0, 0.94, 0.78), emission_strength=0.5)
    amber = make_pbr_mat("VW_AmberLens", (0.95, 0.50, 0.04), roughness=0.14, coat=0.9)
    tail_red = make_pbr_mat("VW_TailRed", (0.74, 0.03, 0.03), roughness=0.14, coat=0.9)
    dark_trim = make_pbr_mat("VW_DarkTrim", (0.05, 0.05, 0.06), roughness=0.42)

    # 1. ONE UNIFIED SLEEK TYPE 2 VAN BODY (crisp flat vertical sides, gently rounded corners & domed roof)
    bus_stations = [
        (-2.12, 0.30, 1.79, 0.79, 0.84, 0.72, 0.10, -0.04),
        (-1.86, 0.28, 1.84, 0.84, 0.87, 0.77, 0.12, -0.01),
        (-1.10, 0.28, 1.85, 0.85, 0.88, 0.78, 0.12,  0.00),
        ( 0.00, 0.28, 1.85, 0.85, 0.88, 0.78, 0.12,  0.00),
        ( 1.15, 0.28, 1.85, 0.85, 0.88, 0.78, 0.12,  0.00),
        ( 1.84, 0.29, 1.84, 0.83, 0.86, 0.76, 0.12,  0.02),
        ( 2.08, 0.31, 1.77, 0.78, 0.81, 0.70, 0.09,  0.06),
    ]
    body = make_variable_hull("Bus_UnifiedBody", bus_stations, 36, turq, subsurf_levels=2, cap_ends=True, super_exp=0.42)
    bpy.context.view_layer.objects.active = body
    bpy.ops.object.modifier_apply(modifier="Subsurf")
    body.data.materials.append(cream)  # material index 1 = pearl cream

    # Clean horizontal two-tone split at Z = 1.05m (razor sharp, zero jagged front-nose triangle edges!)
    for poly in body.data.polygons:
        poly.material_index = 1 if poly.center.z >= 1.05 else 0
    objs.append(body)

    # Smooth flush pearl-cream V-chevron nose fascia plate!
    objs.append(make_curved_v_fascia("Bus_VChevronFascia", cream))

    # 2. Chrome Beltline Trim, Roof Rain Gutter, Exact V-Trim Struts, Flush Split Windshield & Side Windows!
    for side in (-1.0, 1.0):
        # Exact point-to-point chrome V-nose diagonal trim beads framing the cream V-chevron!
        objs.append(make_strut(
            f"Bus_VTrim_{side}",
            (2.160, 0.0, 0.56),
            (2.105, side * 0.64, 1.05),
            0.024, 0.024, chrome, 0.005
        ))
        # Chrome side beltline waist spear hugging flat side wall
        objs.append(make_box(f"Bus_BeltTrim_{side}", (3.92, 0.022, 0.026), (-0.02, side * 0.88, 1.05), (0, 0, 0), chrome, 0.005))
        # Chrome rain gutter tucked snugly along roofline
        objs.append(make_box(f"Bus_RainGutter_{side}", (3.76, 0.026, 0.020), (-0.04, side * 0.80, 1.78), (0, 0, 0), chrome, 0.005))
        # 4 Flush Side Windows + Black Rubber Surround Frames hugging the flat side at Y = +/-0.865
        for wx, wlen in ((1.40, 0.72), (0.46, 0.66), (-0.36, 0.66), (-1.20, 0.70)):
            objs.append(make_box(f"Bus_SideFrame_{side}_{wx}", (wlen + 0.05, 0.036, 0.48), (wx, side * 0.858, 1.41), (0, 0, 0), rubber, 0.008))
            objs.append(make_box(f"Bus_SideWin_{side}_{wx}",   (wlen,        0.044, 0.43), (wx, side * 0.862, 1.41), (0, 0, 0), glass,  0.006))

        # Split two-pane front V-windshield proud & flush against the bowed front nose (+side * 7 sweeps outer corner BACK!)
        objs.append(make_box(f"Bus_WSFrame_{side}", (0.045, 0.64, 0.44), (2.135, side * 0.34, 1.40), (0, -6, side * 7), rubber, 0.008))
        objs.append(make_box(f"Bus_SplitWS_{side}", (0.054, 0.59, 0.39), (2.142, side * 0.34, 1.40), (0, -6, side * 7), glass,  0.006))
        objs.append(make_box(f"Bus_Wiper_{side}",   (0.014, 0.28, 0.014), (2.172, side * 0.32, 1.24), (side * 12, -6, side * 7), chrome))

        # Side rear-quarter engine cooling intake gills
        for g in range(6):
            objs.append(make_box(f"Bus_Gill_{side}_{g}", (0.34, 0.022, 0.018), (-1.78, side * 0.87, 0.90 - g * 0.052), (0, 0, 0), dark_trim))

        # Chrome door handles & round side mirrors
        objs.append(make_box(f"Bus_DoorHandleF_{side}", (0.13, 0.030, 0.024), (1.06, side * 0.885, 0.94), (0, 0, 0), chrome, 0.006))
        objs.append(make_box(f"Bus_DoorHandleM_{side}", (0.13, 0.030, 0.024), (0.18, side * 0.885, 0.94), (0, 0, 0), chrome, 0.006))
        objs.append(make_strut(f"Bus_MirrorStalk_{side}", (1.84, side * 0.86, 1.12), (1.86, side * 0.99, 1.24), 0.016, 0.016, chrome, 0.004))
        objs.append(make_cyl(f"Bus_MirrorHead_{side}", 0.062, 0.026, (1.86, side * 0.99, 1.24), (0, 90, 0), 20, chrome))

        # Round chrome-bezel headlights & amber oval turn signals on front nose
        objs.append(make_torus(f"Bus_HeadlightBezel_{side}", 0.115, 0.018, (2.115, side * 0.56, 0.66), (0, 90, 0), 28, 12, chrome))
        objs.append(make_sphere(f"Bus_HeadlightLens_{side}", 0.104, (2.125, side * 0.56, 0.66), (0.38, 1.0, 1.0), 22, 14, headlight_glass))
        objs.append(make_sphere(f"Bus_TurnSignal_{side}", 0.042, (2.105, side * 0.60, 0.88), (0.55, 1.0, 0.82), 16, 10, amber))
        objs.append(make_torus(f"Bus_TurnRim_{side}", 0.044, 0.008, (2.095, side * 0.60, 0.88), (0, 90, 0), 18, 8, chrome))

        # Rear ruby oval taillights
        objs.append(make_sphere(f"Bus_Taillight_{side}", 0.052, (-2.13, side * 0.62, 0.66), (0.55, 0.78, 1.35), 18, 12, tail_red))
        objs.append(make_torus(f"Bus_TaillightRim_{side}", 0.055, 0.009, (-2.12, side * 0.62, 0.66), (0, 90, 0), 18, 8, chrome))

        # Upper 190-degree semicircular wheel-arch flare eyebrows (clean open bottom!)
        objs.append(make_wheel_arch_eyebrow(f"Bus_ArchF_{side}",  1.36, 0.35, 0.41, 0.026, 0.865, side, 18, turq))
        objs.append(make_wheel_arch_eyebrow(f"Bus_ArchR_{side}", -1.28, 0.35, 0.41, 0.026, 0.865, side, 18, turq))

    # Central split-windshield divider pillar + rear window + 3D Chrome VW Roundel Emblem
    objs.append(make_box("Bus_SplitCenterPillar", (0.055, 0.058, 0.48), (2.172, 0.0, 1.40), (0, -6, 0), cream, 0.008))
    objs.append(make_box("Bus_RearFrame",  (0.045, 1.06, 0.44), (-2.12, 0.0, 1.41), (0, 4, 0), rubber, 0.008))
    objs.append(make_box("Bus_RearWindow", (0.052, 1.01, 0.39), (-2.125, 0.0, 1.41), (0, 4, 0), glass, 0.006))
    objs.extend(build_vw_roundel("Bus_VWLogo", (2.165, 0.0, 0.84), (0, -4, 0), 0.165, chrome, turq))

    # 3. Curved Chrome Front & Rear Bumpers with Overrider Guards
    for tag, bx, dir_x in (("Front", 2.20, 1.0), ("Rear", -2.20, -1.0)):
        objs.append(make_box(f"Bus_BumperBlade_{tag}", (0.085, 1.68, 0.115), (bx, 0.0, 0.37), (0, 0, 0), chrome, 0.028))
        objs.append(make_cyl(f"Bus_BumperRail_{tag}", 0.014, 1.58, (bx + dir_x * 0.015, 0.0, 0.48), (90, 0, 0), 16, chrome))
        for oy in (-0.48, 0.48):
            objs.append(make_box(f"Bus_Overrider_{tag}_{oy}", (0.07, 0.06, 0.25), (bx + dir_x * 0.025, oy, 0.42), (0, 0, 0), chrome, 0.018))

    # 4. Four Wide-Whitewall Vintage Type 2 Wheels
    wheel_r = 0.35
    for wname, wx, side in [
        ("FL",  1.36, -1.0), ("FR",  1.36, 1.0),
        ("RL", -1.28, -1.0), ("RR", -1.28, 1.0),
    ]:
        objs.extend(build_vw_wheel(f"Bus_W_{wname}", (wx, side * 0.78, wheel_r), side, wheel_r, rubber, cream, turq, chrome))

    merged = join_and_ground(objs, "SM_VW_Bus_65", target_ground_z=0.0, center_xy=True)
    export_glb([merged], os.path.join(OUT_VEHICLES, "Bus", "SM_VW_Bus_65.glb"))
    render_studio_preview([merged], os.path.join(PREVIEW_DIR, "preview_vw_bus_65.png"), cam_offset=(4.8, -4.0, 2.0), look_at=(0.0, 0.0, 0.92))


if __name__ == "__main__":
    generate_beetle_67()
    generate_bus_65()
    print("=== VW Beetle & VW Bus v3 Blender 4.0 generation complete! ===")
