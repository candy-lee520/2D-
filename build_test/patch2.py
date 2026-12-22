def rd(n): return open(rf"build_test\{n}", encoding="utf-8").read().replace("\r\n", "\n")
def wr(n, s): open(rf"build_test\{n}", "w", encoding="utf-8", newline="\r\n").write(s)

# --- 1) 主角剑气: 白芯不透明, 少一点"串珠" ---
h = rd("blk_pdraw.txt")
h = h.replace("gfx_line(x1, y1, x2, y2, thick * 0.55f, 0x00FFFFFFu, 190);",
              "gfx_line(x1, y1, x2, y2, thick * 0.55f, 0x00FFFFFFu, 255);")
h = h.replace("gfx_line(x1, y1, x2, y2, thick * 1.05f, bladeCol, 110);",
              "gfx_line(x1, y1, x2, y2, thick * 1.05f, bladeCol, 150);")
h = h.replace("gfx_line(x1, y1, x2, y2, thick * 0.42f, 0x00FFFFFFu, 130);",
              "gfx_line(x1, y1, x2, y2, thick * 0.42f, 0x00FFFFFFu, 255);")
wr("blk_pdraw.txt", h)

# --- 2) 面具: 角根加粗 ---
m = rd("blk_mask.txt")
m = m.replace("cx - s * 0.80f, cy - s * 1.06f, s * 0.13f", "cx - s * 0.80f, cy - s * 1.06f, s * 0.155f")
m = m.replace("cx + s * 0.80f, cy - s * 1.06f, s * 0.13f", "cx + s * 0.80f, cy - s * 1.06f, s * 0.155f")
m = m.replace("cy - s * 1.62f, s * 0.090f", "cy - s * 1.62f, s * 0.105f")
m = m.replace("cy - s * 1.62f, s * 0.090f", "cy - s * 1.62f, s * 0.105f")
m = m.replace("cy - s * 1.62f, s * 0.090f", "cy - s * 1.62f, s * 0.105f")
m = m.replace("cy - s * 1.62f, s * 0.090f", "cy - s * 1.62f, s * 0.105f")
wr("blk_mask.txt", m)

# --- 3) 第一阶段: 兜帽轮廓 + 前臂提亮 ---
b1 = rd("blk_boss1.txt")
old_arm = "        gfx_line(ex, ey, hx, hy, H * 0.048f, cloakHi, 252);"
new_arm = "        gfx_line(ex, ey, hx, hy, H * 0.050f, 0x003A2A6Cu, 252);"
assert old_arm in b1
b1 = b1.replace(old_arm, new_arm)
old_hood = "    gfx_line(pk[8], pk[9], pk[10], pk[11], 2.0f, trim, 165);"
new_hood = old_hood + """
    /* 兜帽的外轮廓: 一道冷紫边, 让帽子的形状在暗背景里透出来 */
    gfx_line(pk[0], pk[1], pk[2], pk[3], 1.8f, 0x007A5ACC, 190);
    gfx_line(pk[2], pk[3], pk[4], pk[5], 1.8f, 0x007A5ACC, 190);
    gfx_line(pk[4], pk[5], pk[6], pk[7], 2.4f, 0x009070E0, 210);
    gfx_line(pk[6], pk[7], pk[8], pk[9], 2.4f, 0x009070E0, 210);
    gfx_line(pk[8], pk[9], pk[10], pk[11], 1.8f, 0x007A5ACC, 190);
    gfx_line(pk[10], pk[11], pk[12], pk[13], 1.8f, 0x007A5ACC, 190);"""
b1 = b1.replace(old_hood, new_hood)
wr("blk_boss1.txt", b1)

# --- 4) 第二阶段: 破翼放大放低 ---
b2 = rd("blk_boss2.txt")
old_wing = """        pk[0] = bx;                  pk[1] = by - H * 0.680f;
        pk[2] = bx + f * H * 0.30f;  pk[3] = by - H * 0.960f;
        pk[4] = bx + f * H * 0.44f;  pk[5] = by - H * 0.860f;   /* 凹口 1 */
        pk[6] = bx + f * H * 0.70f;  pk[7] = by - H * 0.920f;
        pk[8] = bx + f * H * 0.82f;  pk[9] = by - H * 0.740f;
        pk[10] = bx + f * H * 0.62f; pk[11] = by - H * 0.680f;  /* 凹口 2 */
        pk[12] = bx + f * H * 0.88f; pk[13] = by - H * 0.560f;
        pk[14] = bx + f * H * 0.60f; pk[15] = by - H * 0.520f;
        pk[16] = bx + f * H * 0.74f; pk[17] = by - H * 0.330f;
        pk[18] = bx + f * H * 0.40f; pk[19] = by - H * 0.400f;"""
new_wing = """        pk[0] = bx;                  pk[1] = by - H * 0.660f;
        pk[2] = bx + f * H * 0.34f;  pk[3] = by - H * 0.940f;
        pk[4] = bx + f * H * 0.50f;  pk[5] = by - H * 0.840f;   /* 凹口 1 */
        pk[6] = bx + f * H * 0.80f;  pk[7] = by - H * 0.900f;
        pk[8] = bx + f * H * 0.93f;  pk[9] = by - H * 0.700f;
        pk[10] = bx + f * H * 0.71f; pk[11] = by - H * 0.640f;  /* 凹口 2 */
        pk[12] = bx + f * H * 1.00f; pk[13] = by - H * 0.500f;
        pk[14] = bx + f * H * 0.68f; pk[15] = by - H * 0.470f;
        pk[16] = bx + f * H * 0.84f; pk[17] = by - H * 0.270f;
        pk[18] = bx + f * H * 0.46f; pk[19] = by - H * 0.350f;"""
assert old_wing in b2
b2 = b2.replace(old_wing, new_wing)
wr("blk_boss2.txt", b2)
print("patched 4 blocks")
