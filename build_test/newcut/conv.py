import os
from PIL import Image
W, H = 1040, 585
src = [(r"build_test\newcut\p1.png", r"cutscene\panel1.png"),
       (r"build_test\newcut\p2.webp", r"cutscene\panel2.png"),
       (r"build_test\newcut\p3.png", r"cutscene\panel3.png")]
for s, d in src:
    im = Image.open(s)
    print(s, im.size, im.mode)
    im = im.convert("RGB")
    sw, sh = im.size
    # 16:9 已基本吻合, 取覆盖式居中裁剪后再缩放, 保证不被拉伸
    target = W / H
    cur = sw / sh
    if abs(cur - target) > 0.002:
        if cur > target:
            nw = int(round(sh * target)); left = (sw - nw) // 2
            im = im.crop((left, 0, left + nw, sh))
        else:
            nh = int(round(sw / target)); top = (sh - nh) // 2
            im = im.crop((0, top, sw, top + nh))
    im = im.resize((W, H), Image.LANCZOS)
    im.save(d, optimize=True)
    print("  ->", d, os.path.getsize(d))
