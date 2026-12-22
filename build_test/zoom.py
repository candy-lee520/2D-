from PIL import Image
for name, box in [("shot_2_room1", (440, 500, 560, 620)),
                  ("shot_3_attack", None),
                  ("shot_3f_combo4", None)]:
    im = Image.open(rf"build_test\png\{name}.png").convert("RGB")
    if box is None: box = (560, 480, 760, 660)
    c = im.crop(box)
    c = c.resize((c.width*4, c.height*4), Image.NEAREST)
    c.save(rf"build_test\png\zoom_{name}.png")
    print(name, c.size)
