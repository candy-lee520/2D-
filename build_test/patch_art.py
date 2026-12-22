import io
def rd(n): return open(rf"build_test\{n}", encoding="utf-8").read().replace("\r\n", "\n")
def wr(n, s): open(rf"build_test\{n}", "w", encoding="utf-8", newline="\r\n").write(s)

b3 = rd("blk_boss3.txt")
old = """        gfx_glow(ox, oy, H * 0.16f, glow, 80);
        if (k > 0)
            crescent(ox, oy, H * 0.150f, H * 0.052f, -1.30f, 1.30f, 0x00E4D8FFu, 235);
        else
            crescent(ox, oy, H * 0.150f, H * 0.052f, 3.14159f - 1.30f, 3.14159f + 1.30f, 0x00E4D8FFu, 235);
        /* 内层的白刃 */
        if (k > 0)
            crescent(ox, oy, H * 0.150f, H * 0.020f, -1.10f, 1.10f, 0x00FFFFFFu, 235);
        else
            crescent(ox, oy, H * 0.150f, H * 0.020f, 3.14159f - 1.10f, 3.14159f + 1.10f, 0x00FFFFFFu, 235);"""
new = """        gfx_glow(ox, oy, H * 0.16f, glow, 80);
        if (k > 0)
            crescent(ox, oy, H * 0.170f, H * 0.030f, -1.34f, 1.34f, 0x00E4D8FFu, 235);
        else
            crescent(ox, oy, H * 0.170f, H * 0.030f, 3.14159f - 1.34f, 3.14159f + 1.34f, 0x00E4D8FFu, 235);
        /* 内层的白刃 */
        if (k > 0)
            crescent(ox, oy, H * 0.170f, H * 0.011f, -1.12f, 1.12f, 0x00FFFFFFu, 235);
        else
            crescent(ox, oy, H * 0.170f, H * 0.011f, 3.14159f - 1.12f, 3.14159f + 1.12f, 0x00FFFFFFu, 235);"""
assert old in b3
b3 = b3.replace(old, new)

# 每个阶段开头加地面阴影 + 背后的紫色气场
def add_aura(s, anchor, w, h, col, ga):
    aura = f"""    /* 地面阴影 + 背后透出的气场: 让它"站在场景里"而不是贴上去 */
    gfx_ellipse(bx, by, H * 0.36f, H * 0.080f, 0x00000000u, 90);
    gfx_glow(bx, by - H * {h}, H * {w}, 0x00{col}u, {ga});\n"""
    return s.replace(anchor, anchor + "\n" + aura, 1)

b3 = add_aura(b3, "    float cy = by - H * 0.905f;      /* 日轮圆心 */", "0.86f", "0.52f", "40208C", 30)
wr("blk_boss3.txt", b3)

b1 = rd("blk_boss1.txt")
a1 = "    float sway = (float)sin((double)t * 1.1f) * H * 0.016f;"
b1 = add_aura(b1, a1, "0.80f", "0.48f", "3A1C80", 34)
wr("blk_boss1.txt", b1)

b2 = rd("blk_boss2.txt")
a2 = "    unsigned int glow   = 0x00A868FFu;"
b2 = add_aura(b2, a2, "0.84f", "0.50f", "4A1C96", 32)
wr("blk_boss2.txt", b2)
print("patched")
