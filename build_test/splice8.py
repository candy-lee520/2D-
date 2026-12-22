p = r"src\prj1420.cpp"
raw = open(p, "rb").read(); bom = raw.startswith(b"\xef\xbb\xbf")
txt = raw.decode("utf-8-sig").replace("\r\n", "\n")
def rd(n): return open(rf"build_test\{n}", encoding="utf-8").read().replace("\r\n", "\n").rstrip()
a = txt.index("static void draw_mask"); b = txt.index("/* 飘散的白发")
txt = txt[:a] + rd("blk_mask.txt") + "\n\n" + txt[b:]
a = txt.index("static void arc_stroke"); b = txt.index("/* ---------------- 第一阶段")
txt = txt[:a] + rd("blk_head.txt") + "\n\n" + txt[b:]
for s_m, e_m, n in [("/* ---------------- 第一阶段", "/* ---------------- 第二阶段", "blk_boss1.txt"),
                    ("/* ---------------- 第二阶段", "/* ---------------- 第三阶段", "blk_boss2.txt"),
                    ("/* ---------------- 第三阶段", "/* ---------------- 巨钟", "blk_boss3.txt")]:
    a = txt.index(s_m); b = txt.index(e_m)
    txt = txt[:a] + rd(n) + "\n\n" + txt[b:]
open(p, "wb").write((b"\xef\xbb\xbf" if bom else b"") + txt.replace("\n", "\r\n").encode("utf-8"))

# 主角文件: 只替换 slash_arc 那一段(白芯不透明)
p2 = r"src\prj1200.cpp"
raw2 = open(p2, "rb").read(); bom2 = raw2.startswith(b"\xef\xbb\xbf")
t2 = raw2.decode("utf-8-sig").replace("\r\n", "\n")
a = t2.index("/* 剑气弧: 三段叠加"); b = t2.index("/* 主角「旅人」: 白发、红围巾")
t2 = t2[:a] + rd("blk_pdraw.txt")[:rd("blk_pdraw.txt").index("/* 主角「旅人」: 白发、红围巾")] + t2[b:]
open(p2, "wb").write((b"\xef\xbb\xbf" if bom2 else b"") + t2.replace("\n", "\r\n").encode("utf-8"))
print("ok", t2.count("\n"))
