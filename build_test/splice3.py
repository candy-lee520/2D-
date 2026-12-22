p = r"src\prj1420.cpp"
raw = open(p, "rb").read()
bom = raw.startswith(b"\xef\xbb\xbf")
txt = raw.decode("utf-8-sig").replace("\r\n", "\n")

def rd(n):
    return open(rf"build_test\{n}", encoding="utf-8").read().replace("\r\n", "\n").rstrip()

mask   = rd("blk_mask.txt")
boss1  = rd("blk_boss1.txt")
boss2  = rd("blk_boss2.txt")
boss3  = rd("blk_boss3.txt")

# 1. 面具
a = txt.index("static void draw_mask(float bx, float cy, float s, int thirdEye, unsigned int glowCol)")
b = txt.index("/* 飘散的白发")
txt = txt[:a] + mask + "\n\n" + txt[b:]

# 2/3/4. 三阶段(先在后往前替换, 免得下标漂移)
for start_mark, end_mark, new in [
    ("/* ---------------- 第一阶段", "/* ---------------- 第二阶段", boss1),
    ("/* ---------------- 第二阶段", "/* ---------------- 第三阶段", boss2),
    ("/* ---------------- 第三阶段", "/* ---------------- 巨钟", boss3)]:
    a = txt.index(start_mark)
    b = txt.index(end_mark)
    txt = txt[:a] + new + "\n\n" + txt[b:]

open(p, "wb").write((b"\xef\xbb\xbf" if bom else b"") + txt.replace("\n", "\r\n").encode("utf-8"))
print("lines:", txt.count("\n"))
