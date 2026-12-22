from PIL import Image
jobs = [("shot_3c_combo1", (430, 470, 700, 660), 3),
        ("shot_3f_combo4", (400, 440, 740, 670), 3),
        ("shot_5_boss", (980, 400, 1280, 700), 3),
        ("shot_5c_phase2", (980, 400, 1280, 700), 3),
        ("shot_5d_phase3", (900, 380, 1280, 700), 3)]
for name, box, z in jobs:
    im = Image.open(rf"build_test\png\{name}.png").convert("RGB").crop(box)
    im = im.resize((im.width*z, im.height*z), Image.LANCZOS)
    im.save(rf"build_test\png\z_{name}.png")
    print(name, im.size)
