#include "borrow_kit.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct { float x, y; int type; } Obj;

static Obj objs[4];
static float px, py, face, presence, msg_t, start_t, anim, flash;
static int possession, memories, over, won;
static char msg[80];
static const char *mem_lines[4] = {
    "You always left the lamp on for me.",
    "The plant was mine. You kept it alive.",
    "Time stopped when I left. You kept going.",
    "I was never tall enough. You lifted me."
};

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float dist2(float ax, float ay, float bx, float by) {
    float dx = ax - bx, dy = ay - by; return dx * dx + dy * dy;
}
static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }

static void setup(void) {
    objs[0] = (Obj){ 80, 78, 0 };
    objs[1] = (Obj){ 398, 84, 1 };
    objs[2] = (Obj){ 400, 198, 2 };
    objs[3] = (Obj){ 82, 200, 3 };
    px = 240; py = 232; face = -1;
    presence = 100; msg_t = 0; start_t = 2.8f; anim = 0; flash = 0;
    possession = -1; memories = 0; over = won = 0;
    msg[0] = 0;
}

void borrow_kit_init(void) { setup(); }

static float obj_speed(int type) {
    return type == 0 ? 30.0f : type == 1 ? 42.0f : type == 2 ? 34.0f : 52.0f;
}

static void station_for(int type, float *sx, float *sy) {
    if (type == 0) { *sx = 318; *sy = 62; }
    else if (type == 1) { *sx = 118; *sy = 92; }
    else if (type == 2) { *sx = 420; *sy = 160; }
    else { *sx = 150; *sy = 228; }
}

static int nearest_obj(void) {
    int best = -1; float bd = 38 * 38;
    for (int i = 0; i < 4; i++) {
        float d = dist2(px, py, objs[i].x, objs[i].y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

static void use_object(void) {
    int type = objs[possession].type;
    float sx, sy; station_for(type, &sx, &sy);
    if (dist2(px, py, sx, sy) < 52 * 52) {
        if (memories & (1 << type)) {
            say("ALREADY REMEMBERED", 0.9f);
            return;
        }
        memories |= 1 << type;
        presence = clampf(presence + 12, 0, 100);
        flash = 0.25f;
        say(mem_lines[type], 2.6f);
        c_sfx(SFX_LEVEL);
    } else {
        say("NOT HERE", 0.9f);
        c_sfx(SFX_ERROR);
    }
}

void borrow_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) borrow_kit_init();
        return;
    }
    if (in.restart) { borrow_kit_init(); return; }
    if (start_t > 0) {
        start_t -= dt;
        if (in.action || in.confirm) start_t = 0;
        return;
    }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (flash > 0) flash -= dt;

    if (possession < 0) presence -= 2.4f * dt;
    else presence += 1.2f * dt;
    presence = clampf(presence, 0, 100);
    if (presence <= 0) { over = 1; c_sfx(SFX_GAME_OVER); return; }

    if (in.confirm) {
        if (possession >= 0) {
            objs[possession].x = px;
            objs[possession].y = py;
            possession = -1;
            px = clampf(px + face * 18, 24, 456);
            py = clampf(py + 8, 54, 250);
            say("RELEASED", 0.7f);
            c_sfx(SFX_TICK);
        } else {
            int i = nearest_obj();
            if (i >= 0) {
                possession = i;
                px = objs[i].x; py = objs[i].y;
                say("BORROWED", 0.7f);
                c_sfx(SFX_CONFIRM);
            } else {
                say("NOTHING TO BORROW", 0.9f);
            }
        }
    }

    if (possession >= 0 && in.action) use_object();
    else if (possession < 0 && in.action) {
        if (dist2(px, py, 240, 130) < 34 * 34) {
            if ((memories & 15) == 15) { won = 1; c_sfx(SFX_LEVEL); }
            else say("FOUR THINGS FIRST", 1.2f);
        }
    }

    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    int ay = (in.down ? 1 : 0) - (in.up ? 1 : 0);
    float sp = possession < 0 ? 104.0f : obj_speed(objs[possession].type);
    if (ax || ay) {
        float l = sqrtf((float)(ax * ax + ay * ay));
        px = clampf(px + ax / l * sp * dt, 26, 454);
        py = clampf(py + ay / l * sp * dt, 56, 248);
        face = ax ? (float)ax : face;
    }
    if (possession >= 0) {
        objs[possession].x = px;
        objs[possession].y = py;
    }
}

static void draw_room(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 70, 56, 64, 255 });
    c_rect(0, 30, SCREEN_W, 150, (Color){ 118, 96, 104, 255 });
    for (int x = 0; x < SCREEN_W; x += 34) c_rect(x, 30, 2, 150, (Color){ 92, 74, 86, 255 });
    c_rect(0, 180, SCREEN_W, 90, (Color){ 86, 64, 58, 255 });
    for (int y = 180; y < 270; y += 14) c_rect(0, y, SCREEN_W, 1, (Color){ 68, 50, 48, 255 });

    // Portrait.
    int lamp_ok = memories & 1;
    c_rect(278, 44, 80, 58, P_PLUM2);
    c_rect(284, 50, 68, 46, lamp_ok ? P_PEACH : (Color){ 48, 40, 50, 255 });
    if (lamp_ok) {
        c_circle(318, 64, 10, P_CREAM);
        c_rect(308, 72, 20, 20, P_SKY);
        c_text_center_scale("US", 318, 54, 1, P_PLUM);
    } else {
        c_circle(318, 66, 6, (Color){ 80, 68, 80, 255 });
    }
    // Plant.
    int plant_ok = memories & 2;
    c_rect(102, 106, 32, 26, P_PEACH);
    c_circle(118, 96, 15, plant_ok ? P_SAGE : (Color){ 92, 82, 74, 255 });
    c_circle(106, 104, 9, plant_ok ? P_MINT : (Color){ 84, 76, 72, 255 });
    c_circle(130, 104, 9, plant_ok ? P_MINT : (Color){ 84, 76, 72, 255 });
    if (plant_ok) {
        c_circle(118, 82, 4, P_ROSE);
        c_circle(128, 88, 3, P_BUTTER);
    }
    // Cabinet.
    int clock_ok = memories & 4;
    c_rect(394, 130, 54, 64, P_PLUM2);
    c_rect(400, 136, 42, 24, clock_ok ? P_CREAM : (Color){ 66, 54, 66, 255 });
    c_rect(400, 164, 42, 24, clock_ok ? P_CREAM : (Color){ 66, 54, 66, 255 });
    c_circle(421, 148, 8, clock_ok ? P_BUTTER : P_PLUM);
    // Shelf.
    int chair_ok = memories & 8;
    c_rect(106, 216, 88, 7, P_PLUM2);
    c_rect(146, 194, 8, 22, P_PLUM2);
    if (!chair_ok) c_circle(190, 208, 7, P_BUTTER);
    else c_circle(190, 208, 7, (Color){ 120, 100, 110, 255 });
    // Mirror.
    int all = (memories & 15) == 15;
    c_rect(220, 98, 40, 64, all ? P_BUTTER : P_PLUM2);
    c_rect(226, 104, 28, 52, all ? P_SKY : (Color){ 58, 54, 72, 255 });
    if (all) c_circle(240, 126, 9, P_CREAM);
}

static void draw_object(int i, bool held) {
    Obj *o = &objs[i];
    float x = o->x, y = o->y;
    Color c = o->type == 0 ? P_BUTTER : o->type == 1 ? P_SKY :
              o->type == 2 ? P_PEACH : P_SAGE;
    if (o->type == 0) {
        c_rect(x - 3, y + 2, 6, 22, P_PLUM2);
        c_rect(x - 14, y - 20, 28, 26, c);
        c_rect(x - 18, y - 20, 36, 4, P_CREAM);
        c_circle(x, y - 24, 3, P_BUTTER);
    } else if (o->type == 1) {
        c_circle(x, y, 14, c);
        c_rect(x + 10, y - 4, 10, 5, c);
        c_rect(x - 16, y - 8, 4, 12, P_PLUM2);
        c_circle(x + 16, y - 8, 2, P_CREAM);
    } else if (o->type == 2) {
        c_circle(x, y, 18, c);
        c_circle(x, y, 13, P_CREAM);
        c_line(x, y, x + 7, y - 4, P_PLUM);
        c_line(x, y, x - 2, y + 7, P_PLUM2);
    } else {
        c_rect(x - 15, y - 14, 30, 8, c);
        c_rect(x - 13, y - 6, 4, 26, c);
        c_rect(x + 9, y - 6, 4, 26, c);
        c_rect(x - 13, y + 6, 30, 4, c);
    }
    if (held) {
        c_circle(x - 5, y - 3, 2, P_PLUM);
        c_circle(x + 5, y - 3, 2, P_PLUM);
        if (o->type == 0) c_rect(x - 3, y + 1, 6, 1, P_PLUM2);
        if (o->type == 1) {
            c_circle(x + 16, y - 12, 2, P_CREAM);
            c_circle(x + 20, y - 17, 2, P_CREAM);
        }
        if (o->type == 2) c_rect(x - 2, y + 5, 4, 1, P_PLUM2);
        if (o->type == 3) c_rect(x - 3, y + 1, 6, 1, P_PLUM2);
    }
}

void borrow_kit_draw(void) {
    draw_room();

    for (int i = 0; i < 4; i++) draw_object(i, possession == i);

    // Ghost: half a body, one clear eye.
    if (possession < 0) {
        int blink = ((int)(anim * 2.2f) & 1);
        c_rect(px - 9, py - 12, 18, 20, (Color){ 214, 212, 234, 170 });
        c_circle(px, py - 16, 9, (Color){ 226, 222, 240, 190 });
        c_rect(px - 5, py - 18, 3, 3, P_PLUM);
        if (!blink) c_rect(px + 2, py - 18, 3, 3, P_PLUM);
        c_rect(px - 4, py - 8, 8, 2, (Color){ 96, 80, 100, 180 });
        c_circle(px - 10, py + 2, 4, (Color){ 226, 222, 240, 70 });
        c_circle(px + 10, py + 2, 4, (Color){ 226, 222, 240, 70 });
    }

    // Hint markers: the matching object silhouette above each station.
    if (!(memories & 1)) c_text_center_scale("LAMP", 318, 37, 1, P_BUTTER);
    if (!(memories & 2)) c_text_center_scale("WATER", 118, 132, 1, P_SKY);
    if (!(memories & 4)) c_text_center_scale("CLOCK", 421, 120, 1, P_PEACH);
    if (!(memories & 8)) c_text_center_scale("CHAIR", 150, 206, 1, P_SAGE);
    if ((memories & 15) == 15 && possession < 0) c_text_center_scale("MIRROR", 240, 166, 1, P_BUTTER);

    c_rect(0, 0, SCREEN_W, 30, (Color){ 44, 36, 46, 242 });
    c_rect(0, 30, SCREEN_W, 2, P_LAVENDER);
    c_text_scale("MX. BORROW", 6, 10, 1, P_CREAM);
    c_text_scale(possession < 0 ? "HALF A GHOST" : "BORROWING", 6, 20, 1, P_LAVENDER);
    c_rect(150, 8, 94, 8, (Color){ 30, 24, 34, 255 });
    c_rect(150, 8, 94 * presence / 100.0f, 8, presence > 30 ? P_LAVENDER : P_ROSE);
    c_text_scale("SEEN", 150, 19, 1, P_PLUM2);
    c_text_scale(TextFormat("MEMORIES %d/4", (memories & 1) + ((memories >> 1) & 1) +
                            ((memories >> 2) & 1) + ((memories >> 3) & 1)), 260, 10, 1, P_BUTTER);

    if (msg_t > 0) {
        c_rect(74, 38, 332, 24, (Color){ 28, 22, 30, 220 });
        c_rect_lines(74, 38, 332, 24, 1, P_LAVENDER);
        c_text_center(msg, 240, 46, 8, P_CREAM);
    }
    if (start_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 18, 14, 22, 242 });
        c_text_center("MX. BORROW", 240, 76, 36, P_LAVENDER);
        c_text_center("HALF A GHOST. WHOLE HOUSE.", 240, 120, 12, P_CREAM);
        c_text_center("Borrow what you need. Be seen as yourself.", 240, 148, 8, P_PLUM2);
        c_text_center("SPACE BEGIN", 240, 192, 8, P_BUTTER);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 12, 8, 14, 230 });
        c_rect(80, 64, 320, 142, P_CREAM);
        c_rect_lines(80, 64, 320, 142, 3, P_PLUM);
        c_text_center(won ? "YOU ARE REMEMBERED" : "FORGOTTEN", 240, 82, 18,
                      won ? P_SAGE : P_ROSE);
        c_text_center(won ? "The mirror showed a whole person." : "The house went quiet.",
                      240, 112, 8, P_PLUM2);
        c_text_center(TextFormat("MEMORIES %d/4", (memories & 1) + ((memories >> 1) & 1) +
                                 ((memories >> 2) & 1) + ((memories >> 3) & 1)),
                      240, 136, 8, P_PLUM);
        c_text_center("R TO RETURN", 240, 176, 8, P_PLUM2);
    }
}

const char *borrow_kit_hud(void) {
    return TextFormat("MX. BORROW   MEMORIES %d/4   SEEN %d",
                      (memories & 1) + ((memories >> 1) & 1) + ((memories >> 2) & 1) +
                      ((memories >> 3) & 1), (int)presence);
}
