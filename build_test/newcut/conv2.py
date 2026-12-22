from PIL import Image
W, H = 1040, 585
jobs = [(r"build_test\newcut\p1.png",  r"cutscene\panel1.png", 0),
        (r"build_test\newcut\p2.webp", r"cutscene\panel2.png", 0),
        (r"build_test\newcut\p3.png",  r"cutscene\panel3.png", 52)]  # 52 = 裁掉底部水印
for s, d, cut_bottom in jobs:
    im = Image.open(s).convert("RGB")
    sw, sh = im.size
    if cut_bottom:
        im = im.crop((0, 0, sw, sh - cut_bottom))
        sw, sh = im.size
    target = W / H
    if abs(sw / sh - target) > 0.002:          # 取覆盖式裁剪, 不拉伸
        if sw / sh > target:
            nw = int(round(sh * target)); l = (sw - nw) // 2
            im = im.crop((l, 0, l + nw, sh))
        else:
            nh = int(round(sw / target)); t = (sh - nh) // 2
            im = im.crop((0, t, sw, t + nh))
    im.resize((W, H), Image.LANCZOS).save(d, optimize=True)
    print(d, Image.open(d).size)
