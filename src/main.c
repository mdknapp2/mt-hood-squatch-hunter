/* ============================================================================
 * Mt. Hood 'Squatch Hunter — Original NES Homebrew Game (CNROM Mapper 3)
 * Plays on original NES hardware + EverDrive + Nintendo Zapper (Port 2) + CRT
 * Also supports optional Controller 1 Gamepad Crosshair mode!
 *
 * 4 Iconic Mt. Hood Locations:
 *   0. TRILLIUM LAKE    (Dawn Mist — CHR Bank 1)
 *   1. TIMBERLINE LODGE (Crisp Alpine Day — CHR Bank 2)
 *   2. RAMONA FALLS     (Lush Emerald Forest — CHR Bank 3)
 *   3. LOST LAKE CAMP   (Moonlit Twilight — CHR Bank 3)
 * ============================================================================ */

#include "nes.h"
#include "screens_data.h"

/* Game states */
#define ST_TITLE      0
#define ST_LOC_SELECT 1
#define ST_ROUND_INIT 2
#define ST_WAVE_PLAY  3
#define ST_WAVE_END   4
#define ST_ROUND_END  5
#define ST_GAMEOVER   6

/* Sasquatch states */
#define SQ_OFF     0
#define SQ_EMERGE  1
#define SQ_ROAM    2
#define SQ_LOOK    3
#define SQ_ESCAPE  4
#define SQ_HIT     5
#define SQ_FALL    6
#define SQ_GONE    7

/* Location IDs */
#define LOC_TRILLIUM   0
#define LOC_TIMBERLINE 1
#define LOC_RAMONA     2
#define LOC_LOSTLAKE   3
#define NUM_LOCATIONS  4

/* Shared tile constants matching tools/gen_assets.py */
#define T_BLACK   0x01
#define T_BOX_TL  0x04
#define T_BOX_T   0x05
#define T_BOX_TR  0x06
#define T_BOX_L   0x07
#define T_BOX_R   0x08
#define T_BOX_BL  0x09
#define T_BOX_B   0x0A
#define T_BOX_BR  0x0B
#define T_BULLET  0x0C
#define T_SQ_MISS 0x0D
#define T_SQ_HIT  0x0E
#define T_CURSOR  0x0F
#define T_PASSBAR 0x3B

/* Sprite metasprite base tiles */
#define SPR_WHITE   0x01
#define SPR_CROSS   0x02
#define SPR_FLAME0  0x06
#define SPR_GLINT0  0x08
#define SPR_BURST0  0x0A
#define SPR_DIG_5   0x0C
#define SPR_DIG_8   0x0D
#define SPR_DIG_1   0x0E
#define SPR_DIG_0   0x0F
#define SPR_WALK1   0x10
#define SPR_WALK2   0x20
#define SPR_SPRINT  0x30
#define SPR_LOOK    0x40
#define SPR_PEEK    0x50
#define SPR_HIT     0x60
#define SPR_FALL    0x70
#define SPR_LAUGH1  0x80
#define SPR_LAUGH2  0x90
#define SPR_RANGER  0xA0
#define SPR_ALERT   0xB0

/* ============================================================================
 * Palettes (NES Hardware NTSC — strictly avoids forbidden $0D!)
 * ============================================================================ */

static const unsigned char pal_title[32] = {
    /* BG 0: Mt. Hood night crest */   0x0F, 0x11, 0x21, 0x30,
    /* BG 1: Evergreen pines */        0x0F, 0x0A, 0x1A, 0x2A,
    /* BG 2: Gold/amber title box */   0x0F, 0x0F, 0x27, 0x38,
    /* BG 3: Crisp menu text */        0x0F, 0x0F, 0x27, 0x30,
    /* SP 0: White hitbox / FX */      0x0F, 0x0F, 0x27, 0x30,
    /* SP 1: Brown Sasquatch */        0x0F, 0x07, 0x17, 0x37,
    /* SP 2: Silverback Sasquatch */   0x0F, 0x0F, 0x00, 0x20,
    /* SP 3: Forest Ranger / Flame */  0x0F, 0x0A, 0x16, 0x37,
};

static const unsigned char pal_locations[NUM_LOCATIONS][32] = {
    /* 0: TRILLIUM LAKE (Dawn Mist) */
    {
        0x21, 0x11, 0x37, 0x30,  /* BG0: Dawn Mt. Hood alpenglow */
        0x21, 0x09, 0x1A, 0x2A,  /* BG1: Douglas firs & reeds */
        0x21, 0x02, 0x12, 0x30,  /* BG2: Trillium Lake & reflection */
        0x21, 0x0F, 0x27, 0x30,  /* BG3: Dock & HUD */
        0x21, 0x0F, 0x27, 0x30,  /* SP0: White hitbox / score / glint */
        0x21, 0x07, 0x17, 0x37,  /* SP1: Brown Sasquatch */
        0x21, 0x0F, 0x00, 0x20,  /* SP2: Silverback Sasquatch */
        0x21, 0x0A, 0x16, 0x37,  /* SP3: Ranger / alert */
    },
    /* 1: TIMBERLINE LODGE (Crisp Alpine Day) */
    {
        0x22, 0x11, 0x2C, 0x30,  /* BG0: Snowy Mt. Hood & drifts */
        0x22, 0x0A, 0x1A, 0x30,  /* BG1: Snow-dusted alpine pines */
        0x22, 0x07, 0x17, 0x28,  /* BG2: Timberline Lodge & warm glow */
        0x22, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x22, 0x0F, 0x27, 0x30,
        0x22, 0x07, 0x17, 0x37,
        0x22, 0x0F, 0x00, 0x20,
        0x22, 0x0A, 0x16, 0x37,
    },
    /* 2: RAMONA FALLS (Lush Emerald Forest) */
    {
        0x1C, 0x0F, 0x00, 0x10,  /* BG0: Basalt canyon cliffs */
        0x1C, 0x0A, 0x1A, 0x2A,  /* BG1: Lush evergreens & giant ferns */
        0x1C, 0x11, 0x2C, 0x30,  /* BG2: Ramona Falls whitewater */
        0x1C, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x1C, 0x0F, 0x27, 0x30,
        0x1C, 0x07, 0x17, 0x37,
        0x1C, 0x0F, 0x00, 0x20,
        0x1C, 0x0A, 0x16, 0x37,
    },
    /* 3: LOST LAKE CAMP (Moonlit Twilight) */
    {
        0x02, 0x01, 0x11, 0x30,  /* BG0: Starry twilight Mt. Hood & moon */
        0x02, 0x0F, 0x0A, 0x1A,  /* BG1: Silhouetted night pines */
        0x02, 0x07, 0x16, 0x28,  /* BG2: Glowing tent & campfire */
        0x02, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x02, 0x0F, 0x27, 0x30,
        0x02, 0x07, 0x17, 0x37,
        0x02, 0x0F, 0x10, 0x30,  /* SP2: Moonlit frost Sasquatch! */
        0x02, 0x0A, 0x16, 0x37,
    },
};

static const unsigned char loc_chr_bank[NUM_LOCATIONS] = { 1, 2, 3, 3 };
static const unsigned char * const loc_nametables[NUM_LOCATIONS] = {
    nt_trillium_rle,
    nt_timberline_rle,
    nt_ramona_rle,
    nt_lostlake_rle,
};
static const char * const loc_names[NUM_LOCATIONS] = {
    "TRILLIUM LAKE",
    "TIMBERLINE LODGE",
    "RAMONA FALLS",
    "LOST LAKE CAMP",
};
static const char * const loc_subtitles[NUM_LOCATIONS] = {
    "DAWN MIST",
    "ALPINE SNOW",
    "EMERALD FALLS",
    "MOONLIT CAMP",
};

/* ============================================================================
 * Game State Variables
 * ============================================================================ */

typedef struct {
    unsigned char state;
    unsigned char kind;     /* 0=Brown (500/800), 1=Silverback (1000/1500) */
    unsigned char x;
    unsigned char y;
    signed char   vx;
    signed char   vy;
    unsigned char dir;      /* 0=right, 1=left */
    unsigned char anim;
    unsigned char timer;
    unsigned char sub_timer;
    unsigned char slot_idx; /* 0..9 in round hit tracker */
    unsigned char score_code; /* 0=500, 1=800, 2=1000, 3=1500 */
    unsigned char pop_x;
    unsigned char pop_y;
    unsigned char pop_timer;
} Squatch;

static Squatch sq[2];

static unsigned char game_state;
static unsigned char menu_cursor;     /* 0..3 on title, 0..4 on loc select */
static unsigned char ctrl_mode;       /* 0=ZAPPER (default), 1=GAMEPAD */
static unsigned char two_squatch;     /* 0=1-squatch, 1=2-squatch */
static unsigned char cur_loc;         /* 0..3 */
static unsigned char round_num;       /* 1..99 */
static unsigned char wave_idx;        /* 0..9 (1-sq) or 0..4 (2-sq) */
static unsigned char shots_left;      /* 0..3 */
static unsigned char hits_arr[10];    /* 0=pending, 1=hit, 2=miss */
static unsigned char round_hits;
static unsigned char round_quota;
static unsigned char wave_result;     /* 0=missed, 1=got 1+, 2=got both */
static unsigned char popup_y;
static unsigned char state_timer;
static unsigned char oam_idx;

/* Crosshair coordinates for optional Gamepad mode */
static unsigned char cross_x;
static unsigned char cross_y;

/* Input state */
static unsigned char pad_curr;
static unsigned char pad_prev;
static unsigned char pad_new;
static unsigned char zap_prev;
static unsigned char zap_debounce;

/* Title demo Sasquatch */
static unsigned char title_sq_x;
static unsigned char title_sq_dir;
static unsigned char title_sq_pause;

/* 6-digit BCD score (digits[0]=hundred-thousands .. digits[5]=ones) */
static unsigned char score_d[6];
static unsigned char hi_score_d[6];

/* Fast 16-bit LFSR RNG */
static unsigned int rng_seed = 0x5A3D;

static unsigned char rand8(void) {
    unsigned char lsb = (unsigned char)(rng_seed & 1);
    rng_seed >>= 1;
    if (lsb) rng_seed ^= 0xB400;
    return (unsigned char)(rng_seed & 0xFF);
}

/* ============================================================================
 * Helpers: ASCII -> Tile Index, Score Math, VRAM Queue, OAM Sprites
 * ============================================================================ */

static unsigned char char_to_tile(char c) {
    if (c == ' ') return T_BLACK;
    if (c >= '0' && c <= '9') return (unsigned char)(0x10 + (c - '0'));
    if (c >= 'A' && c <= 'Z') return (unsigned char)(0x20 + (c - 'A'));
    if (c == ':') return 0x1A;
    if (c == '-') return 0x1B;
    if (c == '\'') return 0x1C;
    if (c == '!') return 0x1D;
    if (c == '.') return 0x1E;
    if (c == '/') return 0x1F;
    if (c == '=') return 0x3A;
    if (c == '[') return 0x3D;
    if (c == ']') return 0x3E;
    return T_BLACK;
}

static void add_score_hundreds(unsigned char hundreds) {
    /* Adds hundreds * 100 to score_d[0..5] */
    unsigned char carry = hundreds;
    signed char i = 3; /* hundreds place */
    while (i >= 0 && carry > 0) {
        unsigned char sum = score_d[i] + carry;
        carry = 0;
        while (sum >= 10) {
            sum -= 10;
            carry++;
        }
        score_d[i] = sum;
        i--;
    }
    /* Update high score if greater */
    for (i = 0; i < 6; i++) {
        if (score_d[i] > hi_score_d[i]) {
            unsigned char k;
            for (k = 0; k < 6; k++) hi_score_d[k] = score_d[k];
            break;
        } else if (score_d[i] < hi_score_d[i]) {
            break;
        }
    }
}

static void vq_begin(unsigned int addr, unsigned char len) {
    if (vram_buf_len + 3 + len >= 96) {
        wait_vblank(); /* flush if nearly full */
    }
    vram_buf[vram_buf_len++] = (unsigned char)(addr >> 8);
    vram_buf[vram_buf_len++] = (unsigned char)(addr & 0xFF);
    vram_buf[vram_buf_len++] = len;
}

static void vq_put_tile(unsigned char tx, unsigned char ty, unsigned char tile) {
    unsigned int addr = 0x2000 + ((unsigned int)ty << 5) + tx;
    vq_begin(addr, 1);
    vram_buf[vram_buf_len++] = tile;
}

static void vq_put_text(unsigned char tx, unsigned char ty, const char *s) {
    unsigned char len = 0;
    unsigned int addr = 0x2000 + ((unsigned int)ty << 5) + tx;
    while (s[len] != '\0') len++;
    if (len == 0) return;
    vq_begin(addr, len);
    {
        unsigned char i;
        for (i = 0; i < len; i++) {
            vram_buf[vram_buf_len++] = char_to_tile(s[i]);
        }
    }
}

/* Direct PPU writes ONLY while ppu_off()! */
static void ppu_set_addr(unsigned int addr) {
    volatile unsigned char dummy = *(volatile unsigned char *)0x2002;
    (void)dummy;
    *(volatile unsigned char *)0x2006 = (unsigned char)(addr >> 8);
    *(volatile unsigned char *)0x2006 = (unsigned char)(addr & 0xFF);
}

static void ppu_write_text_off(unsigned char tx, unsigned char ty, const char *s) {
    unsigned int addr = 0x2000 + ((unsigned int)ty << 5) + tx;
    ppu_set_addr(addr);
    while (*s) {
        *(volatile unsigned char *)0x2007 = char_to_tile(*s++);
    }
}

static void ppu_write_box_off(unsigned char x0, unsigned char y0, unsigned char w, unsigned char h) {
    unsigned char x, y;
    for (y = 0; y < h; y++) {
        ppu_set_addr(0x2000 + ((unsigned int)(y0 + y) << 5) + x0);
        for (x = 0; x < w; x++) {
            unsigned char t = T_BLACK;
            if (y == 0 && x == 0) t = T_BOX_TL;
            else if (y == 0 && x == w - 1) t = T_BOX_TR;
            else if (y == h - 1 && x == 0) t = T_BOX_BL;
            else if (y == h - 1 && x == w - 1) t = T_BOX_BR;
            else if (y == 0) t = T_BOX_T;
            else if (y == h - 1) t = T_BOX_B;
            else if (x == 0) t = T_BOX_L;
            else if (x == w - 1) t = T_BOX_R;
            *(volatile unsigned char *)0x2007 = t;
        }
    }
    /* Set attribute palette 3 (black/gold/white) strictly for banner rows 4..11, cols 4..27 */
    for (y = 1; y <= 2; y++) {
        ppu_set_addr(0x23C0 + (y << 3) + 1);
        for (x = 1; x <= 6; x++) {
            *(volatile unsigned char *)0x2007 = 0xFF; /* Pal 3 in all 4 quadrants */
        }
    }
}

static void load_palette(const unsigned char *p) {
    unsigned char i;
    for (i = 0; i < 32; i++) pal_buf[i] = p[i];
    pal_dirty = 1;
}

static void oam_clear_all(void) {
    unsigned char i = 0;
    do {
        oam_buf[i] = 0xFF;
        i += 4;
    } while (i != 0);
    oam_idx = 0;
}

static void oam_spr(unsigned char x, unsigned char y, unsigned char tile, unsigned char attr) {
    if (oam_idx >= 252) return;
    oam_buf[oam_idx++] = y;
    oam_buf[oam_idx++] = tile;
    oam_buf[oam_idx++] = attr;
    oam_buf[oam_idx++] = x;
}

/* Draw a 3x4 (24x32) Sasquatch metasprite, supporting horizontal flip and bush-line clipping! */
static void draw_squatch_meta(unsigned char x, unsigned char y, unsigned char base_tile,
                              unsigned char pal, unsigned char flip_h, unsigned char clip_y) {
    unsigned char r, c;
    unsigned char attr = (pal & 3) | (flip_h ? OAM_FLIP_H : 0);
    for (r = 0; r < 4; r++) {
        unsigned char sy = (unsigned char)(y + (r << 3));
        if (sy >= clip_y) continue; /* Cleanly tucked behind foreground bushes / HUD! */
        for (c = 0; c < 3; c++) {
            unsigned char sc = flip_h ? (unsigned char)(2 - c) : c;
            unsigned char sx = (unsigned char)(x + (c << 3));
            oam_spr(sx, sy, (unsigned char)(base_tile + r * 3 + sc), attr);
        }
    }
}

/* Draw a 3x3 (24x24) Forest Ranger Trophy popup */
static void draw_ranger_meta(unsigned char x, unsigned char y, unsigned char clip_y) {
    unsigned char r, c;
    unsigned char attr = OAM_PAL3;
    for (r = 0; r < 3; r++) {
        unsigned char sy = (unsigned char)(y + (r << 3));
        if (sy >= clip_y) continue;
        for (c = 0; c < 3; c++) {
            oam_spr((unsigned char)(x + (c << 3)), sy, (unsigned char)(SPR_RANGER + r * 3 + c), attr);
        }
    }
}

/* Draw a generous 32x32 pure-white ($30) Zapper hitbox centered on a target */
static void draw_zapper_hitbox(unsigned char x, unsigned char y, unsigned char w_tiles, unsigned char h_tiles) {
    unsigned char r, c;
    oam_clear_all();
    for (r = 0; r < h_tiles; r++) {
        for (c = 0; c < w_tiles; c++) {
            oam_spr((unsigned char)(x + (c << 3)), (unsigned char)(y + (r << 3)), SPR_WHITE, OAM_PAL0);
        }
    }
}

/* Draw floating mini score popup ("500", "800", "1000", "1500") */
static void draw_score_popup(unsigned char x, unsigned char y, unsigned char code) {
    if (code == 0) { /* 500 */
        oam_spr(x, y, SPR_DIG_5, OAM_PAL0);
        oam_spr((unsigned char)(x + 8), y, SPR_DIG_0, OAM_PAL0);
        oam_spr((unsigned char)(x + 16), y, SPR_DIG_0, OAM_PAL0);
    } else if (code == 1) { /* 800 */
        oam_spr(x, y, SPR_DIG_8, OAM_PAL0);
        oam_spr((unsigned char)(x + 8), y, SPR_DIG_0, OAM_PAL0);
        oam_spr((unsigned char)(x + 16), y, SPR_DIG_0, OAM_PAL0);
    } else if (code == 2) { /* 1000 */
        oam_spr(x, y, SPR_DIG_1, OAM_PAL0);
        oam_spr((unsigned char)(x + 8), y, SPR_DIG_0, OAM_PAL0);
        oam_spr((unsigned char)(x + 16), y, SPR_DIG_0, OAM_PAL0);
        oam_spr((unsigned char)(x + 24), y, SPR_DIG_0, OAM_PAL0);
    } else { /* 1500 */
        oam_spr(x, y, SPR_DIG_1, OAM_PAL0);
        oam_spr((unsigned char)(x + 8), y, SPR_DIG_5, OAM_PAL0);
        oam_spr((unsigned char)(x + 16), y, SPR_DIG_0, OAM_PAL0);
        oam_spr((unsigned char)(x + 24), y, SPR_DIG_0, OAM_PAL0);
    }
}

/* ============================================================================
 * HUD Updates (via VBlank VRAM Queue — zero flicker!)
 * ============================================================================ */

static void hud_update_shots(void) {
    vq_begin(0x2000 + (26u << 5) + 2, 3);
    vram_buf[vram_buf_len++] = (shots_left >= 1) ? T_BULLET : T_BLACK;
    vram_buf[vram_buf_len++] = (shots_left >= 2) ? T_BULLET : T_BLACK;
    vram_buf[vram_buf_len++] = (shots_left >= 3) ? T_BULLET : T_BLACK;
}

static void hud_update_score(void) {
    unsigned char i;
    vq_begin(0x2000 + (26u << 5) + 24, 6);
    for (i = 0; i < 6; i++) {
        vram_buf[vram_buf_len++] = (unsigned char)(0x10 + score_d[i]);
    }
}

static void hud_update_hits(unsigned char blink_active) {
    unsigned char i;
    unsigned char base_slot = two_squatch ? (unsigned char)(wave_idx << 1) : wave_idx;
    unsigned char active_cnt = two_squatch ? 2 : 1;
    vq_begin(0x2000 + (26u << 5) + 12, 10);
    for (i = 0; i < 10; i++) {
        unsigned char t = T_SQ_MISS;
        if (hits_arr[i] == 1) {
            t = T_SQ_HIT;
        } else if (blink_active && i >= base_slot && i < base_slot + active_cnt) {
            t = (nmi_count & 0x08) ? T_BLACK : T_SQ_MISS;
        }
        vram_buf[vram_buf_len++] = t;
    }
}

static void hud_write_round_off(void) {
    char rbuf[5];
    unsigned char tens = 0, ones = round_num;
    unsigned char i;
    while (ones >= 10) { ones -= 10; tens++; }
    rbuf[0] = 'R';
    rbuf[1] = '=';
    rbuf[2] = (char)('0' + tens);
    rbuf[3] = (char)('0' + ones);
    rbuf[4] = '\0';
    ppu_write_text_off(2, 24, rbuf);
    /* Write location short name in HUD top strip (row 24, cols 8..24) */
    ppu_write_text_off(8, 24, loc_names[cur_loc]);
    /* Write quota pass-bar length on row 27 */
    ppu_set_addr(0x2000 + (27u << 5) + 12);
    for (i = 0; i < 10; i++) {
        *(volatile unsigned char *)0x2007 = (i < round_quota) ? T_PASSBAR : T_BLACK;
    }
    /* Write current score */
    ppu_set_addr(0x2000 + (26u << 5) + 24);
    for (i = 0; i < 6; i++) {
        *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + score_d[i]);
    }
    /* Write hit icons */
    ppu_set_addr(0x2000 + (26u << 5) + 12);
    for (i = 0; i < 10; i++) {
        *(volatile unsigned char *)0x2007 = (hits_arr[i] == 1) ? T_SQ_HIT : T_SQ_MISS;
    }
}

/* ============================================================================
 * Input Polling (Controller 1 + Real Zapper Port 2 Trigger Edge + Debounce)
 * ============================================================================ */

static unsigned char poll_inputs(void) {
    unsigned char zap_now;
    unsigned char zap_edge = 0;

    pad_prev = pad_curr;
    pad_curr = pad_read();
    pad_new = (unsigned char)(pad_curr & (unsigned char)(~pad_prev));

    /* Stir RNG with player input timing */
    rng_seed ^= ((unsigned int)nmi_count << 8) ^ pad_curr;

    zap_now = zapper_trigger_raw();
    if (zap_debounce > 0) {
        zap_debounce--;
    } else if (zap_now && !zap_prev) {
        zap_edge = 1;
        zap_debounce = 10; /* Clean mechanical switch debounce for real Zapper! */
    }
    zap_prev = zap_now;
    return zap_edge;
}

/* Test a menu list of horizontal strips using real Zapper flash detection!
   Returns matched index (0..count-1), or 0xFF if none/missed. */
static unsigned char zapper_check_menu_rows(const unsigned char *row_y, unsigned char count) {
    unsigned char i;
    unsigned char cheat;
    unsigned char matched = 0xFF;

    sfx_play(SFX_SHOT);

    /* 1. Black anti-cheat frame */
    oam_clear_all();
    flash_mode = FLASH_BLACK;
    wait_vblank();
    cheat = zapper_poll_black_frame();

    /* 2. Flash a bright white strip over each menu option */
    if (!cheat) {
        for (i = 0; i < count; i++) {
            unsigned char c;
            oam_clear_all();
            /* Wide 128x16 white bar across the menu row (cols 6..21 -> x=48..176) */
            for (c = 0; c < 8; c++) {
                oam_spr((unsigned char)(56 + (c << 4)), row_y[i], SPR_WHITE, OAM_PAL0);
                oam_spr((unsigned char)(64 + (c << 4)), row_y[i], SPR_WHITE, OAM_PAL0);
                oam_spr((unsigned char)(56 + (c << 4)), (unsigned char)(row_y[i] + 8), SPR_WHITE, OAM_PAL0);
                oam_spr((unsigned char)(64 + (c << 4)), (unsigned char)(row_y[i] + 8), SPR_WHITE, OAM_PAL0);
            }
            flash_mode = FLASH_TARGET;
            wait_vblank();
            if (zapper_poll_target_frame()) {
                matched = i;
                break;
            }
        }
    }

    /* 3. Restore normal palette */
    oam_clear_all();
    flash_mode = FLASH_NONE;
    pal_dirty = 1;
    wait_vblank();
    return matched;
}

/* ============================================================================
 * Ambient Location Sprites (Campfire flames, Waterfall mist, Lake glints!)
 * ============================================================================ */

static void draw_ambient_sprites(void) {
    unsigned char f = (nmi_count >> 3) & 1;
    if (cur_loc == LOC_LOSTLAKE) {
        /* Crackling animated campfire flames right above the stone ring (cols 18..20, row 19 -> y=152)! */
        oam_spr(148, 144, (unsigned char)(SPR_FLAME0 + f), OAM_PAL3);
        oam_spr(155, 142, (unsigned char)(SPR_FLAME0 + (f ^ 1)), OAM_PAL3);
        oam_spr(161, 145, (unsigned char)(SPR_FLAME0 + f), OAM_PAL3);
    } else if (cur_loc == LOC_RAMONA) {
        /* Cascading waterfall mist sparkles */
        unsigned char y1 = (unsigned char)(40 + ((nmi_count * 2) & 0x5F));
        unsigned char y2 = (unsigned char)(48 + (((nmi_count * 2) + 48) & 0x5F));
        oam_spr(116, y1, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
        oam_spr(134, y2, (unsigned char)(SPR_GLINT0 + (f ^ 1)), OAM_PAL0);
    } else if (cur_loc == LOC_TRILLIUM) {
        /* Gentle morning sun glints on Trillium Lake */
        if ((nmi_count & 0x20) == 0) {
            oam_spr(92, 124, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
        } else {
            oam_spr(164, 132, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
        }
    } else if (cur_loc == LOC_TIMBERLINE) {
        /* Drifting alpine snow sparkle */
        unsigned char sx = (unsigned char)(32 + ((nmi_count >> 1) & 0x7F));
        unsigned char sy = (unsigned char)(48 + ((nmi_count) & 0x3F));
        oam_spr(sx, sy, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
    }
}

/* ============================================================================
 * Screen Loaders
 * ============================================================================ */

static void enter_title_screen(void) {
    unsigned char i;
    ppu_off();
    flash_mode = FLASH_NONE;
    vram_buf_len = 0;
    oam_clear_all();
    cnrom_bank(0);
    vram_unrle(nt_title_rle);
    load_palette(pal_title);

    /* Write dynamic CTRL mode and TOP SCORE */
    ppu_write_text_off(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
    ppu_set_addr(0x2000 + (27u << 5) + 16);
    for (i = 0; i < 6; i++) {
        *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + hi_score_d[i]);
    }
    ppu_on();

    menu_cursor = 0;
    title_sq_x = 40;
    title_sq_dir = 0;
    title_sq_pause = 0;
    game_state = ST_TITLE;
    music_play(1);
}

static void enter_loc_select_screen(void) {
    unsigned char ty, tx;
    ppu_off();
    flash_mode = FLASH_NONE;
    vram_buf_len = 0;
    oam_clear_all();
    cnrom_bank(0);
    vram_unrle(nt_title_rle);
    load_palette(pal_title);

    /* Clear menu panel rows 18..29 completely to black before writing locations! */
    for (ty = 18; ty < 30; ty++) {
        ppu_set_addr(0x2000 + ((unsigned int)ty << 5));
        for (tx = 0; tx < 32; tx++) {
            *(volatile unsigned char *)0x2007 = T_BLACK;
        }
    }

    ppu_write_text_off(5, 18, "CHOOSE MT. HOOD LOC:");
    ppu_write_text_off(7, 20, "1. TRILLIUM LAKE");
    ppu_write_text_off(7, 22, "2. TIMBERLINE LODGE");
    ppu_write_text_off(7, 24, "3. RAMONA FALLS");
    ppu_write_text_off(7, 26, "4. LOST LAKE CAMP");
    ppu_write_text_off(7, 28, "BACK TO TITLE");
    ppu_on();

    menu_cursor = cur_loc;
    game_state = ST_LOC_SELECT;
}

static void start_new_game(unsigned char start_loc, unsigned char is_two) {
    unsigned char i;
    music_play(0);
    two_squatch = is_two;
    cur_loc = start_loc;
    round_num = 1;
    for (i = 0; i < 6; i++) score_d[i] = 0;
    cross_x = 120;
    cross_y = 112;
    game_state = ST_ROUND_INIT;
}

static void load_location_screen(unsigned char show_intro_banner) {
    ppu_off();
    flash_mode = FLASH_NONE;
    vram_buf_len = 0;
    oam_clear_all();
    cnrom_bank(loc_chr_bank[cur_loc]);
    vram_unrle(loc_nametables[cur_loc]);
    load_palette(pal_locations[cur_loc]);
    hud_write_round_off();

    if (show_intro_banner) {
        char buf[16];
        unsigned char tens = 0, ones = round_num;
        while (ones >= 10) { ones -= 10; tens++; }
        ppu_write_box_off(4, 4, 24, 8);
        buf[0]='R'; buf[1]='O'; buf[2]='U'; buf[3]='N'; buf[4]='D'; buf[5]=' ';
        buf[6]=(char)('0'+tens); buf[7]=(char)('0'+ones); buf[8]='\0';
        ppu_write_text_off(12, 5, buf);
        ppu_write_text_off(8, 7, loc_names[cur_loc]);
        ppu_write_text_off(9, 8, loc_subtitles[cur_loc]);
        buf[0]='H'; buf[1]='I'; buf[2]='T'; buf[3]=' ';
        buf[4]=(char)('0'+round_quota); buf[5]=' '; buf[6]='O'; buf[7]='F';
        buf[8]=' '; buf[9]='1'; buf[10]='0'; buf[11]='\0';
        ppu_write_text_off(10, 10, buf);
    }

    ppu_on();
}

/* ============================================================================
 * Sasquatch Spawning, AI Movement & Zapper Shooting
 * ============================================================================ */

static void spawn_wave(void) {
    unsigned char i;
    unsigned char count = two_squatch ? 2 : 1;
    unsigned char base_slot = two_squatch ? (unsigned char)(wave_idx << 1) : wave_idx;
    unsigned char speed = (unsigned char)(1 + (round_num >> 1));
    if (speed > 3) speed = 3;

    shots_left = 3;
    hud_update_shots();
    flash_mode = FLASH_NONE;

    for (i = 0; i < 2; i++) {
        sq[i].state = SQ_OFF;
        sq[i].pop_timer = 0;
    }

    for (i = 0; i < count; i++) {
        unsigned char r = rand8();
        sq[i].state = SQ_EMERGE;
        sq[i].slot_idx = (unsigned char)(base_slot + i);
        /* Silverback Sasquatch rarer on early rounds, common at Timberline & Lost Lake! */
        sq[i].kind = ((r & 3) == 0 || (cur_loc == LOC_TIMBERLINE && (r & 1) == 0)) ? 1 : 0;
        /* Spawn spaced apart along foreground cover */
        if (count == 2) {
            sq[i].x = (i == 0) ? (unsigned char)(40 + (r & 0x3F)) : (unsigned char)(144 + (r & 0x3F));
        } else {
            sq[i].x = (unsigned char)(36 + (r % 168));
        }
        sq[i].y = 166; /* Hidden right behind rows 20..23 foreground cover! */
        sq[i].dir = (r & 1);
        sq[i].vx = sq[i].dir ? (signed char)(-speed) : (signed char)speed;
        if (sq[i].kind == 1) {
            /* Silverback is slightly quicker! */
            sq[i].vx = (sq[i].vx > 0) ? (signed char)(sq[i].vx + 1) : (signed char)(sq[i].vx - 1);
        }
        sq[i].vy = -1;
        sq[i].anim = 0;
        sq[i].timer = (unsigned char)(210 - (round_num * 10)); /* ~3.5s down to ~2s */
        if (sq[i].timer < 115) sq[i].timer = 115;
        sq[i].sub_timer = 24; /* Emerge frames */
        sq[i].score_code = sq[i].kind ? ((round_num >= 3) ? 3 : 2) : ((round_num >= 3) ? 1 : 0);
    }

    sfx_play(SFX_RUSTLE);
    game_state = ST_WAVE_PLAY;
}

static void register_squatch_hit(unsigned char idx) {
    static const unsigned char pts_hundreds[4] = { 5, 8, 10, 15 };
    sq[idx].state = SQ_HIT;
    sq[idx].sub_timer = 22; /* Brief startled freeze frame! */
    sq[idx].pop_x = sq[idx].x;
    sq[idx].pop_y = (sq[idx].y > 24) ? (unsigned char)(sq[idx].y - 12) : 12;
    sq[idx].pop_timer = 45;

    hits_arr[sq[idx].slot_idx] = 1;
    round_hits++;
    add_score_hundreds(pts_hundreds[sq[idx].score_code]);

    sfx_play(SFX_HIT);
    hud_update_score();
    hud_update_hits(1);
}

static unsigned char is_hittable(unsigned char i) {
    return (sq[i].state == SQ_EMERGE || sq[i].state == SQ_ROAM ||
            sq[i].state == SQ_LOOK || sq[i].state == SQ_ESCAPE);
}

static void fire_zapper_shot(void) {
    unsigned char i;
    unsigned char count = two_squatch ? 2 : 1;
    unsigned char hit_idx = 0xFF;
    unsigned char cheat;

    if (shots_left == 0) {
        sfx_play(SFX_EMPTY);
        return;
    }

    shots_left--;
    sfx_play(SFX_SHOT);

    /* Phase 1: All-black anti-cheat frame (waits past CRT afterglow, catches lamps) */
    oam_clear_all();
    flash_mode = FLASH_BLACK;
    wait_vblank();
    cheat = zapper_poll_black_frame();

    /* Phase 2: White 32x32 hitbox frame for each active Sasquatch */
    if (!cheat) {
        for (i = 0; i < count; i++) {
            if (!is_hittable(i)) continue;
            /* Generous 32x32 pure-white box centered on the 24x32 Sasquatch! */
            draw_zapper_hitbox(
                (sq[i].x > 4) ? (unsigned char)(sq[i].x - 4) : 0,
                sq[i].y,
                4, 4
            );
            flash_mode = FLASH_TARGET;
            wait_vblank();
            if (zapper_poll_target_frame()) {
                hit_idx = i;
                break;
            }
        }
    }

    /* Phase 3: Restore normal palette and update HUD */
    flash_mode = FLASH_NONE;
    pal_dirty = 1;
    hud_update_shots();
    if (hit_idx != 0xFF) {
        register_squatch_hit(hit_idx);
    }
    wait_vblank();
}

static void fire_gamepad_shot(void) {
    unsigned char i;
    unsigned char count = two_squatch ? 2 : 1;
    unsigned char cx = (unsigned char)(cross_x + 8);
    unsigned char cy = (unsigned char)(cross_y + 8);

    if (shots_left == 0) {
        sfx_play(SFX_EMPTY);
        return;
    }

    shots_left--;
    sfx_play(SFX_SHOT);
    hud_update_shots();

    /* Brief 1-frame classic muzzle flash */
    flash_mode = FLASH_BLACK;
    wait_vblank();
    flash_mode = FLASH_NONE;
    pal_dirty = 1;

    for (i = 0; i < count; i++) {
        if (!is_hittable(i)) continue;
        if (cx >= (sq[i].x > 4 ? sq[i].x - 4 : 0) && cx <= sq[i].x + 28 &&
            cy >= sq[i].y && cy <= sq[i].y + 34) {
            register_squatch_hit(i);
            break;
        }
    }
}

static void update_squatches(void) {
    unsigned char i;
    unsigned char count = two_squatch ? 2 : 1;
    unsigned char all_done = 1;
    unsigned char any_escaping = 0;

    /* If out of ammo and targets still alive -> trigger escape! */
    if (shots_left == 0) {
        for (i = 0; i < count; i++) {
            if (sq[i].state == SQ_EMERGE || sq[i].state == SQ_ROAM || sq[i].state == SQ_LOOK) {
                sq[i].state = SQ_ESCAPE;
                sq[i].vx = (sq[i].x < 128) ? -3 : 3;
                sq[i].dir = (sq[i].vx < 0) ? 1 : 0;
            }
        }
    }

    for (i = 0; i < count; i++) {
        Squatch *s = &sq[i];
        if (s->pop_timer > 0) {
            s->pop_timer--;
            if ((s->pop_timer & 3) == 0 && s->pop_y > 16) s->pop_y--;
        }

        switch (s->state) {
            case SQ_EMERGE:
                all_done = 0;
                if (s->y > 134) s->y -= 2;
                if (s->sub_timer > 0) s->sub_timer--;
                else {
                    s->state = SQ_ROAM;
                    s->sub_timer = (unsigned char)(28 + (rand8() & 0x1F));
                }
                break;

            case SQ_ROAM:
                all_done = 0;
                s->anim++;
                if (s->timer > 0) s->timer--;
                else {
                    s->state = SQ_ESCAPE;
                    s->vx = (s->x < 128) ? -3 : 3;
                    s->dir = (s->vx < 0) ? 1 : 0;
                    break;
                }

                /* Horizontal motion across clearing */
                {
                    int nx = (int)s->x + s->vx;
                    if (nx < 20) { nx = 20; s->vx = (signed char)(-s->vx); s->dir = 0; }
                    if (nx > 212) { nx = 212; s->vx = (signed char)(-s->vx); s->dir = 1; }
                    s->x = (unsigned char)nx;
                }
                /* Subtle vertical bobbing/hill terrain traversal */
                if ((s->anim & 3) == 0) {
                    int ny = (int)s->y + s->vy;
                    if (ny < 84) { ny = 84; s->vy = 1; }
                    if (ny > 142) { ny = 142; s->vy = -1; }
                    s->y = (unsigned char)ny;
                }

                /* Periodic direction change or iconic Patterson-Gimlin look-back pause! */
                if (s->sub_timer > 0) {
                    s->sub_timer--;
                } else {
                    unsigned char r = rand8();
                    if ((r & 3) == 0) {
                        /* Brief iconic Look-Back pose! */
                        s->state = SQ_LOOK;
                        s->sub_timer = (unsigned char)(18 + (r & 0x0F));
                    } else {
                        if (r & 4) {
                            s->vx = (signed char)(-s->vx);
                            s->dir = (s->vx < 0) ? 1 : 0;
                        }
                        s->vy = (r & 8) ? -1 : 1;
                        s->sub_timer = (unsigned char)(24 + (r & 0x1F));
                    }
                }
                break;

            case SQ_LOOK:
                all_done = 0;
                if (s->timer > 0) s->timer--;
                if (s->sub_timer > 0) s->sub_timer--;
                else {
                    s->state = SQ_ROAM;
                    s->sub_timer = (unsigned char)(24 + (rand8() & 0x1F));
                }
                break;

            case SQ_ESCAPE:
                all_done = 0;
                any_escaping = 1;
                s->anim++;
                /* Sprint off the side of the forest! */
                if (s->vx < 0) {
                    if (s->x <= 4) {
                        hits_arr[s->slot_idx] = 2;
                        s->state = SQ_GONE;
                    } else {
                        s->x = (unsigned char)(s->x - 3);
                    }
                } else {
                    if (s->x >= 228) {
                        hits_arr[s->slot_idx] = 2;
                        s->state = SQ_GONE;
                    } else {
                        s->x = (unsigned char)(s->x + 3);
                    }
                }
                break;

            case SQ_HIT:
                all_done = 0;
                if (s->sub_timer > 0) s->sub_timer--;
                else s->state = SQ_FALL;
                break;

            case SQ_FALL:
                all_done = 0;
                s->anim++;
                s->y = (unsigned char)(s->y + 3);
                if (s->y >= 170) {
                    s->state = SQ_GONE;
                }
                break;

            default:
                break;
        }
    }

    /* Classic Duck Hunt sky-flash warning when Sasquatch bolts away! */
    if (any_escaping) {
        flash_mode = FLASH_SKY_WARN;
    } else if (flash_mode == FLASH_SKY_WARN) {
        flash_mode = FLASH_NONE;
        pal_dirty = 1;
    }

    if (all_done) {
        /* Determine wave outcome (hit vs laugh taunt!) */
        unsigned char got = 0;
        flash_mode = FLASH_NONE;
        pal_dirty = 1;
        for (i = 0; i < count; i++) {
            if (hits_arr[sq[i].slot_idx] == 1) got++;
        }
        wave_result = got;
        popup_y = 172;
        state_timer = 78;
        sfx_play((wave_result > 0) ? SFX_BLIP : SFX_LAUGH);
        hud_update_hits(0);
        game_state = ST_WAVE_END;
    }
}

static void draw_squatches(void) {
    unsigned char i;
    unsigned char count = two_squatch ? 2 : 1;

    for (i = 0; i < count; i++) {
        Squatch *s = &sq[i];
        unsigned char pal = s->kind ? OAM_PAL2 : OAM_PAL1;
        unsigned char base = SPR_WALK1;
        unsigned char clip_y = 184;

        if (s->pop_timer > 0) {
            draw_score_popup(s->pop_x, s->pop_y, s->score_code);
        }

        if (s->state == SQ_OFF || s->state == SQ_GONE) continue;

        if (s->state == SQ_EMERGE) {
            base = SPR_PEEK;
            clip_y = 160; /* Smoothly rises from behind foreground bushes! */
        } else if (s->state == SQ_ROAM) {
            if (s->vx >= 2 || s->vx <= -2) {
                base = (s->anim & 4) ? SPR_SPRINT : SPR_WALK1;
            } else {
                base = (s->anim & 8) ? SPR_WALK1 : SPR_WALK2;
            }
        } else if (s->state == SQ_LOOK) {
            base = SPR_LOOK;
        } else if (s->state == SQ_ESCAPE) {
            base = (s->anim & 4) ? SPR_SPRINT : SPR_WALK2;
        } else if (s->state == SQ_HIT) {
            base = SPR_HIT;
            /* Draw startled '!' alert bubble & hit burst! */
            if (s->y > 12) {
                oam_spr((unsigned char)(s->x + 8), (unsigned char)(s->y - 10), SPR_ALERT, OAM_PAL3);
            }
            if (s->sub_timer > 12) {
                oam_spr((unsigned char)(s->x + 8), (unsigned char)(s->y + 8),
                        (s->sub_timer & 2) ? SPR_BURST0 : (SPR_BURST0 + 1), OAM_PAL0);
            }
        } else if (s->state == SQ_FALL) {
            base = SPR_FALL;
            clip_y = 160; /* Disappears cleanly behind foreground bushes! */
        }

        draw_squatch_meta(s->x, s->y, base, pal, s->dir, clip_y);
    }
}

/* ============================================================================
 * Main Loop
 * ============================================================================ */

void main(void) {
    static const unsigned char title_row_y[4] = { 152, 168, 184, 200 };
    static const unsigned char loc_row_y[5]   = { 160, 176, 192, 208, 224 };
    unsigned char zap_fired;

    audio_init();
    enter_title_screen();

    while (1) {
        wait_vblank();
        zap_fired = poll_inputs();

        switch (game_state) {
            /* ------------------------------------------------------------
             * TITLE SCREEN
             * ------------------------------------------------------------ */
            case ST_TITLE: {
                unsigned char i;
                /* Animate scenic Sasquatch strolling along Mt. Hood treeline! */
                if (title_sq_pause > 0) {
                    title_sq_pause--;
                } else {
                    if ((nmi_count & 1) == 0) {
                        if (title_sq_dir == 0) {
                            title_sq_x++;
                            if (title_sq_x >= 196) { title_sq_dir = 1; title_sq_pause = 36; }
                        } else {
                            title_sq_x--;
                            if (title_sq_x <= 36) { title_sq_dir = 0; title_sq_pause = 36; }
                        }
                    }
                    if (title_sq_x == 116 && title_sq_pause == 0 && (nmi_count & 1) == 0) {
                        title_sq_pause = 44; /* Pause in center to look back at player! */
                    }
                }

                /* Render Title Screen sprites: Cursor + Strolling Sasquatch */
                oam_clear_all();
                draw_squatch_meta(
                    title_sq_x, 108,
                    (title_sq_pause > 0) ? SPR_LOOK : ((nmi_count & 8) ? SPR_WALK1 : SPR_WALK2),
                    OAM_PAL1, title_sq_dir, 184
                );

                /* Draw gold arrow cursor on active menu row */
                for (i = 0; i < 4; i++) {
                    vq_put_tile(5, (unsigned char)(19 + (i << 1)), (i == menu_cursor) ? T_CURSOR : T_BLACK);
                }

                /* Controller 1 menu navigation */
                if (pad_new & (PAD_DOWN | PAD_SELECT)) {
                    menu_cursor = (unsigned char)((menu_cursor + 1) & 3);
                    sfx_play(SFX_BLIP);
                }
                if (pad_new & PAD_UP) {
                    menu_cursor = (unsigned char)((menu_cursor + 3) & 3);
                    sfx_play(SFX_BLIP);
                }
                if ((pad_new & (PAD_LEFT | PAD_RIGHT)) && menu_cursor == 3) {
                    ctrl_mode ^= 1;
                    sfx_play(SFX_BLIP);
                    vq_put_text(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
                }

                /* Zapper trigger directly shoots menu options OR starts selected option! */
                if (zap_fired) {
                    unsigned char shot_row = zapper_check_menu_rows(title_row_y, 4);
                    if (shot_row != 0xFF) {
                        menu_cursor = shot_row;
                    }
                    /* Trigger activates selected item */
                    if (menu_cursor == 0) start_new_game(LOC_TRILLIUM, 0);
                    else if (menu_cursor == 1) start_new_game(LOC_TRILLIUM, 1);
                    else if (menu_cursor == 2) enter_loc_select_screen();
                    else {
                        ctrl_mode ^= 1;
                        sfx_play(SFX_BLIP);
                        vq_put_text(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
                    }
                    break;
                }

                if (pad_new & (PAD_START | PAD_A)) {
                    sfx_play(SFX_BLIP);
                    if (menu_cursor == 0) start_new_game(LOC_TRILLIUM, 0);
                    else if (menu_cursor == 1) start_new_game(LOC_TRILLIUM, 1);
                    else if (menu_cursor == 2) enter_loc_select_screen();
                    else {
                        ctrl_mode ^= 1;
                        vq_put_text(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
                    }
                }
                break;
            }

            /* ------------------------------------------------------------
             * MT. HOOD LOCATION SELECT SCREEN
             * ------------------------------------------------------------ */
            case ST_LOC_SELECT: {
                unsigned char i;
                oam_clear_all();
                draw_squatch_meta(116, 108, SPR_LOOK, OAM_PAL1, 0, 184);

                for (i = 0; i < 5; i++) {
                    vq_put_tile(5, (unsigned char)(20 + (i << 1)), (i == menu_cursor) ? T_CURSOR : T_BLACK);
                }

                if (pad_new & (PAD_DOWN | PAD_SELECT)) {
                    menu_cursor = (menu_cursor >= 4) ? 0 : (unsigned char)(menu_cursor + 1);
                    sfx_play(SFX_BLIP);
                }
                if (pad_new & PAD_UP) {
                    menu_cursor = (menu_cursor == 0) ? 4 : (unsigned char)(menu_cursor - 1);
                    sfx_play(SFX_BLIP);
                }
                if (pad_new & PAD_B) {
                    sfx_play(SFX_BLIP);
                    enter_title_screen();
                    break;
                }

                if (zap_fired) {
                    unsigned char shot_row = zapper_check_menu_rows(loc_row_y, 5);
                    if (shot_row != 0xFF) menu_cursor = shot_row;
                    if (menu_cursor < NUM_LOCATIONS) {
                        start_new_game(menu_cursor, two_squatch);
                    } else {
                        enter_title_screen();
                    }
                    break;
                }

                if (pad_new & (PAD_START | PAD_A)) {
                    sfx_play(SFX_BLIP);
                    if (menu_cursor < NUM_LOCATIONS) {
                        start_new_game(menu_cursor, two_squatch);
                    } else {
                        enter_title_screen();
                    }
                }
                break;
            }

            /* ------------------------------------------------------------
             * ROUND INTRO BANNER (Shows Round # & Mt. Hood Location Name!)
             * ------------------------------------------------------------ */
            case ST_ROUND_INIT: {
                unsigned char i;
                for (i = 0; i < 10; i++) hits_arr[i] = 0;
                round_hits = 0;
                wave_idx = 0;
                round_quota = (unsigned char)(6 + ((round_num - 1) >> 1));
                if (round_quota > 9) round_quota = 9;

                load_location_screen(1);
                sfx_play(SFX_CLEAR);

                /* Hold intro card ~1.8 seconds (allow early skip with Start/A) */
                for (i = 0; i < 105; i++) {
                    wait_vblank();
                    poll_inputs();
                    oam_clear_all();
                    draw_ambient_sprites();
                    if (pad_new & (PAD_START | PAD_A)) break;
                }

                /* Reload clean location scenery without banner box */
                load_location_screen(0);
                spawn_wave();
                break;
            }

            /* ------------------------------------------------------------
             * LIVE HUNTING WAVE (Zapper & optional Gamepad Crosshair!)
             * ------------------------------------------------------------ */
            case ST_WAVE_PLAY: {
                /* Move optional Gamepad crosshair */
                if (ctrl_mode == 1) {
                    if ((pad_curr & PAD_LEFT) && cross_x > 8) cross_x -= 3;
                    if ((pad_curr & PAD_RIGHT) && cross_x < 232) cross_x += 3;
                    if ((pad_curr & PAD_UP) && cross_y > 12) cross_y -= 3;
                    if ((pad_curr & PAD_DOWN) && cross_y < 172) cross_y += 3;
                }

                /* Check for shot! (Real Zapper always active in Zapper mode; A/B in Gamepad mode) */
                if (ctrl_mode == 0 && zap_fired) {
                    fire_zapper_shot();
                } else if (ctrl_mode == 1 && (pad_new & (PAD_A | PAD_B))) {
                    fire_gamepad_shot();
                }

                update_squatches();
                hud_update_hits(1);

                /* Render sprites */
                oam_clear_all();
                draw_ambient_sprites();
                draw_squatches();
                if (ctrl_mode == 1) {
                    oam_spr(cross_x, cross_y, SPR_CROSS, OAM_PAL0);
                    oam_spr((unsigned char)(cross_x + 8), cross_y, SPR_CROSS + 1, OAM_PAL0);
                    oam_spr(cross_x, (unsigned char)(cross_y + 8), SPR_CROSS + 2, OAM_PAL0);
                    oam_spr((unsigned char)(cross_x + 8), (unsigned char)(cross_y + 8), SPR_CROSS + 3, OAM_PAL0);
                }
                break;
            }

            /* ------------------------------------------------------------
             * WAVE END POPUP (Ranger Thumbs-Up vs Laughing Sasquatch Taunt!)
             * ------------------------------------------------------------ */
            case ST_WAVE_END: {
                unsigned char max_waves = two_squatch ? 5 : 10;

                if (state_timer > 56) {
                    if (popup_y > 136) popup_y -= 2; /* Pop up boldly over foreground bushes! */
                } else if (state_timer < 18) {
                    if (popup_y < 166) popup_y += 2; /* Duck back down behind bushes! */
                }

                oam_clear_all();
                draw_ambient_sprites();
                if (wave_result > 0) {
                    /* Triumphant Mt. Hood Forest Ranger popping up behind bushes! */
                    draw_ranger_meta(116, popup_y, 160);
                } else {
                    /* Cheeky Laughing Sasquatch waving & chuckling behind bushes! */
                    draw_squatch_meta(
                        116, popup_y,
                        (nmi_count & 8) ? SPR_LAUGH1 : SPR_LAUGH2,
                        OAM_PAL1, 0, 160
                    );
                }

                if (state_timer > 0) {
                    state_timer--;
                } else {
                    wave_idx++;
                    if (wave_idx < max_waves) {
                        spawn_wave();
                    } else {
                        game_state = ST_ROUND_END;
                    }
                }
                break;
            }

            /* ------------------------------------------------------------
             * END OF ROUND TALLY & LOCATION PROGRESSION
             * ------------------------------------------------------------ */
            case ST_ROUND_END: {
                unsigned char i, k;
                unsigned char sorted = 0;

                oam_clear_all();
                /* Animate sorting all hits cleanly to the left of the HIT bar! */
                for (i = 0; i < 10; i++) {
                    if (hits_arr[i] == 1) sorted++;
                }
                for (i = 0; i < 10; i++) {
                    hits_arr[i] = (i < sorted) ? 1 : 0;
                    hud_update_hits(0);
                    if (i < sorted) sfx_play(SFX_BLIP);
                    for (k = 0; k < 7; k++) {
                        wait_vblank();
                        oam_clear_all();
                        draw_ambient_sprites();
                    }
                }

                if (round_hits >= round_quota) {
                    /* ROUND CLEARED! Show Perfect Bonus if 10/10! */
                    ppu_off();
                    ppu_write_box_off(4, 4, 24, 8);
                    if (round_hits == 10) {
                        ppu_write_text_off(9, 6, "PERFECT HUNT!");
                        ppu_write_text_off(9, 8, "BONUS +10000");
                        add_score_hundreds(100);
                    } else {
                        ppu_write_text_off(10, 6, "ROUND CLEAR!");
                        ppu_write_text_off(7, 8, "NEXT MT. HOOD LOC");
                    }
                    hud_write_round_off();
                    ppu_on();

                    sfx_play((round_hits == 10) ? SFX_PERFECT : SFX_CLEAR);
                    for (k = 0; k < 120; k++) {
                        wait_vblank();
                        poll_inputs();
                        oam_clear_all();
                        draw_ambient_sprites();
                        if (pad_new & (PAD_START | PAD_A)) break;
                    }

                    /* Advance to next Mt. Hood location! */
                    round_num++;
                    if (round_num > 99) round_num = 99;
                    cur_loc = (unsigned char)((cur_loc + 1) & 3);
                    game_state = ST_ROUND_INIT;
                } else {
                    /* GAME OVER! */
                    ppu_off();
                    ppu_write_box_off(4, 4, 24, 8);
                    ppu_write_text_off(11, 6, "GAME OVER!");
                    ppu_write_text_off(8, 8, "'SQUATCH ESCAPED");
                    hud_write_round_off();
                    ppu_on();

                    sfx_play(SFX_GAMEOVER);
                    popup_y = 136;
                    state_timer = 160;
                    game_state = ST_GAMEOVER;
                }
                break;
            }

            /* ------------------------------------------------------------
             * GAME OVER (Cheeky Sasquatch waves goodbye, press Start/Trigger)
             * ------------------------------------------------------------ */
            case ST_GAMEOVER: {
                oam_clear_all();
                draw_ambient_sprites();
                draw_squatch_meta(
                    116, 136,
                    (nmi_count & 8) ? SPR_LAUGH1 : SPR_LAUGH2,
                    OAM_PAL1, 0, 160
                );

                if (state_timer > 0) {
                    state_timer--;
                } else if (zap_fired || (pad_new & (PAD_START | PAD_A))) {
                    enter_title_screen();
                }
                break;
            }
        }
    }
}
