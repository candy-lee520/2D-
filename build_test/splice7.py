p = r"src\prj1420.cpp"
raw = open(p, "rb").read()
bom = raw.startswith(b"\xef\xbb\xbf")
txt = raw.decode("utf-8-sig").replace("\r\n", "\n")
def rd(n):
    return open(rf"build_test\{n}", encoding="utf-8").read().replace("\r\n", "\n").rstrip()
# head
a = txt.index("static void arc_stroke"); b = txt.index("/* ---------------- 第一阶段")
txt = txt[:a] + rd("blk_head.txt") + "\n\n" + txt[b:]
for start_mark, end_mark, n in [
    ("/* ---------------- 第一阶段", "/* ---------------- 第二阶段", "blk_boss1.txt"),
    ("/* ---------------- 第二阶段", "/* ---------------- 第三阶段", "blk_boss2.txt"),
    ("/* ---------------- 第三阶段", "/* ---------------- 巨钟", "blk_boss3.txt")]:
    a = txt.index(start_mark); b = txt.index(end_mark)
    txt = txt[:a] + rd(n) + "\n\n" + txt[b:]
open(p, "wb").write((b"\xef\xbb\xbf" if bom else b"") + txt.replace("\n", "\r\n").encode("utf-8"))
print("lines", txt.count("\n"))
