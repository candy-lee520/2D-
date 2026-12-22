p = r"src\prj1420.cpp"
raw = open(p, "rb").read()
bom = raw.startswith(b"\xef\xbb\xbf")
txt = raw.decode("utf-8-sig").replace("\r\n", "\n")
head = open(r"build_test\blk_head.txt", encoding="utf-8").read().replace("\r\n", "\n").rstrip()
a = txt.index("static void arc_stroke")
b = txt.index("/* ---------------- 第一阶段")
txt = txt[:a] + head + "\n\n" + txt[b:]
open(p, "wb").write((b"\xef\xbb\xbf" if bom else b"") + txt.replace("\n", "\r\n").encode("utf-8"))
print("lines", txt.count("\n"))
