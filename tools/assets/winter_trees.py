# winter_trees.py <out .stage>: builds the "Winter Trees" Overstrike .stage mod: Manhattan's trees look bare, bushes and hedges stay as
# they are. Bushes share the trees' leaf textures and materials, so those textures are left alone and the TREE MODELS are repointed: their
# leaf cards use the game's own dead-branch material, and leaf meshes with no bare counterpart use the game's fully transparent material.
# (Editing the textures instead, 2026-12-03, exposed and blackened the bushes' opaque core: a solid low-poly block, seen in game.)
# Reads the ORIGINAL assets from the local game (toc.BAK) and writes edited copies into the .stage. The output holds game material:
# never commit it. Needs tools/ALERT.
import contextlib
import io
import json
import os
import re
import struct
import sys
import zipfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ALERT"))
import dat1lib
import dat1lib.crc64 as crc64

ARCHIVE = os.environ.get("MSMR_ARCHIVE", r"C:\Program Files (x86)\Steam\steamapps\common\Marvel's Spider-Man Remastered\asset_archive")
DEAD = r"materials\cg_ti_tree_branches_01\cg_ti_tree_branches_01_dead.material"
CLEAR = r"materials\cp_materials\misc\cp_fulltransparent_01.material"
# material file name -> what a tree model uses instead. The shadow-only mesh goes transparent, not dead: the dead material would draw it.
SWAP = {
    "cg_ti_tree_branches_01": DEAD, "cg_ti_tree_branches_01_fade": DEAD, "cg_ti_tree_branches_01_lod": DEAD,
    "cg_ti_tree_branches_02": DEAD, "cg_ti_tree_branches_02_auto": DEAD, "cg_ti_tree_branches_01_shadow_only": CLEAR,
    "cg_tree_leaves_g_02": CLEAR, "cg_tree_leaves_g_02_opaque": CLEAR, "cg_tree_large_01_lod": CLEAR,
    "np_gbl_plant_street_tree_leaves": CLEAR,
}
FALLING_LEAVES = "textures/effects/i20/debris/debris_leaf_tree_01_c.texture"   # BC7, one span
MATERIAL_TABLE = 0x3250BB80   # model section: n x (u64 path offset, u64 name offset), then n x (u64 crc64(path), u32 name hash, u32 flags)
# Every tree model found that uses a leaf material (by asset id where the path is unknown). No bush or hedge belongs here.
PLANT = "environment/global/plant/"
BRANCH = PLANT + "gbl_plant_tree_branch_common_01/"
PROPS = "environment/props/natural/"
TREE_IDS = ["8A02E765FB021805", "8B51706F774D465F", "91973A57F3587EA4", "92010A64FF28D0E9", "9219D5EC35E8AF1B", "9336805A46E299F8",
            "A0F52D4E5884397C", "A639F0EABEB0B25E", "BB928A72EC13C5B2"]
TREE_PATHS = [PLANT + "cg_tree_01/cg_tree_01.model", PLANT + "gbl_plant_tree_trunk_common_01/cg_gbl_plant_tree_trunk_common_01.model",
              BRANCH + "cg_gbl_plant_tree_branch_common_01.model", BRANCH + "cg_gbl_plant_tree_branch_common_01_bak_before_chop.model",
              BRANCH + "cg_gbl_plant_tree_branch_common_02.model", BRANCH + "cg_gbl_plant_tree_branch_common_03.model",
              BRANCH + "jn_planter_tree_temp.model", PROPS + "cg_i20_tree_101/cg_tree_stock_10m_14m_l_02.model"]
TREE_PATHS += [PROPS + "%s/%s.model" % (n, n) for n in (
    "cg_i20_tree_101 cg_i20_tree_104 "
    "cg_tree_stock_10m_14m_l_01 cg_tree_stock_10m_15m_n_01 cg_tree_stock_11m_5m_s_01 cg_tree_stock_12m_5m_s_01 "
    "cg_tree_stock_16m_13m_n_01 cg_tree_stock_16m_14m_n_01 cg_tree_stock_17m_12m_n_01 cg_tree_stock_17m_13m_n_01 "
    "cg_tree_stock_17m_14m_n_01 cg_tree_stock_17m_21m_n_01 cg_tree_stock_18m_14m_d_01 cg_tree_stock_19m_13m_n_01 "
    "cg_tree_stock_19m_14m_n_01 cg_tree_stock_20m_14m_d_01 cg_tree_stock_20m_24m_n_01 cg_tree_stock_21m_12m_n_01 "
    "cg_tree_stock_21m_13m_n_01 cg_tree_stock_21m_16m_n_01 cg_tree_stock_24m_18m_n_01 cg_tree_stock_24m_18m_n_02 "
    "cg_tree_stock_24m_18m_n_03 cg_tree_stock_24m_18m_n_04 cg_tree_stock_27m_19m_n_01 cg_tree_stock_34m_12m_n_01 "
    "cg_tree_stock_34m_12m_n_02 cg_tree_stock_34m_12m_n_03 cg_tree_stock_34m_18m_n_03 cg_tree_stock_35m_24m_n_01 "
    "cg_tree_stock_5m_4m_s_01 cg_tree_stock_7m_4m_s_01 cg_tree_stock_8m_4m_s_01 cg_tree_stock_8m_4m_s_02 cg_tree_stock_9m_5m_s_01 "
    "jnb_cg_tree_01 jnb_cg_tree_02 jnb_cg_tree_03 jnb_cg_tree_04 jnb_cg_tree_05 jnb_swing_tree "
    "tm_tree_courtyard_6m_n_01 tm_tree_noplanter_01").split()]


def open_toc():
    with contextlib.redirect_stdout(io.StringIO()):
        toc = dat1lib.read(open(os.path.join(ARCHIVE, "toc.BAK" if os.path.exists(os.path.join(ARCHIVE, "toc.BAK")) else "toc"), "rb"))
        toc.set_archives_dir(ARCHIVE)
    return toc


def load(toc, asset_id):
    """-> {span: bytes}"""
    spans = toc.get_spans_section().entries
    parts = {}
    for e in toc.get_asset_entries_by_assetid(asset_id):
        span = next(k for k, s in enumerate(spans) if s.asset_index <= e.index < s.asset_index + s.count)
        parts[span] = bytes(toc.extract_asset(e))
    return parts


def repoint(asset):
    """A model with its leaf materials swapped. The asset is a 36 byte header (magic, size of the main part, size of the GPU part) and a
    DAT1. Longer paths don't fit the old strings, so new ones are inserted before the first section and the section offsets moved."""
    head, dat = bytearray(asset[:36]), bytearray(asset[36:])
    main, gpu = struct.unpack_from("<II", head, 4)
    assert dat[:4] == b"1TAD" and main + gpu == len(dat) == struct.unpack_from("<I", dat, 8)[0]
    count = struct.unpack_from("<H", dat, 12)[0]
    sections = [struct.unpack_from("<III", dat, 16 + 12 * i) for i in range(count)]
    table = next(s for s in sections if s[0] == MATERIAL_TABLE)
    n = table[2] // 32
    insert = min(s[1] for s in sections)
    strings, swapped = bytearray(), []
    for i in range(n):
        path_at = struct.unpack_from("<Q", dat, table[1] + 16 * i)[0]
        path = dat[path_at:dat.index(0, path_at)].decode()
        name = re.split(r"[\\/]", path)[-1].lower().removesuffix(".material")
        new = SWAP.get(name)
        if not new:
            continue
        struct.pack_into("<Q", dat, table[1] + 16 * i, insert + len(strings))
        struct.pack_into("<Q", dat, table[1] + 16 * n + 16 * i, crc64.hash(new))
        strings += new.encode() + bytes(1)
        swapped.append(name)
    if not swapped:
        return None, swapped
    strings += bytes(-len(strings) % 16)
    for i, (tag, off, size) in enumerate(sections):
        struct.pack_into("<III", dat, 16 + 12 * i, tag, off + len(strings), size)
    dat[insert:insert] = strings
    struct.pack_into("<I", dat, 8, len(dat))
    struct.pack_into("<I", head, 4, main + len(strings))
    return bytes(head + dat), swapped


def main():
    out = sys.argv[1]
    toc = open_toc()
    files = {}
    for entry in TREE_IDS + TREE_PATHS:
        asset_id = int(entry, 16) if entry in TREE_IDS else crc64.hash(entry)
        done = 0
        for span, data in load(toc, asset_id).items():
            new, swapped = repoint(data)
            if new:
                files["%d/%s" % (span, entry)] = new
                done += len(swapped)
        if not done:
            raise SystemExit("nothing to swap in " + entry)
    parts = load(toc, crc64.hash(FALLING_LEAVES))
    sd = struct.unpack_from("<I", parts[0], parts[0].find(b"Texture Built File") + 20)[0]
    files["0/" + FALLING_LEAVES] = parts[0][:-sd] + (bytes([0x40]) + bytes(15)) * (sd // 16)   # every block RGBA 0
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("info.json", json.dumps({"game": "MSMR", "name": "Winter Trees", "author": "Quail0", "format_version": 2}))
        for name, data in files.items():
            z.writestr(name, data)
    print("wrote", out, len(files), "files")


if __name__ == "__main__":
    main()
