from PIL import Image
import os
pairs = [
    ("32_巨钟降临_钟落人起.png", "shot_t_bell1.bmp"),
    ("33_巨钟降临_钟顶融合.png", "shot_t_bell2.bmp"),
    ("35_巨钟砸地_震屏.png", "shot_5e_bellquake.bmp"),
    ("36_三阶段_地面预警柱.png", "shot_5f_pillar.bmp"),
    ("37_三阶段_天降落雷.png", "shot_5g_fall.bmp"),
    ("38_三阶段_旋涡弹幕.png", "shot_5h_spiral.bmp"),
    ("39_三阶段_弹跳虚空球.png", "shot_5i_bounce.bmp"),
    ("40_三阶段_地裂追人.png", "shot_5j_fissure.bmp"),
    ("41_三阶段_三重冲击波.png", "shot_5k_wave3.bmp"),
    ("42_二阶段_召唤钟仆.png", "shot_5l_minion.bmp"),
    ("43_狂化血条.png", "shot_5m_rage.bmp"),
    ("44_三阶段_引力拉扯.png", "shot_5n_pull.bmp"),
    ("45_BOSS血条_分段与数字.png", "shot_5_boss.bmp"),
    ("46_上挑_挑空小怪.png", "shot_3h_upper.bmp"),
]
for doc, bmp in pairs:
    im = Image.open(os.path.join("run", bmp)).convert("RGBA")
    im.save(os.path.join("docs", doc))
    print("updated", doc, im.size)
a = Image.open(os.path.join("run", "art.bmp")).convert("RGBA")
a.save(os.path.join("docs", "47_造型对照_旅人与三段天神.png"))
print("added art sheet", a.size)
