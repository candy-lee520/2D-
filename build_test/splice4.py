p = r"src\prj1000.cpp"
raw = open(p, "rb").read()
bom = raw.startswith(b"\xef\xbb\xbf")
txt = raw.decode("utf-8-sig").replace("\r\n", "\n")
new = r'''/* ---------- 造型对照图: 主角 + BOSS 三阶段并排, 用来核对设定图 ---------- */
static void art_mode(void)
{
    game_new(1);
    g_fade = 0.0f;
    room_load(0);
    enemy_clear();
    g_player.x = -600.0f;          /* 先把主角挪走, 让 draw_world 不画它 */
    cam_set(0.0f, 0.0f);
    draw_world();
    cam_set(0.0f, 0.0f);

    /* 主角站在左边 */
    g_player.x = 210.0f;
    g_player.y = 650.0f;
    g_player.face = 1;
    g_player.atkPhase = 0;
    g_player.charging = 0;
    player_draw();

    /* BOSS 三阶段 */
    boss_draw_phase1(520.0f, 650.0f, 172.0f, 1.7f);
    boss_draw_phase2(830.0f, 650.0f, 178.0f, 2.9f);
    boss_draw_phase3(1140.0f, 650.0f, 186.0f, 4.3f);

    gfx_text(150, 60, L"造 型 对 照", 30, 0x00E8D8A8u, 1);
    gfx_text(152, 100, L"CHARACTER  /  BOSS  PHASES", 13, 0x00908070u, 0);
    gfx_text_c(210, 690, L"旅人", 18, 0x00E8E0D0u, 1);
    gfx_text_c(520, 690, L"第一阶段 · 觉醒", 18, 0x00E8E0D0u, 1);
    gfx_text_c(830, 690, L"第二阶段 · 望化", 18, 0x00E8E0D0u, 1);
    gfx_text_c(1140, 690, L"第三阶段 · 终焉", 18, 0x00E8E0D0u, 1);
    plat_shot("art.bmp");
    g_running = 0;
}

'''
mark = "/* ---------- 精确限帧 ----------"
i = txt.index(mark)
txt = txt[:i] + new + txt[i:]
open(p, "wb").write((b"\xef\xbb\xbf" if bom else b"") + txt.replace("\n", "\r\n").encode("utf-8"))
print("ok")
