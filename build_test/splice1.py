import io, sys
p = r"src\prj1200.cpp"
raw = open(p, "rb").read()
bom = raw.startswith(b"\xef\xbb\xbf")
txt = raw.decode("utf-8-sig")
txt = txt.replace("\r\n", "\n")

hero_new = open(r"build_test\blk_hero.txt", encoding="utf-8").read().replace("\r\n", "\n")
pdraw_new = open(r"build_test\blk_pdraw.txt", encoding="utf-8").read().replace("\r\n", "\n")

a = txt.index("void hero_pose(float bx, float by, float H, float sway)")
bmark = "/* 主角「旅人」: 白发、红围巾、深色长外套 —— 全部用多边形现场画, 无贴图 */"
b = txt.index(bmark)
old_hero = txt[a:b]
txt = txt[:a] + hero_new.rstrip() + "\n\n" + txt[b:]

b2 = txt.index(bmark)
txt = txt[:b2] + pdraw_new.rstrip() + "\n"

open(p, "wb").write((b"\xef\xbb\xbf" if bom else b"") + txt.replace("\n", "\r\n").encode("utf-8"))
print("hero old lines:", old_hero.count("\n"), "new file lines:", txt.count("\n"))
