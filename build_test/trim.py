p = r"build_test\blk_boss1.txt"
t = open(p, encoding="utf-8").read()
i = t.index("/* ---------------- 第一阶段")
open(p, "w", encoding="utf-8", newline="\r\n").write(t[i:])
print("trimmed", i)
