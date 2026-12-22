def rd(n): return open(rf"build_test\{n}", encoding="utf-8").read().replace("\r\n", "\n")
def wr(n, s): open(rf"build_test\{n}", "w", encoding="utf-8", newline="\r\n").write(s)
b2 = rd("blk_boss2.txt")
old = """        gfx_poly(pk, 10, dark, 244);
        gfx_line(pk[2], pk[3], pk[4], pk[5], 1.8f, rim, 150);
        gfx_line(pk[4], pk[5], pk[6], pk[7], 1.8f, rim, 120);
        gfx_line(pk[8], pk[9], pk[10], pk[11], 1.8f, rim, 120);
        gfx_line(pk[12], pk[13], pk[14], pk[15], 1.8f, rim, 110);
        gfx_line(pk[16], pk[17], pk[18], pk[19], 1.8f, rim, 90);"""
new = """        gfx_poly(pk, 10, dark, 244);
        /* 翼面比身体亮一档, 不然整片糊成黑的, 看不出是"翼" */
        {
            float wx[20];
            int q;
            for (q = 0; q < 20; q++) wx[q] = pk[q];
            for (q = 0; q < 10; q++) { wx[q * 2] = bx + (wx[q * 2] - bx) * 0.86f; wx[q * 2 + 1] = by - H * 0.660f + (wx[q * 2 + 1] - (by - H * 0.660f)) * 0.88f; }
            gfx_poly(wx, 10, 0x001E1440u, 210);
        }
        gfx_line(pk[2], pk[3], pk[4], pk[5], 2.4f, rim, 175);
        gfx_line(pk[4], pk[5], pk[6], pk[7], 2.0f, rim, 150);
        gfx_line(pk[8], pk[9], pk[10], pk[11], 2.0f, rim, 150);
        gfx_line(pk[12], pk[13], pk[14], pk[15], 2.0f, rim, 140);
        gfx_line(pk[16], pk[17], pk[18], pk[19], 2.0f, rim, 120);
        /* 翼膜上的骨架 */
        gfx_line(pk[0], pk[1], pk[12], pk[13], 1.6f, 0x00503488u, 130);
        gfx_line(pk[0], pk[1], pk[16], pk[17], 1.4f, 0x00503488u, 110);"""
assert old in b2
b2 = b2.replace(old, new)
wr("blk_boss2.txt", b2)
print("ok")
