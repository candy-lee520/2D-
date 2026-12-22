from PIL import Image
im2 = Image.open(r"build_test\newcut\p2.webp").convert("RGB")
w, h = im2.size
im2.crop((w-200, h-60, w, h)).resize((200*4, 60*4), Image.NEAREST).save(r"build_test\png\wm_check2.png")
print(im2.size)
