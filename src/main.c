/* ============================================================================
 * Mt. Hood 'Squatch Hunter — Wii U v6 Story & Bonus Parity Edition (NES CNROM)
 * Plays on original NES hardware + EverDrive + Nintendo Zapper (Port 2) + CRT
 * Also supports optional Controller 1 Gamepad Crosshair mode!
 *
 * Storyline ("The Case of the Knapp's Stolen GEM e4"):
 *   Prologue -> Hole 18 GEM e4 Getaway Cutscene -> Mt. Hood Resort (Welches) ->
 *   Bonus 1: Pub 26 Patio Heist -> Trillium Lake -> Timberline Lodge ->
 *   Bonus 2: Charlie's Bar Heist -> Ramona Falls ->
 *   Bonus 3: Huckleberry Clay Shoot -> Lost Lake Camp ->
 *   Mt. Hood Summit Alpha 'Squatch Boss -> Epilogue!
 * ============================================================================ */

#include "nes.h"
#include "screens_data.h"

/* Game modes */
#define MODE_STORY    0
#define MODE_FREE     1

/* Game states */
#define ST_TITLE      0
#define ST_LOC_SELECT 1
#define ST_STORY      2
#define ST_GETAWAY    3
#define ST_ROUND_INIT 4
#define ST_WAVE_PLAY  5
#define ST_WAVE_END   6
#define ST_ROUND_END  7
#define ST_BONUS_INIT 8
#define ST_BONUS_PLAY 9
#define ST_BONUS_END  10
#define ST_BOSS_INIT  11
#define ST_BOSS_PLAY  12
#define ST_BOSS_END   13
#define ST_RETRY      14
#define ST_GAMEOVER   15

/* Sasquatch states */
#define SQ_OFF     0
#define SQ_WAIT    1
#define SQ_EMERGE  2
#define SQ_ROAM    3
#define SQ_LOOK    4
#define SQ_ESCAPE  5
#define SQ_HIT     6
#define SQ_FALL    7
#define SQ_GONE    8

/* 5 Mt. Hood Tour Locations */
#define LOC_RESORT     0
#define LOC_TRILLIUM   1
#define LOC_TIMBERLINE 2
#define LOC_RAMONA     3
#define LOC_LOSTLAKE   4
#define NUM_LOCATIONS  5

/* 3 Wii U Bonus Stages */
#define BONUS_PUB26    0
#define BONUS_CHARLIES 1
#define BONUS_BERRY    2

/* Bonus target kinds */
#define BT_BEER_SQ     0
#define BT_BEER_GOLD   1
#define BT_SNACK       2  /* Pizza at Pub 26, Pretzel at Charlie's Bar */
#define BT_STAFF       3  /* Friendly Server / Charlie (-500!) */
#define BT_CLAY_BERRY  4  /* Purple Huckleberry Clay Disc */
#define BT_CLAY_PIE    5  /* Fast Golden Pie Tin */

/* 10 Wii U Story Scenes */
#define STORY_INTRO      0
#define STORY_PUB26      1
#define STORY_TRILLIUM   2
#define STORY_TIMBERLINE 3
#define STORY_CHARLIES   4
#define STORY_RAMONA     5
#define STORY_BERRY      6
#define STORY_LOSTLAKE   7
#define STORY_SUMMIT     8
#define STORY_ENDING     9
#define NUM_STORIES      10

/* Shared BG tile constants */
#define T_BLACK      0x01
#define T_BOX_TL     0x04
#define T_BOX_T      0x05
#define T_BOX_TR     0x06
#define T_BOX_L      0x07
#define T_BOX_R      0x08
#define T_BOX_BL     0x09
#define T_BOX_B      0x0A
#define T_BOX_BR     0x0B
#define T_BULLET     0x0C
#define T_SQ_MISS    0x0D
#define T_SQ_HIT     0x0E
#define T_CURSOR     0x0F
#define T_PASSBAR    0x3B
#define T_PLUS       0x3C
#define T_HEART_FULL 0x40
#define T_HEART_EMP  0x41
#define T_HP_FULL    0x42
#define T_HP_EMP     0x43
#define T_QUEST      0x44
#define T_COMMA      0x45

/* Sprite metasprite base tiles matching tools/gen_assets.py */
#define SPR_WHITE        0x01
#define SPR_CROSS        0x02
#define SPR_FLAME0       0x06
#define SPR_GLINT0       0x08
#define SPR_BURST0       0x0A
#define SPR_DIG_5        0x0C
#define SPR_DIG_8        0x0D
#define SPR_DIG_1        0x0E
#define SPR_DIG_0        0x0F
#define SPR_WALK1        0x10
#define SPR_WALK2        0x20
#define SPR_SPRINT       0x30
#define SPR_LOOK         0x40
#define SPR_PEEK         0x50
#define SPR_HIT          0x60
#define SPR_FALL         0x70
#define SPR_LAUGH1       0x80
#define SPR_LAUGH2       0x90
#define SPR_RANGER       0xA0
#define SPR_ALERT        0xB0
#define SPR_DIG_2        0xB1
#define SPR_DIG_MINUS    0xB2
#define SPR_SPARKLE      0xB3
#define SPR_SNOW_SM      0xB4
#define SPR_SNOW_LG      0xB5
#define SPR_UFO0         0xB9
#define SPR_UFO1         0xBF
#define SPR_HIKER0       0xC5
#define SPR_HIKER1       0xCB
#define SPR_BEAR0        0xD1
#define SPR_BEAR1        0xD7
#define SPR_PROP_BUOY    0xDD
#define SPR_PROP_BELL    0xE1
#define SPR_PROP_CONE0   0xE5
#define SPR_PROP_LANTERN 0xE9
#define SPR_BOSS_CROWN   0xED
#define SPR_CROSS_X      0xF4
#define SPR_PLUS1        0xF5
/* Wii U v6 parity sprites packed in unused gaps */
#define SPR_GEM_R0       0x1C
#define SPR_GEM_R1       0x2C
#define SPR_GEM_R2       0x3C
#define SPR_PIZZA        0x4C
#define SPR_PRETZEL      0x5C
#define SPR_BEER         0x6C
#define SPR_BERRY_CLAY   0x6E
#define SPR_PIE_TIN      0x7C
#define SPR_GOLF_FLAG    0x8C
#define SPR_BARTENDER    0xA9
#define SPR_GEM_SQ       0xF6

/* Score popup codes */
#define POP_500     0
#define POP_800     1
#define POP_1000    2
#define POP_1500    3
#define POP_2000    4
#define POP_200     5
#define POP_NEG500  6

/* ============================================================================
 * Palettes (NTSC Hardware Safe — zero forbidden $0D!)
 * ============================================================================ */

static const unsigned char pal_title[32] = {
    0x0F, 0x11, 0x21, 0x30,  /* BG0: Mt. Hood night crest */
    0x0F, 0x0A, 0x1A, 0x2A,  /* BG1: Evergreen pines */
    0x0F, 0x0F, 0x27, 0x38,  /* BG2: Gold/amber title box */
    0x0F, 0x0F, 0x27, 0x30,  /* BG3: Crisp menu text */
    0x0F, 0x0F, 0x27, 0x30,  /* SP0: White hitbox / Gold / Beer / Pie */
    0x0F, 0x07, 0x17, 0x37,  /* SP1: Brown Sasquatch */
    0x0F, 0x0F, 0x1C, 0x30,  /* SP2: Silverback / Alpha / Berry */
    0x0F, 0x0F, 0x16, 0x30,  /* SP3: Red & White GEM e4 / Ranger */
};

static const unsigned char pal_locations[NUM_LOCATIONS][32] = {
    /* 0: MT. HOOD OREGON RESORT (Welches Golf — Hole 18!) */
    {
        0x22, 0x11, 0x2C, 0x30,  /* BG0: Sunny Welches sky & Mt. Hood */
        0x22, 0x0A, 0x1A, 0x2A,  /* BG1: Striped emerald golf fairway & pines */
        0x22, 0x07, 0x27, 0x38,  /* BG2: Sand bunker & Hole 18 tee sign */
        0x22, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x22, 0x0F, 0x27, 0x30,  /* SP0: White hitbox / Golden / Sparkle */
        0x22, 0x07, 0x17, 0x37,  /* SP1: Brown Sasquatch */
        0x22, 0x0F, 0x00, 0x20,  /* SP2: Silverback / Bear / UFO */
        0x22, 0x0F, 0x16, 0x30,  /* SP3: Red & White GEM e4 / Flag / Hiker! */
    },
    /* 1: TRILLIUM LAKE (Dawn Mist) */
    {
        0x21, 0x11, 0x37, 0x30,
        0x21, 0x09, 0x1A, 0x2A,
        0x21, 0x02, 0x12, 0x30,
        0x21, 0x0F, 0x27, 0x30,
        0x21, 0x0F, 0x27, 0x30,
        0x21, 0x07, 0x17, 0x37,
        0x21, 0x0F, 0x00, 0x20,
        0x21, 0x0A, 0x16, 0x37,
    },
    /* 2: TIMBERLINE LODGE (Crisp Alpine Day) */
    {
        0x22, 0x11, 0x2C, 0x30,
        0x22, 0x0A, 0x1A, 0x30,
        0x22, 0x07, 0x17, 0x28,
        0x22, 0x0F, 0x27, 0x30,
        0x22, 0x0F, 0x27, 0x30,
        0x22, 0x07, 0x17, 0x37,
        0x22, 0x0F, 0x00, 0x20,
        0x22, 0x0A, 0x16, 0x37,
    },
    /* 3: RAMONA FALLS (Lush Emerald Forest) */
    {
        0x1C, 0x0F, 0x00, 0x10,
        0x1C, 0x0A, 0x1A, 0x2A,
        0x1C, 0x11, 0x2C, 0x30,
        0x1C, 0x0F, 0x27, 0x30,
        0x1C, 0x0F, 0x27, 0x30,
        0x1C, 0x07, 0x17, 0x37,
        0x1C, 0x0F, 0x00, 0x20,
        0x1C, 0x0A, 0x16, 0x37,
    },
    /* 4: LOST LAKE CAMP (Moonlit Twilight) */
    {
        0x02, 0x01, 0x11, 0x30,
        0x02, 0x0F, 0x0A, 0x1A,
        0x02, 0x07, 0x16, 0x28,
        0x02, 0x0F, 0x27, 0x30,
        0x02, 0x0F, 0x27, 0x30,
        0x02, 0x07, 0x17, 0x37,
        0x02, 0x0F, 0x10, 0x30,
        0x02, 0x0A, 0x16, 0x37,
    },
};

static const unsigned char pal_bonus[3][32] = {
    /* 0: PUB 26 WELCHES (Sunset Hwy 26 Covered Cedar Patio) */
    {
        0x04, 0x15, 0x27, 0x30,  /* BG0: Sunset violet/alpenglow Mt. Hood */
        0x04, 0x0F, 0x0A, 0x1A,  /* BG1: Highway 26 pines */
        0x04, 0x07, 0x17, 0x38,  /* BG2: Warm cedar pergola, bulbs & bar */
        0x04, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x04, 0x0F, 0x27, 0x30,  /* SP0: White hitbox / Golden / Beer pint */
        0x04, 0x07, 0x17, 0x37,  /* SP1: Brown Beer-'Squatch */
        0x04, 0x0F, 0x16, 0x38,  /* SP2: Pepperoni Pizza Slice! */
        0x04, 0x0A, 0x1A, 0x30,  /* SP3: Green-Apron Pub 26 Server! */
    },
    /* 1: CHARLIE'S BAR (Government Camp Cozy Oak Tavern) */
    {
        0x07, 0x11, 0x21, 0x30,  /* BG0: Framed Mt. Hood painting */
        0x07, 0x0F, 0x0A, 0x1A,  /* BG1: Accent */
        0x07, 0x0F, 0x17, 0x38,  /* BG2: Cozy timber walls, oak bar & lamps */
        0x07, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x07, 0x0F, 0x27, 0x30,  /* SP0: White hitbox / Golden / Beer pint */
        0x07, 0x07, 0x17, 0x37,  /* SP1: Brown Beer-'Squatch / Pretzel */
        0x07, 0x0F, 0x27, 0x38,  /* SP2: Salted Pretzel! */
        0x07, 0x0F, 0x16, 0x30,  /* SP3: Friendly Charlie the Bartender! */
    },
    /* 2: HUCKLEBERRY CLAY SHOOT (Ramona Sunset Range!) */
    {
        0x04, 0x15, 0x27, 0x30,  /* BG0: Sunset violet Mt. Hood range */
        0x04, 0x0F, 0x0A, 0x1A,  /* BG1: Ridge pines */
        0x04, 0x0F, 0x27, 0x38,  /* BG2: Accent */
        0x04, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x04, 0x0F, 0x27, 0x30,  /* SP0: White hitbox / Golden Pie Tin! */
        0x04, 0x0F, 0x14, 0x34,  /* SP1: Purple Huckleberry Clay Disc! */
        0x04, 0x0F, 0x28, 0x30,  /* SP2: Gleaming Golden Pie Tin! */
        0x04, 0x0A, 0x16, 0x37,  /* SP3: Burst */
    },
};

static const unsigned char pal_summit[32] = {
    0x01, 0x0F, 0x21, 0x30,
    0x01, 0x0F, 0x00, 0x30,
    0x01, 0x0F, 0x27, 0x30,
    0x01, 0x0F, 0x16, 0x30,
    0x01, 0x0F, 0x21, 0x30,
    0x01, 0x0F, 0x1C, 0x30,
    0x01, 0x0F, 0x16, 0x30,
    0x01, 0x0A, 0x27, 0x37,
};

static const unsigned char loc_chr_bank[NUM_LOCATIONS] = { 0, 1, 2, 3, 3 };
static const unsigned char * const loc_nametables[NUM_LOCATIONS] = {
    nt_resort_rle,
    nt_trillium_rle,
    nt_timberline_rle,
    nt_ramona_rle,
    nt_lostlake_rle,
};
static const char * const loc_names[NUM_LOCATIONS] = {
    "MT. HOOD RESORT ",
    "TRILLIUM LAKE   ",
    "TIMBERLINE LODGE",
    "RAMONA FALLS    ",
    "LOST LAKE CAMP  ",
};
static const char * const loc_subtitles[NUM_LOCATIONS] = {
    "WELCHES HOLE 18",
    "DAWN MIST",
    "ALPINE SNOW",
    "EMERALD FALLS",
    "MOONLIT CAMP",
};

/* Signature interactive stage props (1 per location) */
static const unsigned char prop_x_tbl[NUM_LOCATIONS]   = { 112, 184, 114,  52,  76 };
static const unsigned char prop_y_tbl[NUM_LOCATIONS]   = { 112, 126, 112,  68, 144 };
static const unsigned char prop_spr_tbl[NUM_LOCATIONS] = {
    SPR_GOLF_FLAG, SPR_PROP_BUOY, SPR_PROP_BELL, SPR_PROP_CONE0, SPR_PROP_LANTERN
};
static const unsigned char prop_pal_tbl[NUM_LOCATIONS] = {
    OAM_PAL3, OAM_PAL3, OAM_PAL0, OAM_PAL1, OAM_PAL0
};

/* 10 Wii U v6 Story Cards ("The Case of the Knapp's Stolen GEM e4") */
static const char * const story_headers[NUM_STORIES] = {
    "PROLOGUE: WELCHES!   ",
    "BONUS 1: PUB 26 HEIST",
    "CHAPTER 2: UP HWY 26 ",
    "CHAPTER 3: SNOW TRAIL",
    "BONUS 2: CHARLIE'S   ",
    "CHAPTER 4: CUT OFF!  ",
    "BONUS 3: HUCKLEBERRY ",
    "CHAPTER 5: LAST CAMP ",
    "FINALE: SUMMIT PEAK! ",
    "EPILOGUE: MT. HOOD!  ",
};

static const char * const story_lines[NUM_STORIES][4] = {
    { "HOLE 18 AT MT. HOOD",   "RESORT! A 'SQUATCH",   "SWIPED THE KNAPP'S",   "RED & WHITE GEM E4!" },
    { "HE PARKED THE GEM E4",  "AT PUB 26 FOR COLD",    "PINTS! SAVE THE BEER", "AND SPARE THE STAFF!" },
    { "DAWN AT TRILLIUM",      "LAKE. TIRE TRACKS",     "AND GIANT FOOTPRINTS", "LEAD PAST THE DOCK!" },
    { "GIANT PRINTS BY",       "TIMBERLINE LODGE!",     "HE'S HEADED STRAIGHT", "TO GOVERNMENT CAMP." },
    { "THE 'SQUATCH SLIPPED",  "INTO CHARLIE'S BAR",    "FOR A COLD PINT!",     "SAVE BEER! SPARE HIM!" },
    { "THIRSTY & GRUMPY, HE",  "BOLTED DOWN TRAIL TO",  "RAMONA FALLS.",        "FOLLOW THE MIST!" },
    { "FLYING HUCKLEBERRY",    "CLAYS AND PIE TINS!",   "BLAST 10+ IN 20 SEC",  "FOR +5000 BONUS!" },
    { "MOONLIGHT AT LOST",     "LAKE. HIKERS SAW THE",  "ALPHA CLAN GATHERING", "BY THE EMBERS!" },
    { "TOP OF MT. HOOD! THE",  "ALPHA 'SQUATCH HAS",    "KNAPP'S GEM E4!",      "SHOOT HIS SNOWBALLS!" },
    { "KNAPP'S GEM E4 IS",     "HOME! DRINKS ON US",    "AT CHARLIE'S! WAIT..", "WHO TOOK THE KEYS?" },
};

/* ============================================================================
 * Game State Variables
 * ============================================================================ */

typedef struct {
    unsigned char state;
    unsigned char kind;       /* 0=Brown, 1=Silverback, 2=Golden */
    unsigned char x;
    unsigned char y;
    signed char   vx;
    signed char   vy;
    unsigned char dir;
    unsigned char anim;
    unsigned char timer;
    unsigned char sub_timer;
    unsigned char slot_idx;
    unsigned char score_code;
    unsigned char pop_x;
    unsigned char pop_y;
    unsigned char pop_timer;
} Squatch;

typedef struct {
    unsigned char active;
    unsigned char x;
    unsigned char y;
    signed char   vx;
    unsigned char base_y;
    unsigned char anim;
    unsigned char pop_timer;
    unsigned char pop_x;
    unsigned char pop_y;
} UfoBonus;

typedef struct {
    unsigned char active;
    unsigned char kind;
    unsigned char x;
    unsigned char y;
    signed char   vx;
    unsigned char dir;
    unsigned char anim;
    unsigned char timer;
    unsigned char pop_timer;
} Decoy;

typedef struct {
    unsigned char active;
    unsigned char shot;
    unsigned char x;
    unsigned char y;
    unsigned char pop_timer;
} StageProp;

typedef struct {
    unsigned char active;     /* 0=off, 1=live, 2=popping */
    unsigned char kind;       /* BT_* */
    unsigned char x;
    unsigned char y;
    signed char   vx;
    signed char   vy;
    unsigned char dir;
    unsigned char anim;
    unsigned char grav_cnt;
    unsigned char pop_timer;
    unsigned char pop_x;
    unsigned char pop_y;
    unsigned char pop_code;
} BonusTarget;

typedef struct {
    unsigned char active;
    unsigned char x;
    unsigned char y;
    signed char   vx;
    signed char   vy;
    unsigned char age;
    unsigned char pop_timer;
} Snowball;

static Squatch     sq[2];
static UfoBonus    ufo;
static Decoy       decoy;
static StageProp   prop;
static BonusTarget bt[2];
static Snowball    snow[2];

static unsigned char game_mode;
static unsigned char game_state;
static unsigned char story_scene;
static unsigned char bonus_id;        /* 0=Pub26, 1=Charlie's, 2=Huckleberry Clay */
static unsigned char retry_target;

static unsigned char menu_cursor;
static unsigned char ctrl_mode;
static unsigned char two_squatch;
static unsigned char cur_loc;
static unsigned char round_num;
static unsigned char round_targets;
static unsigned char wave_idx;
static unsigned char shots_left;
static unsigned char hits_arr[10];
static unsigned char round_hits;
static unsigned char round_quota;
static unsigned char wave_result;
static unsigned char decoy_scolded;
static unsigned char golden_seen;
static unsigned char popup_y;
static unsigned char state_timer;
static unsigned char oam_idx;

/* Bonus Stage (20 sec countdown) & Getaway cutscene state */
static unsigned char bonus_sub;
static unsigned char bonus_sec;
static unsigned char bonus_saved;
static unsigned char bonus_missed;
static unsigned char bonus_spawn_cd;
static unsigned char bonus_shot_cd;
static unsigned char cut_timer;
static unsigned char cut_cart_x;

/* Summit Boss state */
static unsigned char boss_hp;
static unsigned char player_hearts;
static unsigned char boss_state;
static unsigned char boss_crag;
static unsigned char boss_x;
static unsigned char boss_y;
static signed char   boss_vx;
static unsigned char boss_dir;
static unsigned char boss_timer;
static unsigned char boss_hit_flash;
static unsigned char boss_cooldown;
static unsigned char hurt_flash;

/* Crosshair & Input */
static unsigned char cross_x;
static unsigned char cross_y;
static unsigned char pad_curr;
static unsigned char pad_prev;
static unsigned char pad_new;
static unsigned char zap_prev;
static unsigned char zap_debounce;

/* Title demo Sasquatch */
static unsigned char title_sq_x;
static unsigned char title_sq_dir;
static unsigned char title_sq_pause;

/* 6-digit BCD scores */
static unsigned char score_d[6];
static unsigned char hi_score_d[6];
static unsigned char stage_start_score_d[6];

static unsigned int rng_seed = 0x5A3D;

static unsigned char rand8(void) {
    unsigned char lsb = (unsigned char)(rng_seed & 1);
    rng_seed >>= 1;
    if (lsb) rng_seed ^= 0xB400;
    return (unsigned char)(rng_seed & 0xFF);
}

/* ============================================================================
 * Core Helpers (Compact 6502-friendly)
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
    if (c == '+') return T_PLUS;
    if (c == '?') return T_QUEST;
    if (c == ',') return T_COMMA;
    if (c == '&') return T_PLUS;
    return T_BLACK;
}

static unsigned char hit_rect(unsigned char cx, unsigned char cy,
                              unsigned char x, unsigned char y,
                              unsigned char w, unsigned char h) {
    unsigned char x0 = (x > 4) ? (unsigned char)(x - 4) : 0;
    unsigned char y0 = (y > 4) ? (unsigned char)(y - 4) : 0;
    return (cx >= x0 && cx <= (unsigned char)(x + w) &&
            cy >= y0 && cy <= (unsigned char)(y + h));
}

static void copy_score(unsigned char *dst, const unsigned char *src) {
    unsigned char i;
    for (i = 0; i < 6; i++) dst[i] = src[i];
}

static void add_score_hundreds(unsigned char hundreds) {
    unsigned char carry = hundreds;
    signed char i = 3;
    while (i >= 0 && carry > 0) {
        unsigned char sum = (unsigned char)(score_d[i] + carry);
        carry = 0;
        while (sum >= 10) { sum -= 10; carry++; }
        score_d[i] = sum;
        i--;
    }
    for (i = 0; i < 6; i++) {
        if (score_d[i] > hi_score_d[i]) { copy_score(hi_score_d, score_d); break; }
        else if (score_d[i] < hi_score_d[i]) break;
    }
}

static void sub_score_hundreds(unsigned char hundreds) {
    unsigned char borrow = hundreds;
    signed char i;
    if (score_d[0] == 0 && score_d[1] == 0 && score_d[2] == 0 && score_d[3] <= borrow) {
        score_d[3] = 0;
        return;
    }
    for (i = 3; i >= 0 && borrow > 0; i--) {
        if (score_d[i] >= borrow) {
            score_d[i] = (unsigned char)(score_d[i] - borrow);
            borrow = 0;
        } else {
            score_d[i] = (unsigned char)(score_d[i] + 10 - borrow);
            borrow = 1;
        }
    }
}

static void vq_begin(unsigned int addr, unsigned char len) {
    if (vram_buf_len + 3 + len >= 96) wait_vblank();
    vram_buf[vram_buf_len++] = (unsigned char)(addr >> 8);
    vram_buf[vram_buf_len++] = (unsigned char)(addr & 0xFF);
    vram_buf[vram_buf_len++] = len;
}

static void vq_put_tile(unsigned char tx, unsigned char ty, unsigned char tile) {
    vq_begin(0x2000 + ((unsigned int)ty << 5) + tx, 1);
    vram_buf[vram_buf_len++] = tile;
}

static void vq_put_text(unsigned char tx, unsigned char ty, const char *s) {
    unsigned char len = 0, i;
    while (s[len] != '\0') len++;
    if (len == 0) return;
    vq_begin(0x2000 + ((unsigned int)ty << 5) + tx, len);
    for (i = 0; i < len; i++) vram_buf[vram_buf_len++] = char_to_tile(s[i]);
}

static void ppu_set_addr(unsigned int addr) {
    volatile unsigned char dummy = *(volatile unsigned char *)0x2002;
    (void)dummy;
    *(volatile unsigned char *)0x2006 = (unsigned char)(addr >> 8);
    *(volatile unsigned char *)0x2006 = (unsigned char)(addr & 0xFF);
}

static void ppu_write_text_off(unsigned char tx, unsigned char ty, const char *s) {
    ppu_set_addr(0x2000 + ((unsigned int)ty << 5) + tx);
    while (*s) *(volatile unsigned char *)0x2007 = char_to_tile(*s++);
}

static void ppu_write_score_off(unsigned char tx, unsigned char ty, const unsigned char *sc) {
    unsigned char i;
    ppu_set_addr(0x2000 + ((unsigned int)ty << 5) + tx);
    for (i = 0; i < 6; i++) *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + sc[i]);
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
    for (y = 1; y <= 2; y++) {
        ppu_set_addr(0x23C0 + (y << 3) + 1);
        for (x = 1; x <= 6; x++) *(volatile unsigned char *)0x2007 = 0xFF;
    }
}

static void load_palette(const unsigned char *p) {
    unsigned char i;
    for (i = 0; i < 32; i++) pal_buf[i] = p[i];
    pal_dirty = 1;
}

static void oam_clear_all(void) {
    unsigned char i = 0;
    do { oam_buf[i] = 0xFF; i += 4; } while (i != 0);
    oam_idx = 0;
}

static void oam_spr(unsigned char x, unsigned char y, unsigned char tile, unsigned char attr) {
    if (oam_idx >= 252) return;
    oam_buf[oam_idx++] = y;
    oam_buf[oam_idx++] = tile;
    oam_buf[oam_idx++] = attr;
    oam_buf[oam_idx++] = x;
}

static void draw_meta(unsigned char x, unsigned char y, unsigned char base_tile,
                      unsigned char w, unsigned char h, unsigned char pal,
                      unsigned char flip_h, unsigned char clip_y) {
    unsigned char r, c, row_t = base_tile;
    unsigned char attr = (pal & 3) | (flip_h ? OAM_FLIP_H : 0);
    for (r = 0; r < h; r++) {
        unsigned char sy = (unsigned char)(y + (r << 3));
        if (sy < clip_y) {
            for (c = 0; c < w; c++) {
                unsigned char sc = flip_h ? (unsigned char)(w - 1 - c) : c;
                oam_spr((unsigned char)(x + (c << 3)), sy, (unsigned char)(row_t + sc), attr);
            }
        }
        row_t = (unsigned char)(row_t + w);
    }
}

static void draw_squatch_meta(unsigned char x, unsigned char y, unsigned char base_tile,
                              unsigned char pal, unsigned char flip_h, unsigned char clip_y) {
    draw_meta(x, y, base_tile, 3, 4, pal, flip_h, clip_y);
}

static void begin_screen(unsigned char bank, const unsigned char *nt, const unsigned char *pal) {
    ppu_off();
    flash_mode = FLASH_NONE;
    vram_buf_len = 0;
    oam_clear_all();
    cnrom_bank(bank);
    vram_unrle(nt);
    load_palette(pal);
}

static void draw_gem_e4(unsigned char x, unsigned char y, unsigned char with_driver) {
    /* Knapp's Red & White GEM e4 (32x24 across 3 packed rows + optional 'Squatch driver!) */
    if (with_driver) {
        draw_meta((unsigned char)(x + 8), (unsigned char)(y + 4), SPR_GEM_SQ, 2, 1, OAM_PAL1, 0, 184);
    }
    draw_meta(x, y, SPR_GEM_R0, 4, 1, OAM_PAL3, 0, 184);
    draw_meta(x, (unsigned char)(y + 8), SPR_GEM_R1, 4, 1, OAM_PAL3, 0, 184);
    draw_meta(x, (unsigned char)(y + 16), SPR_GEM_R2, 4, 1, OAM_PAL3, 0, 184);
}

static void draw_zapper_hitbox(unsigned char x, unsigned char y, unsigned char w_tiles, unsigned char h_tiles) {
    unsigned char r, c;
    oam_clear_all();
    for (r = 0; r < h_tiles; r++) {
        for (c = 0; c < w_tiles; c++) {
            oam_spr((unsigned char)(x + (c << 3)), (unsigned char)(y + (r << 3)), SPR_WHITE, OAM_PAL0);
        }
    }
}

static unsigned char zapper_test_box(unsigned char x, unsigned char y, unsigned char w_tiles, unsigned char h_tiles) {
    draw_zapper_hitbox(x, y, w_tiles, h_tiles);
    flash_mode = FLASH_TARGET;
    wait_vblank();
    return zapper_poll_target_frame();
}

static unsigned char zapper_begin_shot(void) {
    oam_clear_all();
    flash_mode = FLASH_BLACK;
    wait_vblank();
    return zapper_poll_black_frame();
}

static void flash_restore(void) {
    flash_mode = FLASH_NONE;
    pal_dirty = 1;
}

static void draw_score_popup(unsigned char x, unsigned char y, unsigned char code) {
    static const unsigned char pop_tbl[7][4] = {
        { SPR_DIG_5,     SPR_DIG_0, SPR_DIG_0, 0         },
        { SPR_DIG_8,     SPR_DIG_0, SPR_DIG_0, 0         },
        { SPR_DIG_1,     SPR_DIG_0, SPR_DIG_0, SPR_DIG_0 },
        { SPR_DIG_1,     SPR_DIG_5, SPR_DIG_0, SPR_DIG_0 },
        { SPR_DIG_2,     SPR_DIG_0, SPR_DIG_0, SPR_DIG_0 },
        { SPR_DIG_2,     SPR_DIG_0, SPR_DIG_0, 0         },
        { SPR_DIG_MINUS, SPR_DIG_5, SPR_DIG_0, SPR_DIG_0 },
    };
    unsigned char i;
    unsigned char pal = (code == POP_NEG500) ? OAM_PAL3 : OAM_PAL0;
    for (i = 0; i < 4; i++) {
        unsigned char t = pop_tbl[code][i];
        if (t != 0) oam_spr((unsigned char)(x + (i << 3)), y, t, pal);
    }
}

static void draw_crosshair_if_gamepad(void) {
    if (ctrl_mode == 1) draw_meta(cross_x, cross_y, SPR_CROSS, 2, 2, OAM_PAL0, 0, 200);
}

static void update_gamepad_crosshair(void) {
    if (ctrl_mode == 1) {
        if ((pad_curr & PAD_LEFT) && cross_x > 8) cross_x -= 3;
        if ((pad_curr & PAD_RIGHT) && cross_x < 232) cross_x += 3;
        if ((pad_curr & PAD_UP) && cross_y > 12) cross_y -= 3;
        if ((pad_curr & PAD_DOWN) && cross_y < 172) cross_y += 3;
    }
}

/* ============================================================================
 * HUD Updates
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
    for (i = 0; i < 6; i++) vram_buf[vram_buf_len++] = (unsigned char)(0x10 + score_d[i]);
}

static void hud_update_hits(unsigned char blink_active) {
    unsigned char i;
    unsigned char is_two = (game_mode == MODE_FREE && two_squatch);
    unsigned char base_slot = is_two ? (unsigned char)(wave_idx << 1) : wave_idx;
    unsigned char active_cnt = is_two ? 2 : 1;
    vq_begin(0x2000 + (26u << 5) + 12, 10);
    for (i = 0; i < 10; i++) {
        unsigned char t = T_BLACK;
        if (i < round_targets) {
            t = T_SQ_MISS;
            if (hits_arr[i] == 1) t = T_SQ_HIT;
            else if (blink_active && i >= base_slot && i < base_slot + active_cnt)
                t = (nmi_count & 0x08) ? T_BLACK : T_SQ_MISS;
        }
        vram_buf[vram_buf_len++] = t;
    }
}

static void hud_update_bonus_bar(void) {
    unsigned char t10 = 0, t1 = bonus_sec;
    unsigned char s10 = 0, s1 = bonus_saved;
    while (t1 >= 10) { t1 -= 10; t10++; }
    while (s1 >= 10) { s1 -= 10; s10++; }
    vq_begin(0x2000 + (26u << 5) + 2, 3);
    vram_buf[vram_buf_len++] = (unsigned char)(0x10 + t10);
    vram_buf[vram_buf_len++] = (unsigned char)(0x10 + t1);
    vram_buf[vram_buf_len++] = (unsigned char)(0x20 + ('S' - 'A'));
    vq_begin(0x2000 + (26u << 5) + 13, 2);
    vram_buf[vram_buf_len++] = (unsigned char)(0x10 + s10);
    vram_buf[vram_buf_len++] = (unsigned char)(0x10 + s1);
    if (bonus_id != BONUS_BERRY) {
        vq_put_tile(20, 26, (unsigned char)(0x10 + ((bonus_missed < 10) ? bonus_missed : 9)));
    }
}

static void hud_update_boss_bars(void) {
    unsigned char i;
    vq_begin(0x2000 + (26u << 5) + 2, 3);
    for (i = 0; i < 3; i++) vram_buf[vram_buf_len++] = (i < player_hearts) ? T_HEART_FULL : T_HEART_EMP;
    vq_begin(0x2000 + (26u << 5) + 12, 10);
    for (i = 0; i < 10; i++) vram_buf[vram_buf_len++] = (i < boss_hp) ? T_HP_FULL : T_HP_EMP;
}

static void hud_write_round_off(void) {
    char rbuf[5];
    unsigned char tens = 0, ones = round_num, i;
    while (ones >= 10) { ones -= 10; tens++; }
    rbuf[0] = (game_mode == MODE_STORY) ? 'S' : 'R';
    rbuf[1] = '=';
    rbuf[2] = (char)('0' + tens);
    rbuf[3] = (char)('0' + ones);
    rbuf[4] = '\0';
    ppu_write_text_off(2, 24, rbuf);
    ppu_write_text_off(8, 24, loc_names[cur_loc]);

    ppu_set_addr(0x2000 + (27u << 5) + 12);
    for (i = 0; i < 10; i++) *(volatile unsigned char *)0x2007 = (i < round_quota) ? T_PASSBAR : T_BLACK;
    ppu_write_score_off(24, 26, score_d);
    ppu_set_addr(0x2000 + (26u << 5) + 12);
    for (i = 0; i < 10; i++) {
        unsigned char t = T_BLACK;
        if (i < round_targets) t = (hits_arr[i] == 1) ? T_SQ_HIT : T_SQ_MISS;
        *(volatile unsigned char *)0x2007 = t;
    }
}

/* ============================================================================
 * Input & Zapper Menu Polling
 * ============================================================================ */

static unsigned char poll_inputs(void) {
    unsigned char zap_now, zap_edge = 0;
    pad_prev = pad_curr;
    pad_curr = pad_read();
    pad_new = (unsigned char)(pad_curr & (unsigned char)(~pad_prev));
    rng_seed ^= ((unsigned int)nmi_count << 8) ^ pad_curr;
    rand8();
    zap_now = zapper_trigger_raw();
    if (zap_debounce > 0) zap_debounce--;
    else if (zap_now && !zap_prev) { zap_edge = 1; zap_debounce = 10; }
    zap_prev = zap_now;
    return zap_edge;
}

static unsigned char zapper_check_menu_rows(const unsigned char *row_y, unsigned char count) {
    unsigned char i, matched = 0xFF;
    sfx_play(SFX_SHOT);
    if (!zapper_begin_shot()) {
        for (i = 0; i < count; i++) {
            if (zapper_test_box(56, row_y[i], 16, 2)) { matched = i; break; }
        }
    }
    oam_clear_all();
    flash_restore();
    wait_vblank();
    return matched;
}

/* ============================================================================
 * Ambient Sprites & Hold Helper
 * ============================================================================ */

static void draw_ambient_sprites(void) {
    unsigned char f = (nmi_count >> 3) & 1;
    if (cur_loc == LOC_LOSTLAKE) {
        oam_spr(148, 144, (unsigned char)(SPR_FLAME0 + f), OAM_PAL3);
        oam_spr(155, 142, (unsigned char)(SPR_FLAME0 + (f ^ 1)), OAM_PAL3);
        oam_spr(161, 145, (unsigned char)(SPR_FLAME0 + f), OAM_PAL3);
    } else if (cur_loc == LOC_RAMONA) {
        oam_spr(116, (unsigned char)(40 + ((nmi_count * 2) & 0x5F)), (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
        oam_spr(134, (unsigned char)(48 + (((nmi_count * 2) + 48) & 0x5F)), (unsigned char)(SPR_GLINT0 + (f ^ 1)), OAM_PAL0);
    } else if (cur_loc == LOC_TRILLIUM) {
        oam_spr((nmi_count & 0x20) ? 164 : 92, (nmi_count & 0x20) ? 132 : 124, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
    } else if (cur_loc == LOC_TIMBERLINE) {
        oam_spr((unsigned char)(32 + ((nmi_count >> 1) & 0x7F)), (unsigned char)(48 + (nmi_count & 0x3F)), (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
    }
}

static void draw_blizzard_ambient(void) {
    unsigned char i;
    unsigned char bx = (unsigned char)(nmi_count + (nmi_count << 1));
    unsigned char by = (unsigned char)(nmi_count << 1);
    for (i = 0; i < 4; i++) {
        oam_spr(bx, (unsigned char)(16 + (by & 0x7F)),
                (unsigned char)(SPR_GLINT0 + (((nmi_count >> 2) + i) & 1)), OAM_PAL0);
        bx = (unsigned char)(bx + 64);
        by = (unsigned char)(by + 37);
    }
}

/* Hold banner with optional ambient animation (0=none, 1=loc, 2=blizzard), skippable with Start/A */
static void hold_banner(unsigned char frames, unsigned char amb) {
    unsigned char i;
    for (i = 0; i < frames; i++) {
        wait_vblank();
        poll_inputs();
        oam_clear_all();
        if (amb == 1) draw_ambient_sprites();
        else if (amb == 2) draw_blizzard_ambient();
        if (pad_new & (PAD_START | PAD_A)) break;
    }
}

/* ============================================================================
 * Screen Loaders
 * ============================================================================ */

static void enter_title_screen(void) {
    begin_screen(0, nt_title_rle, pal_title);
    ppu_write_text_off(7, 23, two_squatch ? "MODE: 2-'SQUATCH" : "MODE: 1-'SQUATCH");
    ppu_write_text_off(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
    ppu_write_score_off(16, 27, hi_score_d);
    ppu_on();

    menu_cursor = 0;
    title_sq_x = 40;
    title_sq_dir = 0;
    title_sq_pause = 0;
    game_state = ST_TITLE;
    music_play(MUS_TITLE);
}

static void enter_loc_select_screen(void) {
    static const char * const loc_menu[10] = {
        "1. MT. HOOD RESORT",
        "2. TRILLIUM LAKE",
        "3. TIMBERLINE LODGE",
        "4. RAMONA FALLS",
        "5. LOST LAKE CAMP",
        "B1. PUB 26 HEIST",
        "B2. CHARLIE'S BAR",
        "B3. HUCKLEBERRY CLAY",
        "BOSS: SUMMIT PEAK",
        "BACK TO TITLE",
    };
    unsigned char ty, tx, i;
    begin_screen(0, nt_title_rle, pal_title);

    /* Clear rows 6..29 cleanly so all 10 stage rows fit safely inside CRT overscan! */
    for (ty = 6; ty < 30; ty++) {
        ppu_set_addr(0x2000 + ((unsigned int)ty << 5));
        for (tx = 0; tx < 32; tx++) *(volatile unsigned char *)0x2007 = T_BLACK;
    }
    /* Attr row 1: keep gold title border (BG2) on rows 4..5, crisp text (BG3) on rows 6..7! */
    ppu_set_addr(0x23C0 + 8);
    for (tx = 0; tx < 8; tx++) *(volatile unsigned char *)0x2007 = 0xFA;
    for (ty = 2; ty < 8; ty++) {
        ppu_set_addr(0x23C0 + (ty << 3));
        for (tx = 0; tx < 8; tx++) *(volatile unsigned char *)0x2007 = 0xFF;
    }

    ppu_write_text_off(7, 6, "SELECT MT. HOOD:");
    for (i = 0; i < 10; i++) {
        ppu_write_text_off(7, (unsigned char)(8 + (i << 1)), loc_menu[i]);
    }
    ppu_on();

    menu_cursor = 0;
    game_state = ST_LOC_SELECT;
}

static void enter_story_scene(unsigned char scene_id) {
    unsigned char i;
    story_scene = scene_id;
    begin_screen(0, nt_story_rle, pal_title);

    ppu_write_text_off(5, 2, story_headers[scene_id]);
    for (i = 0; i < 4; i++) {
        ppu_write_text_off(9, (unsigned char)(15 + (i << 1)), story_lines[scene_id][i]);
    }
    if (scene_id == STORY_ENDING) {
        ppu_write_text_off(9, 23, "FINAL SCORE:");
        ppu_write_score_off(22, 23, score_d);
    }
    ppu_on();

    state_timer = 22;
    game_state = ST_STORY;
    if (scene_id == STORY_ENDING) {
        music_play(MUS_STOP);
        sfx_play(SFX_VICTORY);
    } else {
        music_play(MUS_STORY);
    }
}

static void enter_getaway_cutscene(void) {
    cur_loc = LOC_RESORT;
    round_num = 1;
    begin_screen(0, nt_resort_rle, pal_locations[LOC_RESORT]);
    ppu_write_text_off(2, 24, "CUT ");
    ppu_write_text_off(8, 24, "HOLE 18 GETAWAY!");
    ppu_write_text_off(9, 26, "STOLEN GEM E4");
    ppu_write_text_off(9, 27, "TRIGGER: SKIP");
    ppu_write_score_off(24, 26, score_d);
    ppu_on();

    cut_timer = 0;
    cut_cart_x = 84;
    music_play(MUS_STORY);
    game_state = ST_GETAWAY;
}

static void start_story_hunt(void) {
    unsigned char i;
    game_mode = MODE_STORY;
    cur_loc = LOC_RESORT;
    round_num = 1;
    for (i = 0; i < 6; i++) score_d[i] = 0;
    copy_score(stage_start_score_d, score_d);
    cross_x = 120;
    cross_y = 112;
    enter_story_scene(STORY_INTRO);
}

static void start_free_stage(unsigned char sel) {
    unsigned char i;
    music_play(MUS_STOP);
    game_mode = MODE_FREE;
    for (i = 0; i < 6; i++) score_d[i] = 0;
    copy_score(stage_start_score_d, score_d);
    cross_x = 120;
    cross_y = 112;

    if (sel < NUM_LOCATIONS) {
        cur_loc = sel;
        round_num = 1;
        game_state = ST_ROUND_INIT;
    } else if (sel < 8) {
        bonus_id = (unsigned char)(sel - 5);
        game_state = ST_BONUS_INIT;
    } else {
        game_state = ST_BOSS_INIT;
    }
}

static void enter_retry_screen(unsigned char target_state, const char *reason) {
    music_play(MUS_STOP);
    retry_target = target_state;
    ppu_off();
    flash_mode = FLASH_NONE;
    vram_buf_len = 0;
    oam_clear_all();
    ppu_write_box_off(4, 4, 24, 9);
    ppu_write_text_off(7, 5, reason);
    ppu_write_text_off(8, 7, "RETRY STAGE");
    ppu_write_text_off(8, 9, "QUIT TO TITLE");
    ppu_write_text_off(6, 11, "STAGE PTS RESET");
    ppu_on();

    sfx_play(SFX_GAMEOVER);
    menu_cursor = 0;
    state_timer = 24;
    game_state = ST_RETRY;
}

static void load_location_screen(unsigned char show_intro_banner) {
    begin_screen(loc_chr_bank[cur_loc], loc_nametables[cur_loc], pal_locations[cur_loc]);
    hud_write_round_off();

    if (show_intro_banner) {
        ppu_write_box_off(4, 4, 24, 8);
        if (game_mode == MODE_STORY) {
            ppu_write_text_off(12, 5, "STAGE ");
            ppu_set_addr(0x2000 + (5u << 5) + 18);
            *(volatile unsigned char *)0x2007 = (unsigned char)(0x11 + cur_loc);
        } else {
            unsigned char t10 = 0, t1 = round_num;
            while (t1 >= 10) { t1 -= 10; t10++; }
            ppu_write_text_off(12, 5, "ROUND ");
            ppu_set_addr(0x2000 + (5u << 5) + 18);
            *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + t10);
            *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + t1);
        }
        ppu_write_text_off(8, 7, loc_names[cur_loc]);
        ppu_write_text_off(9, 8, loc_subtitles[cur_loc]);
        if (round_targets == 6) {
            ppu_write_text_off(10, 10, "HIT 4 OF 6 ");
        } else {
            ppu_write_text_off(10, 10, "HIT   OF 10");
            ppu_set_addr(0x2000 + (10u << 5) + 14);
            *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + round_quota);
        }
    }
    ppu_on();
}

/* ============================================================================
 * Regular Hunt: Sasquatches, Golden 'Squatch, UFO, Friendly Decoys & Props
 * ============================================================================ */

static void spawn_wave(void) {
    unsigned char i;
    unsigned char is_two = (game_mode == MODE_FREE && two_squatch);
    unsigned char count = is_two ? 2 : 1;
    unsigned char base_slot = is_two ? (unsigned char)(wave_idx << 1) : wave_idx;
    unsigned char speed = (unsigned char)(1 + (round_num >> 1));
    unsigned char r = rand8();
    unsigned char spawn_decoy = 0;

    if (speed > 3) speed = 3;
    shots_left = 3;
    decoy_scolded = 0;
    hud_update_shots();
    flash_mode = FLASH_NONE;

    sq[0].state = SQ_OFF; sq[0].pop_timer = 0;
    sq[1].state = SQ_OFF; sq[1].pop_timer = 0;

    if (!prop.shot && wave_idx >= 1) {
        prop.active = 1;
        prop.x = prop_x_tbl[cur_loc];
        prop.y = prop_y_tbl[cur_loc];
    } else prop.active = 0;
    prop.pop_timer = 0;

    ufo.active = 0; ufo.pop_timer = 0;
    if (wave_idx == 2 || wave_idx == 4 || (r & 3) == 0) {
        ufo.active = 1;
        ufo.vx = (r & 4) ? -2 : 2;
        ufo.x = (ufo.vx > 0) ? 4 : 226;
        ufo.base_y = (unsigned char)(26 + (r & 0x18));
        ufo.y = ufo.base_y;
        ufo.anim = 0;
    }

    decoy.active = 0; decoy.pop_timer = 0;
    if (!is_two && (wave_idx == 1 || wave_idx == 3 || ((r >> 3) & 3) == 0)) {
        spawn_decoy = 1;
        decoy.active = 1;
        if (cur_loc == LOC_TIMBERLINE || cur_loc == LOC_RESORT) decoy.kind = 0;
        else if (cur_loc == LOC_RAMONA) decoy.kind = 1;
        else decoy.kind = (r & 1);
        decoy.dir = (r & 2) ? 1 : 0;
        decoy.x = decoy.dir ? 216 : 16;
        decoy.y = decoy.kind ? 142 : 134;
        decoy.vx = decoy.dir ? -1 : 1;
        decoy.anim = 0;
        decoy.timer = 170;
    }

    for (i = 0; i < count; i++) {
        Squatch *s = i ? &sq[1] : &sq[0];
        unsigned char r2 = rand8();
        s->slot_idx = (unsigned char)(base_slot + i);
        if ((!golden_seen && wave_idx >= 4 && i == 0) || (r2 < 46)) {
            s->kind = 2; golden_seen = 1;
        } else {
            s->kind = ((r2 & 3) == 0 || (cur_loc == LOC_TIMBERLINE && (r2 & 1) == 0)) ? 1 : 0;
        }
        if (count == 2) s->x = (i == 0) ? (unsigned char)(40 + (r2 & 0x3F)) : (unsigned char)(144 + (r2 & 0x3F));
        else { if (r2 >= 168) r2 -= 168; s->x = (unsigned char)(36 + r2); }
        s->y = 166;
        s->dir = (r2 & 1);
        s->vx = s->dir ? (signed char)(-speed) : (signed char)speed;
        if (s->kind >= 1) s->vx = (s->vx > 0) ? (signed char)(s->vx + 1) : (signed char)(s->vx - 1);
        s->vy = -1;
        s->anim = 0;
        s->timer = (unsigned char)(210 - (round_num << 3));
        if (s->timer < 120) s->timer = 120;
        if (spawn_decoy && wave_idx == 3 && i == 0) { s->state = SQ_WAIT; s->sub_timer = 34; }
        else { s->state = SQ_EMERGE; s->sub_timer = 24; }
        if (s->kind == 2) s->score_code = POP_2000;
        else if (s->kind == 1) s->score_code = (round_num >= 3) ? POP_1500 : POP_1000;
        else s->score_code = (round_num >= 3) ? POP_800 : POP_500;
    }

    sfx_play(ufo.active ? SFX_UFO : SFX_RUSTLE);
    game_state = ST_WAVE_PLAY;
}

static void register_squatch_hit(unsigned char idx) {
    static const unsigned char pts_h[5] = { 5, 8, 10, 15, 20 };
    Squatch *s = idx ? &sq[1] : &sq[0];
    s->state = SQ_HIT;
    s->sub_timer = 22;
    s->pop_x = s->x;
    s->pop_y = (s->y > 24) ? (unsigned char)(s->y - 12) : 12;
    s->pop_timer = 45;
    hits_arr[s->slot_idx] = 1;
    round_hits++;
    add_score_hundreds(pts_h[s->score_code]);
    sfx_play((s->kind == 2) ? SFX_GOLD : SFX_HIT);
    hud_update_score();
    hud_update_hits(1);
}

static unsigned char is_hittable(unsigned char i) {
    Squatch *s = i ? &sq[1] : &sq[0];
    return (s->state >= SQ_EMERGE && s->state <= SQ_ESCAPE);
}

static void apply_hunt_hit(unsigned char hit_type, unsigned char hit_idx) {
    if (hit_type == 1) {
        register_squatch_hit(hit_idx);
    } else if (hit_type == 2) {
        ufo.active = 2; ufo.pop_x = ufo.x; ufo.pop_y = ufo.y; ufo.pop_timer = 42;
        add_score_hundreds(15); sfx_play(SFX_GOLD); hud_update_score();
    } else if (hit_type == 3) {
        prop.active = 0; prop.shot = 1; prop.pop_timer = 42;
        add_score_hundreds(10); if (shots_left < 3) shots_left++;
        sfx_play(SFX_PROP); hud_update_shots(); hud_update_score();
    } else if (hit_type == 4) {
        decoy.active = 2; decoy.pop_timer = 46; decoy_scolded = 1;
        sub_score_hundreds(5); sfx_play(SFX_DECOY); hud_update_score();
    }
}

static void fire_hunt_shot(unsigned char is_zapper) {
    unsigned char i;
    unsigned char count = (game_mode == MODE_FREE && two_squatch) ? 2 : 1;
    unsigned char hit_type = 0, hit_idx = 0;

    if (shots_left == 0) { sfx_play(SFX_EMPTY); return; }
    shots_left--;
    sfx_play(SFX_SHOT);

    if (is_zapper) {
        if (!zapper_begin_shot()) {
            for (i = 0; i < count; i++) {
                Squatch *s = i ? &sq[1] : &sq[0];
                if (!is_hittable(i)) continue;
                if (zapper_test_box((s->x > 4) ? (unsigned char)(s->x - 4) : 0, s->y, 4, 4)) {
                    hit_type = 1; hit_idx = i; break;
                }
            }
            if (hit_type == 0 && ufo.active == 1 &&
                zapper_test_box((ufo.x > 4) ? (unsigned char)(ufo.x - 4) : 0, (ufo.y > 4) ? (unsigned char)(ufo.y - 4) : 0, 4, 3))
                hit_type = 2;
            if (hit_type == 0 && prop.active == 1 &&
                zapper_test_box((prop.x > 4) ? (unsigned char)(prop.x - 4) : 0, (prop.y > 4) ? (unsigned char)(prop.y - 4) : 0, 3, 3))
                hit_type = 3;
            if (hit_type == 0 && decoy.active == 1 &&
                zapper_test_box((decoy.x > 4) ? (unsigned char)(decoy.x - 4) : 0, decoy.y, 3, 3))
                hit_type = 4;
        }
        flash_restore();
        hud_update_shots();
        apply_hunt_hit(hit_type, hit_idx);
        wait_vblank();
    } else {
        unsigned char cx = (unsigned char)(cross_x + 8);
        unsigned char cy = (unsigned char)(cross_y + 8);
        hud_update_shots();
        flash_mode = FLASH_BLACK;
        wait_vblank();
        flash_restore();
        for (i = 0; i < count; i++) {
            Squatch *s = i ? &sq[1] : &sq[0];
            if (is_hittable(i) && hit_rect(cx, cy, s->x, s->y, 28, 34)) { hit_type = 1; hit_idx = i; break; }
        }
        if (hit_type == 0 && ufo.active == 1 && hit_rect(cx, cy, ufo.x, ufo.y, 28, 20)) hit_type = 2;
        if (hit_type == 0 && prop.active == 1 && hit_rect(cx, cy, prop.x, prop.y, 20, 20)) hit_type = 3;
        if (hit_type == 0 && decoy.active == 1 && hit_rect(cx, cy, decoy.x, decoy.y, 26, 26)) hit_type = 4;
        apply_hunt_hit(hit_type, hit_idx);
    }
}

static void update_squatches(void) {
    unsigned char i;
    unsigned char count = (game_mode == MODE_FREE && two_squatch) ? 2 : 1;
    unsigned char all_done = 1, any_escaping = 0;

    if (ufo.active == 1) {
        unsigned char nx = (unsigned char)(ufo.x + (unsigned char)ufo.vx);
        ufo.anim++;
        if (nx < 3 || nx > 230) ufo.active = 0;
        else { ufo.x = nx; ufo.y = (unsigned char)(ufo.base_y + (((ufo.anim >> 3) & 1) ? 3 : 0)); }
    }
    if (ufo.pop_timer > 0) {
        ufo.pop_timer--;
        if (ufo.pop_timer == 0 && ufo.active == 2) ufo.active = 0;
        if ((ufo.pop_timer & 3) == 0 && ufo.pop_y > 12) ufo.pop_y--;
    }
    if (decoy.active == 1) {
        decoy.anim++;
        if ((decoy.anim & 1) == 0) {
            unsigned char nx = (unsigned char)(decoy.x + (unsigned char)decoy.vx);
            if (nx < 8 || nx > 224) { decoy.vx = (signed char)(-decoy.vx); decoy.dir = (decoy.vx < 0) ? 1 : 0; }
            else decoy.x = nx;
        }
        if (decoy.timer > 0) decoy.timer--;
        else decoy.active = 0;
    }
    if (decoy.pop_timer > 0) {
        decoy.pop_timer--;
        if (decoy.pop_timer == 0 && decoy.active == 2) decoy.active = 0;
    }
    if (prop.pop_timer > 0) prop.pop_timer--;

    if (shots_left == 0) {
        for (i = 0; i < count; i++) {
            Squatch *s = i ? &sq[1] : &sq[0];
            if (s->state >= SQ_WAIT && s->state <= SQ_LOOK) {
                if (s->state == SQ_WAIT) s->y = 140;
                s->state = SQ_ESCAPE;
                s->vx = (s->x < 128) ? -3 : 3;
                s->dir = (s->vx < 0) ? 1 : 0;
            }
        }
    }

    for (i = 0; i < count; i++) {
        Squatch *s = i ? &sq[1] : &sq[0];
        if (s->pop_timer > 0) {
            s->pop_timer--;
            if ((s->pop_timer & 3) == 0 && s->pop_y > 16) s->pop_y--;
        }
        switch (s->state) {
            case SQ_WAIT:
                all_done = 0;
                if (s->sub_timer > 0) s->sub_timer--;
                else { s->state = SQ_EMERGE; s->sub_timer = 24; sfx_play(SFX_RUSTLE); }
                break;
            case SQ_EMERGE:
                all_done = 0;
                if (s->y > 134) s->y -= 2;
                if (s->sub_timer > 0) s->sub_timer--;
                else { s->state = SQ_ROAM; s->sub_timer = (unsigned char)(28 + (rand8() & 0x1F)); }
                break;
            case SQ_ROAM:
                all_done = 0;
                s->anim++;
                if (s->timer > 0) s->timer--;
                else { s->state = SQ_ESCAPE; s->vx = (s->x < 128) ? -3 : 3; s->dir = (s->vx < 0) ? 1 : 0; break; }
                {
                    unsigned char nx = (unsigned char)(s->x + (unsigned char)s->vx);
                    if (nx < 20) { nx = 20; s->vx = (signed char)(-s->vx); s->dir = 0; }
                    else if (nx > 212) { nx = 212; s->vx = (signed char)(-s->vx); s->dir = 1; }
                    s->x = nx;
                }
                if ((s->anim & 3) == 0) {
                    unsigned char ny = (unsigned char)(s->y + (unsigned char)s->vy);
                    if (ny < 84) { ny = 84; s->vy = 1; }
                    else if (ny > 142) { ny = 142; s->vy = -1; }
                    s->y = ny;
                }
                if (s->sub_timer > 0) s->sub_timer--;
                else {
                    unsigned char r = rand8();
                    if ((r & 3) == 0) { s->state = SQ_LOOK; s->sub_timer = (unsigned char)(18 + (r & 0x0F)); }
                    else {
                        if (r & 4) { s->vx = (signed char)(-s->vx); s->dir = (s->vx < 0) ? 1 : 0; }
                        s->vy = (r & 8) ? -1 : 1;
                        s->sub_timer = (unsigned char)(24 + (r & 0x1F));
                    }
                }
                break;
            case SQ_LOOK:
                all_done = 0;
                if (s->timer > 0) s->timer--;
                if (s->sub_timer > 0) s->sub_timer--;
                else { s->state = SQ_ROAM; s->sub_timer = (unsigned char)(24 + (rand8() & 0x1F)); }
                break;
            case SQ_ESCAPE:
                all_done = 0; any_escaping = 1; s->anim++;
                if (s->vx < 0) {
                    if (s->x <= 4) { hits_arr[s->slot_idx] = 2; s->state = SQ_GONE; }
                    else s->x = (unsigned char)(s->x - 3);
                } else {
                    if (s->x >= 228) { hits_arr[s->slot_idx] = 2; s->state = SQ_GONE; }
                    else s->x = (unsigned char)(s->x + 3);
                }
                break;
            case SQ_HIT:
                all_done = 0;
                if (s->sub_timer > 0) s->sub_timer--; else s->state = SQ_FALL;
                break;
            case SQ_FALL:
                all_done = 0; s->anim++; s->y = (unsigned char)(s->y + 3);
                if (s->y >= 170) s->state = SQ_GONE;
                break;
            default: break;
        }
    }

    if (any_escaping) flash_mode = FLASH_SKY_WARN;
    else if (flash_mode == FLASH_SKY_WARN) { flash_mode = FLASH_NONE; pal_dirty = 1; }

    if (all_done) {
        unsigned char got = 0;
        flash_mode = FLASH_NONE; pal_dirty = 1;
        for (i = 0; i < count; i++) {
            Squatch *s = i ? &sq[1] : &sq[0];
            if (hits_arr[s->slot_idx] == 1) got++;
        }
        wave_result = decoy_scolded ? 2 : (got > 0 ? 1 : 0);
        popup_y = 172; state_timer = 76;
        if (wave_result == 2) sfx_play(SFX_DECOY);
        else sfx_play((wave_result > 0) ? SFX_BLIP : SFX_LAUGH);
        hud_update_hits(0);
        game_state = ST_WAVE_END;
    }
}

static void draw_hunt_sprites(void) {
    unsigned char i;
    unsigned char count = (game_mode == MODE_FREE && two_squatch) ? 2 : 1;

    if (prop.active) {
        unsigned char py = prop.y;
        if (cur_loc == LOC_TRILLIUM && (nmi_count & 0x10)) py++;
        draw_meta(prop.x, py, prop_spr_tbl[cur_loc], 2, 2, prop_pal_tbl[cur_loc], 0, 184);
        if ((nmi_count & 0x18) == 0) oam_spr((unsigned char)(prop.x + 10), (unsigned char)(py - 4), SPR_SPARKLE, OAM_PAL0);
    }
    if (prop.pop_timer > 0) {
        unsigned char py = (prop.y > 16) ? (unsigned char)(prop.y - 12) : 10;
        if (prop.pop_timer > 30) oam_spr((unsigned char)(prop.x + 4), prop.y, SPR_BURST0, OAM_PAL0);
        draw_score_popup(prop.x, py, POP_1000);
        oam_spr((unsigned char)(prop.x + 8), (unsigned char)(py - 10), SPR_PLUS1, OAM_PAL0);
    }
    if (ufo.active == 1) draw_meta(ufo.x, ufo.y, (ufo.anim & 8) ? SPR_UFO1 : SPR_UFO0, 3, 2, OAM_PAL2, 0, 184);
    if (ufo.pop_timer > 0) {
        if (ufo.pop_timer > 28) oam_spr((unsigned char)(ufo.pop_x + 8), (unsigned char)(ufo.pop_y + 4), SPR_BURST0, OAM_PAL0);
        draw_score_popup(ufo.pop_x, ufo.pop_y, POP_1500);
    }
    if (decoy.active == 1) {
        if (decoy.kind == 0) draw_meta(decoy.x, decoy.y, (decoy.anim & 16) ? SPR_HIKER1 : SPR_HIKER0, 2, 3, OAM_PAL3, decoy.dir, 160);
        else draw_meta(decoy.x, decoy.y, (decoy.anim & 8) ? SPR_BEAR1 : SPR_BEAR0, 3, 2, OAM_PAL2, decoy.dir, 160);
    }
    if (decoy.pop_timer > 0) {
        oam_spr((unsigned char)(decoy.x + 6), decoy.y, SPR_CROSS_X, OAM_PAL3);
        draw_score_popup(decoy.x, (decoy.y > 16) ? (unsigned char)(decoy.y - 12) : 12, POP_NEG500);
    }

    for (i = 0; i < count; i++) {
        Squatch *s = i ? &sq[1] : &sq[0];
        unsigned char pal, base = SPR_WALK1, clip_y = 184;
        if (s->pop_timer > 0) draw_score_popup(s->pop_x, s->pop_y, s->score_code);
        if (s->state == SQ_OFF || s->state == SQ_WAIT || s->state == SQ_GONE) continue;

        if (s->kind == 2) {
            pal = (nmi_count & 4) ? OAM_PAL0 : OAM_PAL2;
            if (s->state != SQ_FALL && (nmi_count & 8) == 0 && s->y > 8)
                oam_spr((unsigned char)(s->x + 18), (unsigned char)(s->y - 4), SPR_SPARKLE, OAM_PAL0);
        } else pal = s->kind ? OAM_PAL2 : OAM_PAL1;

        if (s->state == SQ_EMERGE) { base = SPR_PEEK; clip_y = 160; }
        else if (s->state == SQ_ROAM) base = (s->vx >= 2 || s->vx <= -2) ? ((s->anim & 4) ? SPR_SPRINT : SPR_WALK1) : ((s->anim & 8) ? SPR_WALK1 : SPR_WALK2);
        else if (s->state == SQ_LOOK) base = SPR_LOOK;
        else if (s->state == SQ_ESCAPE) base = (s->anim & 4) ? SPR_SPRINT : SPR_WALK2;
        else if (s->state == SQ_HIT) {
            base = SPR_HIT;
            if (s->y > 12) oam_spr((unsigned char)(s->x + 8), (unsigned char)(s->y - 10), SPR_ALERT, OAM_PAL3);
            if (s->sub_timer > 12) oam_spr((unsigned char)(s->x + 8), (unsigned char)(s->y + 8), SPR_BURST0, OAM_PAL0);
        } else if (s->state == SQ_FALL) { base = SPR_FALL; clip_y = 160; }
        draw_squatch_meta(s->x, s->y, base, pal, s->dir, clip_y);
    }
}

/* ============================================================================
 * 3 Wii U Bonus Stages:
 *   0 = Pub 26 Welches Patio Heist (Beer 'Squatches, Server, Pizza!)
 *   1 = Charlie's Bar Heist (Beer 'Squatches, Charlie, Pretzels!)
 *   2 = Huckleberry Clay Shoot (Purple Clays & Fast Golden Pie Tins!)
 * ============================================================================ */

static void load_bonus_screen(unsigned char show_banner) {
    static const unsigned char bonus_banks[3] = { 1, 2, 1 };
    static const unsigned char * const bonus_nts[3] = { nt_pub26_rle, nt_charlies_rle, nt_clay_rle };
    static const char * const bonus_titles[3] = { "PUB 26 PATIO HEIST!", "CHARLIE'S BAR HEIST!", "HUCKLEBERRY CLAYS! " };
    static const char * const bonus_tips[3]   = { "SAVE BEER! SPARE STAFF", "SAVE BEER! SPARE HIM! ", "HIT 10+ FOR +5000!   " };

    begin_screen(bonus_banks[bonus_id], bonus_nts[bonus_id], pal_bonus[bonus_id]);

    if (bonus_id == BONUS_BERRY) {
        ppu_write_text_off(2, 24, "BNS3");
        ppu_write_text_off(8, 24, "HUCKLEBERRY CLY ");
        ppu_write_text_off(2, 27, "TIME");
        ppu_write_text_off(2, 26, "20S ");
        ppu_write_text_off(9, 26, "HIT:00 / 10  ");
        ppu_write_text_off(9, 27, "CLAYS & PIES ");
    }
    ppu_write_score_off(24, 26, score_d);

    if (show_banner) {
        ppu_write_box_off(4, 4, 24, 8);
        ppu_write_text_off(6, 5, bonus_titles[bonus_id]);
        ppu_write_text_off(5, 7, bonus_tips[bonus_id]);
        ppu_write_text_off(6, 9, "20 SEC - BLAST AWAY!");
    }
    ppu_on();
}

static void spawn_bonus_target(void) {
    unsigned char i, r = rand8();
    for (i = 0; i < 2; i++) {
        BonusTarget *b = i ? &bt[1] : &bt[0];
        BonusTarget *o = i ? &bt[0] : &bt[1];
        if (b->active != 0) continue;
        b->active = 1;
        b->anim = 0;
        b->grav_cnt = 0;
        b->pop_timer = 0;

        if (bonus_id == BONUS_BERRY) {
            b->kind = (r < 76) ? BT_CLAY_PIE : BT_CLAY_BERRY;
            b->dir = (r & 1);
            b->x = b->dir ? 224 : 12;
            b->y = (unsigned char)(132 - (r & 0x1F));
            b->vx = b->dir ? (signed char)(b->kind == BT_CLAY_PIE ? -3 : -2) : (signed char)(b->kind == BT_CLAY_PIE ? 3 : 2);
            b->vy = -3;
        } else {
            /* Pub 26 & Charlie's Bar Beer Heist! (Max 1 friendly staff at a time!) */
            if (r < 42 && !(o->active == 1 && o->kind == BT_STAFF)) {
                /* Friendly Server / Charlie popping up behind bar! */
                b->kind = BT_STAFF;
                b->dir = 0;
                b->x = (unsigned char)(44 + r + (r << 1));
                b->y = 148;
                b->vx = 0;
                b->vy = -2;
            } else if (r < 96 && r >= 42) {
                /* Arc-tossed Pepperoni Pizza Slice (Pub 26) or Salted Pretzel (Charlie's)! */
                b->kind = BT_SNACK;
                b->dir = (r & 1);
                b->x = b->dir ? 224 : 12;
                b->y = 128;
                b->vx = b->dir ? -2 : 2;
                b->vy = -3;
            } else {
                /* Thirsty Beer-'Squatch (Brown or Golden!) sprinting across the bar! */
                b->kind = (r > 215) ? BT_BEER_GOLD : BT_BEER_SQ;
                b->dir = (r & 1);
                b->x = b->dir ? 226 : 6;
                b->y = 114;
                b->vx = b->dir ? (signed char)(b->kind == BT_BEER_GOLD ? -3 : -2) : (signed char)(b->kind == BT_BEER_GOLD ? 3 : 2);
                b->vy = 0;
            }
        }
        return;
    }
}

static void register_bonus_hit(unsigned char idx) {
    BonusTarget *b = idx ? &bt[1] : &bt[0];
    b->active = 2;
    b->pop_x = b->x;
    b->pop_y = (b->y > 16) ? (unsigned char)(b->y - 8) : 10;
    b->pop_timer = 26;

    if (b->kind == BT_STAFF) {
        sub_score_hundreds(5);
        b->pop_code = POP_NEG500;
        sfx_play(SFX_DECOY);
    } else if (b->kind == BT_SNACK) {
        add_score_hundreds(15);
        b->pop_code = POP_1500;
        sfx_play(SFX_GOLD);
    } else if (b->kind == BT_BEER_GOLD || b->kind == BT_CLAY_PIE) {
        add_score_hundreds(10);
        b->pop_code = POP_1000;
        bonus_saved++;
        sfx_play(SFX_GOLD);
    } else {
        add_score_hundreds(5);
        b->pop_code = POP_500;
        bonus_saved++;
        sfx_play(SFX_HIT);
    }
    hud_update_score();
    hud_update_bonus_bar();
}

static void fire_bonus_shot(unsigned char is_zapper) {
    unsigned char i, hit_idx = 0xFF;
    if (bonus_shot_cd > 0) return;
    bonus_shot_cd = 10;
    sfx_play(SFX_SHOT);

    if (is_zapper) {
        if (!zapper_begin_shot()) {
            /* Check legit targets FIRST before friendly staff! */
            unsigned char pass;
            for (pass = 0; pass < 2 && hit_idx == 0xFF; pass++) {
                for (i = 0; i < 2; i++) {
                    BonusTarget *b = i ? &bt[1] : &bt[0];
                    if (b->active != 1) continue;
                    if ((pass == 0 && b->kind == BT_STAFF) || (pass == 1 && b->kind != BT_STAFF)) continue;
                    if (zapper_test_box((b->x > 4) ? (unsigned char)(b->x - 4) : 0,
                                        (b->y > 4) ? (unsigned char)(b->y - 4) : 0, 4, 4)) {
                        hit_idx = i; break;
                    }
                }
            }
        }
        flash_restore();
        if (hit_idx != 0xFF) register_bonus_hit(hit_idx);
        wait_vblank();
    } else {
        unsigned char cx = (unsigned char)(cross_x + 8);
        unsigned char cy = (unsigned char)(cross_y + 8);
        flash_mode = FLASH_BLACK;
        wait_vblank();
        flash_restore();
        for (i = 0; i < 2; i++) {
            BonusTarget *b = i ? &bt[1] : &bt[0];
            if (b->active == 1 && hit_rect(cx, cy, b->x, b->y, 26, 30)) {
                register_bonus_hit(i);
                return;
            }
        }
    }
}

static void update_bonus_play(void) {
    unsigned char i;
    if (bonus_shot_cd > 0) bonus_shot_cd--;
    if (hurt_flash > 0) {
        hurt_flash--;
        flash_mode = (hurt_flash > 0) ? FLASH_SKY_WARN : FLASH_NONE;
        if (hurt_flash == 0) pal_dirty = 1;
    }

    if (bonus_sub > 0) {
        bonus_sub--;
    } else {
        if (bonus_sec > 0) {
            bonus_sec--;
            bonus_sub = 59;
            hud_update_bonus_bar();
        }
        if (bonus_sec == 0) {
            flash_restore();
            game_state = ST_BONUS_END;
            return;
        }
    }

    if (bonus_spawn_cd > 0) bonus_spawn_cd--;
    else {
        spawn_bonus_target();
        bonus_spawn_cd = (bonus_id == BONUS_BERRY) ? 28 : 34;
    }

    for (i = 0; i < 2; i++) {
        BonusTarget *b = i ? &bt[1] : &bt[0];
        if (b->pop_timer > 0) {
            b->pop_timer--;
            if (b->pop_timer == 0 && b->active == 2) b->active = 0;
        }
        if (b->active == 1) {
            b->anim++;
            if (b->kind == BT_STAFF) {
                if (b->anim < 16) { if (b->y > 120) b->y -= 2; }
                else if (b->anim > 72) { b->y += 2; if (b->y >= 152) b->active = 0; }
            } else {
                unsigned char nx = (unsigned char)(b->x + (unsigned char)b->vx);
                unsigned char ny = (unsigned char)(b->y + (unsigned char)b->vy);
                if (b->kind == BT_SNACK || b->kind == BT_CLAY_BERRY || b->kind == BT_CLAY_PIE) {
                    b->grav_cnt++;
                    if (b->grav_cnt >= 13) { b->grav_cnt = 0; if (b->vy < 3) b->vy++; }
                }
                if (nx < 4 || nx > 232 || ny < 12 || ny > 152) {
                    if (b->kind == BT_BEER_SQ || b->kind == BT_BEER_GOLD) {
                        bonus_missed++;
                        hurt_flash = 10;
                        sfx_play(SFX_LAUGH);
                        hud_update_bonus_bar();
                    }
                    b->active = 0;
                } else {
                    b->x = nx;
                    b->y = ny;
                }
            }
        }
    }
}

static void draw_bonus_sprites(void) {
    unsigned char i;
    for (i = 0; i < 2; i++) {
        BonusTarget *b = i ? &bt[1] : &bt[0];
        if (b->active == 1) {
            if (b->kind == BT_BEER_SQ || b->kind == BT_BEER_GOLD) {
                unsigned char pal = (b->kind == BT_BEER_GOLD) ? ((nmi_count & 4) ? OAM_PAL0 : OAM_PAL1) : OAM_PAL1;
                unsigned char bx = b->dir ? (unsigned char)(b->x - 6) : (unsigned char)(b->x + 22);
                draw_squatch_meta(b->x, b->y, (b->anim & 8) ? SPR_WALK1 : SPR_WALK2, pal, b->dir, 144);
                draw_meta(bx, (unsigned char)(b->y + 10), SPR_BEER, 1, 2, OAM_PAL0, 0, 144);
            } else if (b->kind == BT_STAFF) {
                draw_meta(b->x, b->y, SPR_BARTENDER, 2, 3, OAM_PAL3, 0, 144);
            } else if (b->kind == BT_SNACK) {
                draw_meta(b->x, b->y, (bonus_id == BONUS_PUB26) ? SPR_PIZZA : SPR_PRETZEL, 2, 2, OAM_PAL2, (b->anim & 8) ? 1 : 0, 152);
            } else if (b->kind == BT_CLAY_BERRY) {
                draw_meta(b->x, b->y, SPR_BERRY_CLAY, 2, 1, OAM_PAL1, (b->anim & 4) ? 1 : 0, 168);
            } else {
                draw_meta(b->x, b->y, SPR_PIE_TIN, 2, 1, OAM_PAL2, (b->anim & 4) ? 1 : 0, 168);
            }
        } else if (b->pop_timer > 0) {
            if (b->pop_code == POP_NEG500) oam_spr((unsigned char)(b->pop_x + 4), b->pop_y, SPR_CROSS_X, OAM_PAL3);
            else if (b->pop_timer > 16) oam_spr((unsigned char)(b->pop_x + 4), b->pop_y, SPR_BURST0, OAM_PAL0);
            draw_score_popup(b->pop_x, b->pop_y, b->pop_code);
        }
    }
}

/* ============================================================================
 * Mt. Hood Summit Boss Duel (10-Hit Alpha 'Squatch + Shootable Snowballs!)
 * ============================================================================ */

static const unsigned char crag_x_tbl[3] = { 28, 114, 198 };

static void load_summit_screen(unsigned char show_banner) {
    unsigned char i;
    begin_screen(0, nt_summit_rle, pal_summit);

    ppu_set_addr(0x2000 + (26u << 5) + 2);
    for (i = 0; i < 3; i++) *(volatile unsigned char *)0x2007 = (i < player_hearts) ? T_HEART_FULL : T_HEART_EMP;
    ppu_set_addr(0x2000 + (26u << 5) + 12);
    for (i = 0; i < 10; i++) *(volatile unsigned char *)0x2007 = (i < boss_hp) ? T_HP_FULL : T_HP_EMP;
    ppu_write_score_off(24, 26, score_d);

    if (show_banner) {
        ppu_write_box_off(4, 4, 24, 8);
        ppu_write_text_off(7, 5, "MT. HOOD SUMMIT!");
        ppu_write_text_off(6, 7, "ALPHA 'SQUATCH BOSS");
        ppu_write_text_off(6, 9, "GET KNAPP'S GEM E4!");
    }
    ppu_on();
}

static void spawn_snowball(void) {
    unsigned char i;
    for (i = 0; i < 2; i++) {
        Snowball *sn = i ? &snow[1] : &snow[0];
        if (sn->active == 0) {
            unsigned char r = rand8();
            sn->active = 1;
            sn->x = (unsigned char)(boss_x + 8);
            sn->y = (unsigned char)(boss_y + 6);
            sn->vx = (boss_x < 96) ? 1 : ((boss_x > 144) ? -1 : ((r & 1) ? 1 : -1));
            sn->vy = -1;
            sn->age = 0;
            sn->pop_timer = 0;
            sfx_play(SFX_SNOW_THROW);
            return;
        }
    }
}

static void register_boss_hit(void) {
    if (boss_hp > 0) boss_hp--;
    boss_hit_flash = 20;
    boss_state = 3;
    boss_timer = 24;
    add_score_hundreds(5);
    sfx_play(SFX_BOSS_HIT);
    hud_update_boss_bars();
    hud_update_score();
    if (boss_hp == 0) {
        boss_state = 4;
        boss_timer = 70;
        snow[0].active = 0; snow[1].active = 0;
        add_score_hundreds(50);
        hud_update_score();
        music_play(MUS_STOP);
        sfx_play(SFX_VICTORY);
    }
}

static void fire_boss_shot(unsigned char is_zapper) {
    unsigned char i, hit_type = 0, hit_idx = 0;
    if (boss_cooldown > 0) return;
    boss_cooldown = 10;
    sfx_play(SFX_SHOT);

    if (is_zapper) {
        if (!zapper_begin_shot()) {
            for (i = 0; i < 2; i++) {
                Snowball *sn = i ? &snow[1] : &snow[0];
                if (sn->active != 1) continue;
                if (zapper_test_box((sn->x > 4) ? (unsigned char)(sn->x - 4) : 0, (sn->y > 4) ? (unsigned char)(sn->y - 4) : 0, 3, 3)) {
                    hit_type = 1; hit_idx = i; break;
                }
            }
            if (hit_type == 0 && (boss_state == 1 || boss_state == 2) &&
                zapper_test_box((boss_x > 4) ? (unsigned char)(boss_x - 4) : 0, (boss_y > 8) ? (unsigned char)(boss_y - 8) : 0, 4, 5))
                hit_type = 2;
        }
        flash_restore();
        if (hit_type == 1) {
            Snowball *sn = hit_idx ? &snow[1] : &snow[0];
            sn->active = 2; sn->pop_timer = 24;
            add_score_hundreds(2); sfx_play(SFX_SNOW_HIT); hud_update_score();
        } else if (hit_type == 2) register_boss_hit();
        wait_vblank();
    } else {
        unsigned char cx = (unsigned char)(cross_x + 8), cy = (unsigned char)(cross_y + 8);
        flash_mode = FLASH_BLACK; wait_vblank(); flash_restore();
        for (i = 0; i < 2; i++) {
            Snowball *sn = i ? &snow[1] : &snow[0];
            if (sn->active == 1 && hit_rect(cx, cy, sn->x, sn->y, 22, 22)) {
                sn->active = 2; sn->pop_timer = 24;
                add_score_hundreds(2); sfx_play(SFX_SNOW_HIT); hud_update_score();
                return;
            }
        }
        if ((boss_state == 1 || boss_state == 2) && hit_rect(cx, cy, boss_x, (boss_y > 8) ? (unsigned char)(boss_y - 8) : 0, 28, 42))
            register_boss_hit();
    }
}

static void update_boss_play(void) {
    unsigned char i;
    if (boss_cooldown > 0) boss_cooldown--;
    if (boss_hit_flash > 0) boss_hit_flash--;
    if (hurt_flash > 0) {
        hurt_flash--;
        flash_mode = (hurt_flash > 0) ? FLASH_SKY_WARN : FLASH_NONE;
        if (hurt_flash == 0) pal_dirty = 1;
    }

    for (i = 0; i < 2; i++) {
        Snowball *sn = i ? &snow[1] : &snow[0];
        if (sn->pop_timer > 0) { sn->pop_timer--; if (sn->pop_timer == 0 && sn->active == 2) sn->active = 0; }
        if (sn->active == 1) {
            sn->age++;
            if ((sn->age & 1) == 0) {
                unsigned char nx = (unsigned char)(sn->x + (unsigned char)sn->vx);
                if (nx >= 12 && nx <= 228) sn->x = nx;
                if (sn->age < 20 && sn->y > 24) sn->y--;
                else if (sn->age > 34 && sn->y < 146) sn->y++;
            }
            if (sn->age >= 88) {
                sn->active = 0;
                if (player_hearts > 0) player_hearts--;
                hurt_flash = 16;
                sfx_play(SFX_PLAYER_HIT);
                hud_update_boss_bars();
                if (player_hearts == 0) { flash_mode = FLASH_NONE; pal_dirty = 1; game_state = ST_BOSS_END; return; }
            }
        }
    }

    switch (boss_state) {
        case 0:
            if (boss_timer > 0) boss_timer--;
            else {
                unsigned char next_c = (unsigned char)(rand8() & 3);
                if (next_c == 3) next_c = 0;
                if (next_c == boss_crag) { next_c++; if (next_c == 3) next_c = 0; }
                boss_crag = next_c; boss_x = crag_x_tbl[boss_crag]; boss_y = 148;
                boss_dir = (boss_x > 128) ? 1 : 0; boss_vx = boss_dir ? -1 : 1;
                boss_state = 1; boss_timer = (unsigned char)(64 + (boss_hp << 2));
            }
            break;
        case 1:
            if (boss_y > 106) boss_y -= 2;
            else {
                unsigned char nx = (unsigned char)(boss_x + (unsigned char)boss_vx);
                if (nx < 16 || nx > 212) { boss_vx = (signed char)(-boss_vx); boss_dir = (boss_vx < 0) ? 1 : 0; }
                else if ((nmi_count & 1) == 0 || boss_hp <= 4) boss_x = nx;
            }
            if (boss_timer > 0) {
                boss_timer--;
                if (boss_timer == 28 || (boss_hp <= 4 && boss_timer == 52)) { boss_state = 2; spawn_snowball(); }
            } else { boss_state = 0; boss_timer = (unsigned char)(26 + (boss_hp << 1)); }
            break;
        case 2:
            if (boss_timer > 0) boss_timer--;
            if ((boss_timer & 0x0F) == 0) boss_state = 1;
            break;
        case 3:
            if (boss_y < 152) boss_y += 2;
            if (boss_timer > 0) boss_timer--;
            else { boss_state = 0; boss_timer = 22; }
            break;
        case 4:
            if (boss_y < 168) boss_y += 2;
            if (boss_timer > 0) boss_timer--;
            else game_state = ST_BOSS_END;
            break;
    }
}

static void draw_boss_sprites(void) {
    unsigned char i;
    if (boss_state != 0) {
        unsigned char pal = (boss_hit_flash & 2) ? OAM_PAL2 : OAM_PAL1;
        unsigned char base = (boss_state == 1) ? ((nmi_count & 8) ? SPR_WALK1 : SPR_WALK2) :
                             (boss_state == 2) ? SPR_LAUGH1 : (boss_state == 3) ? SPR_HIT : SPR_FALL;
        if (boss_y >= 10 && boss_state != 4)
            draw_meta(boss_x, (unsigned char)(boss_y - 8), SPR_BOSS_CROWN, 3, 1, pal, boss_dir, 148);
        draw_squatch_meta(boss_x, boss_y, base, pal, boss_dir, 148);
        if (boss_hit_flash > 10) oam_spr((unsigned char)(boss_x + 8), (unsigned char)(boss_y + 6), SPR_BURST0, OAM_PAL3);
    }
    for (i = 0; i < 2; i++) {
        Snowball *sn = i ? &snow[1] : &snow[0];
        if (sn->active == 1) {
            if (sn->age < 32) oam_spr(sn->x, sn->y, SPR_SNOW_SM, OAM_PAL0);
            else draw_meta(sn->x, sn->y, SPR_SNOW_LG, 2, 2, (sn->age > 66 && (nmi_count & 4)) ? OAM_PAL2 : OAM_PAL0, 0, 184);
        } else if (sn->pop_timer > 0) {
            if (sn->pop_timer > 14) oam_spr(sn->x, sn->y, SPR_BURST0, OAM_PAL0);
            draw_score_popup(sn->x, sn->y, POP_200);
        }
    }
}

/* ============================================================================
 * Main Loop
 * ============================================================================ */

void main(void) {
    static const unsigned char title_row_y[4] = { 152, 168, 184, 200 };
    static const unsigned char loc_row_y[10]  = { 64, 80, 96, 112, 128, 144, 160, 176, 192, 208 };
    static const unsigned char retry_row_y[2] = { 56, 72 };
    unsigned char zap_fired;

    audio_init();
    enter_title_screen();

    while (1) {
        wait_vblank();
        zap_fired = poll_inputs();

        switch (game_state) {
            case ST_TITLE: {
                unsigned char i;
                if (title_sq_pause > 0) title_sq_pause--;
                else {
                    if ((nmi_count & 1) == 0) {
                        if (title_sq_dir == 0) {
                            title_sq_x++;
                            if (title_sq_x >= 196) { title_sq_dir = 1; title_sq_pause = 36; }
                        } else {
                            title_sq_x--;
                            if (title_sq_x <= 36) { title_sq_dir = 0; title_sq_pause = 36; }
                        }
                    }
                    if (title_sq_x == 116 && title_sq_pause == 0 && (nmi_count & 1) == 0) title_sq_pause = 44;
                }

                oam_clear_all();
                draw_squatch_meta(title_sq_x, 108,
                    (title_sq_pause > 0) ? SPR_LOOK : ((nmi_count & 8) ? SPR_WALK1 : SPR_WALK2),
                    OAM_PAL1, title_sq_dir, 184);
                for (i = 0; i < 4; i++) vq_put_tile(5, (unsigned char)(19 + (i << 1)), (i == menu_cursor) ? T_CURSOR : T_BLACK);

                if (pad_new & (PAD_DOWN | PAD_SELECT)) { menu_cursor = (unsigned char)((menu_cursor + 1) & 3); sfx_play(SFX_BLIP); }
                if (pad_new & PAD_UP) { menu_cursor = (unsigned char)((menu_cursor + 3) & 3); sfx_play(SFX_BLIP); }
                if ((pad_new & (PAD_LEFT | PAD_RIGHT)) && menu_cursor == 2) {
                    two_squatch ^= 1; sfx_play(SFX_BLIP);
                    vq_put_text(7, 23, two_squatch ? "MODE: 2-'SQUATCH" : "MODE: 1-'SQUATCH");
                }
                if ((pad_new & (PAD_LEFT | PAD_RIGHT)) && menu_cursor == 3) {
                    ctrl_mode ^= 1; sfx_play(SFX_BLIP);
                    vq_put_text(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
                }

                if (zap_fired || (pad_new & (PAD_START | PAD_A))) {
                    if (zap_fired) {
                        unsigned char sr = zapper_check_menu_rows(title_row_y, 4);
                        if (sr != 0xFF) menu_cursor = sr;
                    } else sfx_play(SFX_BLIP);
                    if (menu_cursor == 0) start_story_hunt();
                    else if (menu_cursor == 1) enter_loc_select_screen();
                    else if (menu_cursor == 2) {
                        two_squatch ^= 1;
                        vq_put_text(7, 23, two_squatch ? "MODE: 2-'SQUATCH" : "MODE: 1-'SQUATCH");
                    } else {
                        ctrl_mode ^= 1;
                        vq_put_text(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
                    }
                }
                break;
            }

            case ST_LOC_SELECT: {
                unsigned char i;
                oam_clear_all();
                for (i = 0; i < 10; i++) vq_put_tile(5, (unsigned char)(8 + (i << 1)), (i == menu_cursor) ? T_CURSOR : T_BLACK);

                if (pad_new & (PAD_DOWN | PAD_SELECT)) { menu_cursor = (menu_cursor >= 9) ? 0 : (unsigned char)(menu_cursor + 1); sfx_play(SFX_BLIP); }
                if (pad_new & PAD_UP) { menu_cursor = (menu_cursor == 0) ? 9 : (unsigned char)(menu_cursor - 1); sfx_play(SFX_BLIP); }
                if (pad_new & PAD_B) { sfx_play(SFX_BLIP); enter_title_screen(); break; }

                if (zap_fired || (pad_new & (PAD_START | PAD_A))) {
                    if (zap_fired) {
                        unsigned char sr = zapper_check_menu_rows(loc_row_y, 10);
                        if (sr != 0xFF) menu_cursor = sr;
                    } else sfx_play(SFX_BLIP);
                    if (menu_cursor < 9) start_free_stage(menu_cursor);
                    else enter_title_screen();
                }
                break;
            }

            case ST_STORY: {
                oam_clear_all();
                /* Themed animated sprite inside left portrait box (x=24..56, y=132..172) */
                if (story_scene == STORY_INTRO || story_scene == STORY_ENDING) {
                    draw_gem_e4(24, (unsigned char)(140 + ((nmi_count >> 3) & 1)), (story_scene == STORY_INTRO) ? 1 : 0);
                } else if (story_scene == STORY_PUB26 || story_scene == STORY_CHARLIES) {
                    draw_squatch_meta(24, 136, (nmi_count & 16) ? SPR_WALK1 : SPR_WALK2, OAM_PAL1, 0, 176);
                    draw_meta(46, 144, SPR_BEER, 1, 2, OAM_PAL0, 0, 176);
                } else if (story_scene == STORY_BERRY) {
                    draw_meta(28, (unsigned char)(142 + ((nmi_count >> 3) & 3)), SPR_BERRY_CLAY, 2, 1, OAM_PAL2, 0, 176);
                    draw_meta(32, (unsigned char)(156 - ((nmi_count >> 3) & 3)), SPR_PIE_TIN, 2, 1, OAM_PAL0, 0, 176);
                } else if (story_scene == STORY_SUMMIT) {
                    draw_meta(28, 128, SPR_BOSS_CROWN, 3, 1, OAM_PAL2, 0, 176);
                    draw_squatch_meta(28, 136, (nmi_count & 16) ? SPR_LAUGH1 : SPR_LAUGH2, OAM_PAL2, 0, 176);
                } else {
                    draw_squatch_meta(28, 136, SPR_LOOK, (story_scene == STORY_TIMBERLINE) ? OAM_PAL2 : OAM_PAL1, 0, 176);
                }
                if (story_scene == STORY_ENDING) {
                    oam_spr(108, 32, (nmi_count & 8) ? SPR_SPARKLE : SPR_GLINT0, OAM_PAL0);
                    oam_spr(148, 28, (nmi_count & 8) ? SPR_GLINT0 : SPR_SPARKLE, OAM_PAL0);
                }

                if (state_timer > 0) state_timer--;
                else if (zap_fired || (pad_new & (PAD_START | PAD_A))) {
                    static const unsigned char st_next[NUM_STORIES] = {
                        ST_GETAWAY, ST_BONUS_INIT, ST_ROUND_INIT, ST_ROUND_INIT, ST_BONUS_INIT,
                        ST_ROUND_INIT, ST_BONUS_INIT, ST_ROUND_INIT, ST_BOSS_INIT, ST_TITLE
                    };
                    static const unsigned char st_arg[NUM_STORIES] = {
                        0, BONUS_PUB26, LOC_TRILLIUM, LOC_TIMBERLINE, BONUS_CHARLIES,
                        LOC_RAMONA, BONUS_BERRY, LOC_LOSTLAKE, 0, 0
                    };
                    unsigned char ns = st_next[story_scene];
                    sfx_play(SFX_BLIP);
                    music_play(MUS_STOP);
                    if (ns == ST_GETAWAY) enter_getaway_cutscene();
                    else if (ns == ST_TITLE) enter_title_screen();
                    else {
                        if (ns == ST_BONUS_INIT) bonus_id = st_arg[story_scene];
                        else if (ns == ST_ROUND_INIT) { cur_loc = st_arg[story_scene]; round_num = (unsigned char)(cur_loc + 1); }
                        game_state = ns;
                    }
                }
                break;
            }

            /* Animated Hole 18 GEM e4 Getaway Cutscene! */
            case ST_GETAWAY: {
                cut_timer++;
                oam_clear_all();
                /* Hole 18 flagstick waving in background */
                draw_meta(112, 112, SPR_GOLF_FLAG, 2, 2, OAM_PAL3, 0, 184);

                if (cut_timer < 28) {
                    unsigned char sx = (unsigned char)(52 + cut_timer);
                    unsigned char sy = (cut_timer < 14) ? (unsigned char)(132 - cut_timer) : (unsigned char)(118 + (cut_timer - 14));
                    draw_gem_e4(84, 134, 0);
                    draw_squatch_meta(sx, sy, SPR_SPRINT, OAM_PAL1, 0, 160);
                    if (cut_timer == 2) sfx_play(SFX_RUSTLE);
                } else if (cut_timer < 80) {
                    draw_gem_e4(84, (unsigned char)(134 + ((cut_timer >> 1) & 1)), 1);
                    if (cut_timer == 28) {
                        sfx_play(SFX_LAUGH);
                        vq_put_text(6, 5, "NICE RIDE, KNAPPS!");
                    }
                } else if (cut_timer < 185) {
                    if (cut_timer == 80) {
                        sfx_play(SFX_PROP);
                        vq_put_text(6, 5, "SEE YA AT PUB 26! ");
                    }
                    if (cut_cart_x < 236) cut_cart_x = (unsigned char)(cut_cart_x + ((cut_timer > 115) ? 3 : 2));
                    if (cut_cart_x < 232) {
                        draw_gem_e4(cut_cart_x, (unsigned char)(134 + ((cut_timer >> 2) & 1)), 1);
                        if (cut_cart_x > 16) oam_spr((unsigned char)(cut_cart_x - 10), 150, (cut_timer & 4) ? SPR_GLINT0 : SPR_SPARKLE, OAM_PAL0);
                    }
                } else {
                    if (cut_timer == 185) {
                        sfx_play(SFX_CLEAR);
                        vq_put_text(4, 5, "CHASE GEM E4 UP HWY 26!");
                    }
                }

                if (cut_timer >= 245 || (cut_timer > 24 && (zap_fired || (pad_new & (PAD_START | PAD_A))))) {
                    music_play(MUS_STOP);
                    cur_loc = LOC_RESORT;
                    round_num = 1;
                    game_state = ST_ROUND_INIT;
                }
                break;
            }

            case ST_ROUND_INIT: {
                unsigned char i;
                copy_score(stage_start_score_d, score_d);
                for (i = 0; i < 10; i++) hits_arr[i] = 0;
                round_hits = 0; wave_idx = 0; golden_seen = 0;
                prop.shot = 0; prop.active = 0;

                if (game_mode == MODE_STORY) { round_targets = 6; round_quota = 4; }
                else {
                    round_targets = 10;
                    round_quota = (unsigned char)(6 + ((round_num - 1) >> 1));
                    if (round_quota > 9) round_quota = 9;
                }

                load_location_screen(1);
                sfx_play(SFX_CLEAR);
                hold_banner(100, 1);
                load_location_screen(0);
                spawn_wave();
                break;
            }

            case ST_WAVE_PLAY: {
                update_gamepad_crosshair();
                if (ctrl_mode == 0 && zap_fired) fire_hunt_shot(1);
                else if (ctrl_mode == 1 && (pad_new & (PAD_A | PAD_B))) fire_hunt_shot(0);

                update_squatches();
                hud_update_hits(1);

                oam_clear_all();
                draw_ambient_sprites();
                draw_hunt_sprites();
                draw_crosshair_if_gamepad();
                break;
            }

            case ST_WAVE_END: {
                unsigned char max_waves = (game_mode == MODE_FREE && two_squatch) ? 5 : round_targets;
                if (state_timer > 54) { if (popup_y > 136) popup_y -= 2; }
                else if (state_timer < 18) { if (popup_y < 166) popup_y += 2; }

                oam_clear_all();
                draw_ambient_sprites();
                if (wave_result >= 1) {
                    draw_meta(116, popup_y, SPR_RANGER, 3, 3, OAM_PAL3, 0, 160);
                    if (wave_result == 2 && (nmi_count & 4) == 0 && popup_y > 12)
                        oam_spr(124, (unsigned char)(popup_y - 10), SPR_CROSS_X, OAM_PAL3);
                } else {
                    draw_squatch_meta(116, popup_y, (nmi_count & 8) ? SPR_LAUGH1 : SPR_LAUGH2, OAM_PAL1, 0, 160);
                }

                if (state_timer > 0) state_timer--;
                else {
                    wave_idx++;
                    if (wave_idx < max_waves) spawn_wave();
                    else game_state = ST_ROUND_END;
                }
                break;
            }

            case ST_ROUND_END: {
                unsigned char i, k, sorted = 0;
                oam_clear_all();
                for (i = 0; i < round_targets; i++) if (hits_arr[i] == 1) sorted++;
                for (i = 0; i < round_targets; i++) {
                    hits_arr[i] = (i < sorted) ? 1 : 0;
                    hud_update_hits(0);
                    if (i < sorted) sfx_play(SFX_BLIP);
                    for (k = 0; k < 6; k++) { wait_vblank(); oam_clear_all(); draw_ambient_sprites(); }
                }

                if (round_hits >= round_quota) {
                    static const unsigned char loc_next_story[NUM_LOCATIONS] = {
                        STORY_PUB26, STORY_TIMBERLINE, STORY_CHARLIES, STORY_BERRY, STORY_SUMMIT
                    };
                    ppu_off();
                    ppu_write_box_off(4, 4, 24, 8);
                    if (round_hits == round_targets) {
                        ppu_write_text_off(9, 6, "PERFECT HUNT!");
                        ppu_write_text_off(9, 8, (round_targets == 6) ? "BONUS +5000 " : "BONUS +10000");
                        add_score_hundreds((round_targets == 6) ? 50 : 100);
                    } else {
                        ppu_write_text_off(10, 6, "STAGE CLEAR!");
                        ppu_write_text_off(6, 8, "ONWARD UP HWY 26!");
                    }
                    hud_write_round_off();
                    ppu_on();

                    sfx_play((round_hits == round_targets) ? SFX_PERFECT : SFX_CLEAR);
                    hold_banner(110, 1);

                    if (game_mode == MODE_STORY) {
                        enter_story_scene(loc_next_story[cur_loc]);
                    } else {
                        round_num++;
                        if (round_num > 99) round_num = 99;
                        cur_loc = (cur_loc >= 4) ? 0 : (unsigned char)(cur_loc + 1);
                        game_state = ST_ROUND_INIT;
                    }
                } else {
                    if (game_mode == MODE_STORY) enter_retry_screen(ST_ROUND_INIT, "QUOTA MISSED!     ");
                    else {
                        ppu_off();
                        ppu_write_box_off(4, 4, 24, 8);
                        ppu_write_text_off(11, 6, "GAME OVER!");
                        ppu_write_text_off(8, 8, "'SQUATCH ESCAPED");
                        hud_write_round_off();
                        ppu_on();
                        sfx_play(SFX_GAMEOVER);
                        state_timer = 150;
                        game_state = ST_GAMEOVER;
                    }
                }
                break;
            }

            case ST_BONUS_INIT: {
                bonus_sub = 59; /* 20.0 seconds @ 60 Hz */
                bonus_sec = 20;
                bonus_saved = 0;
                bonus_missed = 0;
                bonus_spawn_cd = 16;
                bonus_shot_cd = 0;
                hurt_flash = 0;
                bt[0].active = 0; bt[0].pop_timer = 0;
                bt[1].active = 0; bt[1].pop_timer = 0;

                load_bonus_screen(1);
                music_play(MUS_CLAY);
                hold_banner(100, 0);
                load_bonus_screen(0);
                game_state = ST_BONUS_PLAY;
                break;
            }

            case ST_BONUS_PLAY: {
                update_gamepad_crosshair();
                if (ctrl_mode == 0 && zap_fired) fire_bonus_shot(1);
                else if (ctrl_mode == 1 && (pad_new & (PAD_A | PAD_B))) fire_bonus_shot(0);

                update_bonus_play();

                oam_clear_all();
                draw_bonus_sprites();
                draw_crosshair_if_gamepad();
                break;
            }

            case ST_BONUS_END: {
                static const unsigned char bonus_next_story[3] = {
                    STORY_TRILLIUM, STORY_RAMONA, STORY_LOSTLAKE
                };
                unsigned char won_bonus = (bonus_id == BONUS_BERRY) ? (bonus_saved >= 10) : (bonus_missed == 0 && bonus_saved > 0);
                music_play(MUS_STOP);
                ppu_off();
                ppu_write_box_off(4, 4, 24, 8);
                if (won_bonus) {
                    ppu_write_text_off(7, 6, (bonus_id == BONUS_BERRY) ? "SHARPSHOOTER!" : "PERFECT HEIST!");
                    ppu_write_text_off(9, 8, "BONUS +5000");
                    add_score_hundreds(50);
                } else {
                    ppu_write_text_off(8, 6, "BONUS COMPLETE!");
                    ppu_write_text_off(8, 8, "GREAT SHOOTIN'!");
                }
                ppu_write_score_off(24, 26, score_d);
                ppu_on();

                sfx_play(won_bonus ? SFX_PERFECT : SFX_CLEAR);
                hold_banner(110, 0);

                if (game_mode == MODE_STORY) enter_story_scene(bonus_next_story[bonus_id]);
                else enter_loc_select_screen();
                break;
            }

            case ST_BOSS_INIT: {
                copy_score(stage_start_score_d, score_d);
                boss_hp = 10; player_hearts = 3; boss_state = 0; boss_crag = 1;
                boss_x = crag_x_tbl[1]; boss_y = 148; boss_timer = 30;
                boss_hit_flash = 0; boss_cooldown = 0; hurt_flash = 0;
                snow[0].active = 0; snow[1].active = 0;

                load_summit_screen(1);
                music_play(MUS_BOSS);
                hold_banner(110, 2);
                load_summit_screen(0);
                game_state = ST_BOSS_PLAY;
                break;
            }

            case ST_BOSS_PLAY: {
                update_gamepad_crosshair();
                if (ctrl_mode == 0 && zap_fired) fire_boss_shot(1);
                else if (ctrl_mode == 1 && (pad_new & (PAD_A | PAD_B))) fire_boss_shot(0);

                update_boss_play();

                oam_clear_all();
                draw_blizzard_ambient();
                draw_boss_sprites();
                draw_crosshair_if_gamepad();
                break;
            }

            case ST_BOSS_END: {
                music_play(MUS_STOP);
                flash_mode = FLASH_NONE; pal_dirty = 1;
                if (boss_hp == 0) {
                    if (game_mode == MODE_STORY) enter_story_scene(STORY_ENDING);
                    else {
                        ppu_off();
                        ppu_write_box_off(4, 4, 24, 8);
                        ppu_write_text_off(7, 6, "ALPHA DEFEATED!");
                        ppu_write_text_off(9, 8, "BONUS +5000");
                        ppu_on();
                        hold_banner(120, 2);
                        enter_loc_select_screen();
                    }
                } else {
                    enter_retry_screen(ST_BOSS_INIT, "SNOWED OUT!       ");
                }
                break;
            }

            case ST_RETRY: {
                unsigned char i;
                oam_clear_all();
                draw_squatch_meta(116, 136, (nmi_count & 8) ? SPR_LAUGH1 : SPR_LAUGH2, OAM_PAL1, 0, 160);
                for (i = 0; i < 2; i++) vq_put_tile(6, (unsigned char)(7 + (i << 1)), (i == menu_cursor) ? T_CURSOR : T_BLACK);

                if (pad_new & (PAD_UP | PAD_DOWN | PAD_SELECT)) { menu_cursor ^= 1; sfx_play(SFX_BLIP); }
                if (state_timer > 0) state_timer--;
                else if (zap_fired || (pad_new & (PAD_START | PAD_A))) {
                    if (zap_fired) {
                        unsigned char sr = zapper_check_menu_rows(retry_row_y, 2);
                        if (sr != 0xFF) menu_cursor = sr;
                    } else sfx_play(SFX_BLIP);
                    if (menu_cursor == 0) { copy_score(score_d, stage_start_score_d); game_state = retry_target; }
                    else enter_title_screen();
                }
                break;
            }

            case ST_GAMEOVER: {
                oam_clear_all();
                draw_ambient_sprites();
                draw_squatch_meta(116, 136, (nmi_count & 8) ? SPR_LAUGH1 : SPR_LAUGH2, OAM_PAL1, 0, 160);
                if (state_timer > 0) state_timer--;
                else if (zap_fired || (pad_new & (PAD_START | PAD_A))) enter_title_screen();
                break;
            }
        }
    }
}
