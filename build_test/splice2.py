p = r"src\prj1200.cpp"
raw = open(p, "rb").read()
bom = raw.startswith(b"\xef\xbb\xbf")
txt = raw.decode("utf-8-sig").replace("\r\n", "\n")
hero_new = open(r"build_test\blk_hero.txt", encoding="utf-8").read().replace("\r\n", "\n").rstrip()
a = txt.index("void hero_pose(float bx, float by, float H, float sway)")
b = txt.index("/* 剑气弧: 三段叠加")
txt = txt[:a] + hero_new + "\n\n" + txt[b:]
open(p, "wb").write((b"\xef\xbb\xbf" if bom else b"") + txt.replace("\n", "\r\n").encode("utf-8"))
print("ok", txt.count("\n"))
