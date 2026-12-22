from PIL import Image
im = Image.open(r"build_test\newcut\p3.png").convert("RGB")
im.crop((1400, 860, 1672, 941)).resize((272*3, 81*3), Image.NEAREST).save(r"build_test\png\wm_check.png")
im1 = Image.open(r"build_test\newcut\p1.png").convert("RGB")
im1.crop((1400, 860, 1672, 941)).resize((272*3, 81*3), Image.NEAREST).save(r"build_test\png\wm_check1.png")
print("ok")
