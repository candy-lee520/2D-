from PIL import Image
import glob, os
for f in sorted(glob.glob(r"docs\*.png")):
    im = Image.open(f)
    print(os.path.basename(f), im.size, im.mode)
