// src/retroos.c
// RetroOS – Fase 1 FINAL
// Módulo isolado (UI + navegação com aceleração real)
// SEM lógica de OPL / SEM loop próprio
#include "include/opl.h"        // <<< OBRIGATÓRIO, PRIMEIRO
#include "include/retroos.h"

#include "include/renderman.h"
#include "include/pad.h"
#include "include/fntsys.h"

#include <stdio.h>

/* =========================================================
   CONFIG
   ========================================================= */

#define LIST_VISIBLE_ITEMS 14

/* =========================================================
   TELAS
   ========================================================= */

typedef enum {
    SCREEN_CONSOLE_LIST = 0,
    SCREEN_GAME_LIST
} RetroOSScreen;

static RetroOSScreen currentScreen;

/* =========================================================
   ACELERAÇÃO (FRAME-BASED)
   ========================================================= */

/* UP / DOWN */
#define UD_INITIAL_DELAY   26
#define UD_START_RATE      8
#define UD_MIN_RATE        2
#define UD_ACCEL_STEP      30

/* L1 / R1 */
#define LR_INITIAL_DELAY   32
#define LR_START_RATE      14
#define LR_MIN_RATE        6
#define LR_ACCEL_STEP      40

typedef struct {
    int hold;
    int tick;
    int rate;
    int start_rate;
} NavAccel;

static NavAccel nav_up, nav_down, nav_l1, nav_r1;

/* =========================================================
   CONSOLES
   ========================================================= */

static const char *console_list[] = {
    "Atari 2600","Atari 5200","Atari 7800","ColecoVision",
    "Game Gear","Game Boy","Game Boy Advance","Game Boy Color",
    "Master System","Mega Drive","Neo Geo",
    "Nintendo Entertainment System","PlayStation",
    "PlayStation 2","Super Nintendo Entertainment System"
};

#define CONSOLE_COUNT (sizeof(console_list)/sizeof(console_list[0]))

static int console_selected = 0;
static int console_scroll   = 0;

/* =========================================================
   GAME LIST FAKE
   ========================================================= */

#define GAME_COUNT 200

static char game_names[GAME_COUNT][32];
static const char *game_ptrs[GAME_COUNT];
static int game_selected = 0;
static int game_scroll   = 0;

/* =========================================================
   INIT
   ========================================================= */

static void nav_reset(NavAccel *n, int start_rate)
{
    n->hold = 0;
    n->tick = 0;
    n->rate = start_rate;
    n->start_rate = start_rate;
}

void retroos_init(void)
{
    currentScreen = SCREEN_CONSOLE_LIST;

    console_selected = console_scroll = 0;
    game_selected = game_scroll = 0;

    nav_reset(&nav_up,   UD_START_RATE);
    nav_reset(&nav_down, UD_START_RATE);
    nav_reset(&nav_l1,   LR_START_RATE);
    nav_reset(&nav_r1,   LR_START_RATE);

    for (int i = 0; i < GAME_COUNT; i++) {
        snprintf(game_names[i], sizeof(game_names[i]),
                 "Game %03d", i + 1);
        game_ptrs[i] = game_names[i];
    }
}

/* =========================================================
   NAVEGAÇÃO COM ACELERAÇÃO REAL
   ========================================================= */

static void nav_accel(
    int pressed,
    NavAccel *nav,
    int *sel,
    int delta,
    int max,
    int initial_delay,
    int min_rate,
    int accel_step
) {
    if (!pressed) {
        nav->hold = 0;
        nav->tick = 0;
        nav->rate = nav->start_rate;
        return;
    }

    nav->hold++;

    /* toque curto */
    if (nav->hold == 1) {
        *sel += delta;
        goto clamp;
    }

    if (nav->hold <= initial_delay)
        return;

    nav->tick++;

    if ((nav->hold % accel_step) == 0 && nav->rate > min_rate)
        nav->rate--;

    if (nav->tick >= nav->rate) {
        *sel += delta;
        nav->tick = 0;
    }

clamp:
    if (*sel < 0) *sel = 0;
    if (*sel >= max) *sel = max - 1;
}

/* =========================================================
   SCROLL + RENDER
   ========================================================= */

static void update_scroll(int sel, int *scr)
{
    if (sel < *scr)
        *scr = sel;

    if (sel >= *scr + LIST_VISIBLE_ITEMS)
        *scr = sel - LIST_VISIBLE_ITEMS + 1;
}

static void draw_list(const char **items, int count, int sel, int scr)
{
    int y = 60;

    for (int i = 0; i < LIST_VISIBLE_ITEMS; i++) {
        int idx = scr + i;
        if (idx >= count) break;

        if (idx == sel) {
            rmDrawRect(
                40, y - 4, 560, 26,
                GS_SETREG_RGBAQ(0, 90, 200, 0x80, 0)
            );
        }

        fntRenderString(
            FNT_DEFAULT,
            60,
            y,
            ALIGN_NONE,
            0,
            0,
            items[idx],
            (idx == sel)
                ? gColWhite
                : GS_SETREG_RGBAQ(160,160,160,0x80,0)
        );

        y += 28;
    }
}

/* =========================================================
   LOOP (chamado pelo OPL)
   ========================================================= */

void retroos_loop(void)
{
    int cross  = getKeyPressed(KEY_CROSS);
    int circle = getKeyPressed(KEY_CIRCLE);

    rmDrawRect(0, 0, 640, 480, gColBlack);

    if (currentScreen == SCREEN_CONSOLE_LIST) {

        nav_accel(getKeyPressed(KEY_UP),   &nav_up,
            &console_selected, -1, CONSOLE_COUNT,
            UD_INITIAL_DELAY, UD_MIN_RATE, UD_ACCEL_STEP);

        nav_accel(getKeyPressed(KEY_DOWN), &nav_down,
            &console_selected, +1, CONSOLE_COUNT,
            UD_INITIAL_DELAY, UD_MIN_RATE, UD_ACCEL_STEP);

        nav_accel(getKeyPressed(KEY_L1), &nav_l1,
            &console_selected, -LIST_VISIBLE_ITEMS, CONSOLE_COUNT,
            LR_INITIAL_DELAY, LR_MIN_RATE, LR_ACCEL_STEP);

        nav_accel(getKeyPressed(KEY_R1), &nav_r1,
            &console_selected, +LIST_VISIBLE_ITEMS, CONSOLE_COUNT,
            LR_INITIAL_DELAY, LR_MIN_RATE, LR_ACCEL_STEP);

        update_scroll(console_selected, &console_scroll);

        if (cross) {
            game_selected = game_scroll = 0;
            currentScreen = SCREEN_GAME_LIST;
        }

        draw_list(console_list, CONSOLE_COUNT,
                  console_selected, console_scroll);
    }
    else {

        nav_accel(getKeyPressed(KEY_UP),   &nav_up,
            &game_selected, -1, GAME_COUNT,
            UD_INITIAL_DELAY, UD_MIN_RATE, UD_ACCEL_STEP);

        nav_accel(getKeyPressed(KEY_DOWN), &nav_down,
            &game_selected, +1, GAME_COUNT,
            UD_INITIAL_DELAY, UD_MIN_RATE, UD_ACCEL_STEP);

        update_scroll(game_selected, &game_scroll);

        if (circle)
            currentScreen = SCREEN_CONSOLE_LIST;

        draw_list(game_ptrs, GAME_COUNT,
                  game_selected, game_scroll);
    }
}
