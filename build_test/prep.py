import re
def rd(n): return open(rf"build_test\{n}", encoding="utf-8").read().replace("\r\n", "\n")
def wr(n, s): open(rf"build_test\{n}", "w", encoding="utf-8", newline="\r\n").write(s)

# blk_boss2: 把 crescent() 摘出来放进 head
b2 = rd("blk_boss2.txt")
i2 = b2.index("/* ---------------- 第二阶段")
cres = b2[:i2].rstrip()
wr("blk_boss2.txt", b2[i2:])

head = rd("blk_head.txt").rstrip() + "\n\n" + cres + "\n"
wr("blk_head.txt", head)

for n, mark in [("blk_boss1.txt", "/* ---------------- 第一阶段"),
                ("blk_boss3.txt", "/* ---------------- 第三阶段")]:
    t = rd(n)
    wr(n, t[t.index(mark):])
print("done")
