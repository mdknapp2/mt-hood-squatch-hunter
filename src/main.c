/* ============================================================================
 * Mt. Hood 'Squatch Hunter — Story & Bonus Edition (NES CNROM Mapper 3)
 * Plays on original NES hardware + EverDrive + Nintendo Zapper (Port 2) + CRT
 * Also supports optional Controller 1 Gamepad Crosshair mode!
 *
 * Modes:
 *   - STORY HUNT: Full campy 80s PNW mystery climb up Mt. Hood with Ranger
 *     dispatches, 4 locations, 2 Clay-Shooting Bonus stages, and the
 *     Mt. Hood Summit Alpha 'Squatch Boss Duel + Victory Ending!
 *   - LOCATION SELECT: Jump straight into any of the 4 regular locations,
 *     the Clay Bonus stage, or the Mt. Hood Summit Boss Duel!
 *
 * Bonus Targets in Regular Hunts:
 *   - Rare Golden/Albino 'Squatch (+2000 pts, sparkle & chime)
 *   - Flying UFO / Cryptid Saucer (+1500 pts, alien warble)
 *   - Friendly Decoys: Hiker & Black Bear (-500 pts + Ranger scold)
 *   - Signature Stage Props: Buoy, Lodge Bell, Giant Pinecone, Camp Lantern
 *     (+1000 pts & +1 shell refill once per round!)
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
#define ST_ROUND_INIT 3
#define ST_WAVE_PLAY  4
#define ST_WAVE_END   5
#define ST_ROUND_END  6
#define ST_CLAY_INIT  7
#define ST_CLAY_PLAY  8
#define ST_CLAY_END   9
#define ST_BOSS_INIT  10
#define ST_BOSS_PLAY  11
#define ST_BOSS_END   12
#define ST_RETRY      13
#define ST_GAMEOVER   14

/* Sasquatch states */
#define SQ_OFF     0
#define SQ_WAIT    1  /* Brief hold-back behind bushes while decoy enters first */
#define SQ_EMERGE  2
#define SQ_ROAM    3
#define SQ_LOOK    4
#define SQ_ESCAPE  5
#define SQ_HIT     6
#define SQ_FALL    7
#define SQ_GONE    8

/* Location IDs */
#define LOC_TRILLIUM   0
#define LOC_TIMBERLINE 1
#define LOC_RAMONA     2
#define LOC_LOSTLAKE   3
#define NUM_LOCATIONS  4

/* Story scene IDs */
#define SCENE_INTRO        0
#define SCENE_TIMBERLINE   1
#define SCENE_RAMONA       2
#define SCENE_LOSTLAKE     3
#define SCENE_SUMMIT       4
#define SCENE_VICTORY      5

/* Shared BG tile constants matching tools/gen_assets.py */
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
#define SPR_PROP_CONE1   0xF0
#define SPR_CROSS_X      0xF4
#define SPR_PLUS1        0xF5

/* Score popup codes */
#define POP_500     0
#define POP_800     1
#define POP_1000    2
#define POP_1500    3
#define POP_2000    4
#define POP_200     5
#define POP_NEG500  6

/* ============================================================================
 * Palettes (NES Hardware NTSC — strictly avoids forbidden $0D!)
 * ============================================================================ */

static const unsigned char pal_title[32] = {
    /* BG 0: Mt. Hood night crest */   0x0F, 0x11, 0x21, 0x30,
    /* BG 1: Evergreen pines */        0x0F, 0x0A, 0x1A, 0x2A,
    /* BG 2: Gold/amber title box */   0x0F, 0x0F, 0x27, 0x38,
    /* BG 3: Crisp menu text */        0x0F, 0x0F, 0x27, 0x30,
    /* SP 0: White hitbox / Gold FX */ 0x0F, 0x0F, 0x27, 0x30,
    /* SP 1: Brown Sasquatch */        0x0F, 0x07, 0x17, 0x37,
    /* SP 2: Silverback / Alpha */     0x0F, 0x0F, 0x1C, 0x30,
    /* SP 3: Forest Ranger / Flame */  0x0F, 0x0A, 0x16, 0x37,
};

static const unsigned char pal_locations[NUM_LOCATIONS][32] = {
    /* 0: TRILLIUM LAKE (Dawn Mist) */
    {
        0x21, 0x11, 0x37, 0x30,  /* BG0: Dawn Mt. Hood alpenglow */
        0x21, 0x09, 0x1A, 0x2A,  /* BG1: Douglas firs & reeds */
        0x21, 0x02, 0x12, 0x30,  /* BG2: Trillium Lake & reflection */
        0x21, 0x0F, 0x27, 0x30,  /* BG3: Dock & HUD */
        0x21, 0x0F, 0x27, 0x30,  /* SP0: White hitbox / Golden / Sparkle */
        0x21, 0x07, 0x17, 0x37,  /* SP1: Brown Sasquatch / Pinecone */
        0x21, 0x0F, 0x00, 0x20,  /* SP2: Silverback / Black Bear / UFO */
        0x21, 0x0A, 0x16, 0x37,  /* SP3: Ranger / Hiker / Buoy / Alert */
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
        0x02, 0x0F, 0x10, 0x30,  /* SP2: Moonlit frost Sasquatch / Bear */
        0x02, 0x0A, 0x16, 0x37,
    },
};

static const unsigned char pal_clay[2][32] = {
    /* 0: Clay Bonus 1 — Sunset Timberline Ridge */
    {
        0x04, 0x15, 0x27, 0x30,  /* BG0: Sunset violet/amber Mt. Hood */
        0x04, 0x0F, 0x0A, 0x1A,  /* BG1: Silhouetted twilight ridge pines */
        0x04, 0x0F, 0x27, 0x38,  /* BG2: Accent */
        0x04, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x04, 0x0F, 0x27, 0x30,  /* SP0: White hitbox / Golden popup */
        0x04, 0x07, 0x17, 0x37,  /* SP1: Flying Pinecone */
        0x04, 0x0F, 0x1C, 0x3C,  /* SP2: Glowing Cryptid UFO */
        0x04, 0x0A, 0x16, 0x37,  /* SP3: Burst / Ranger */
    },
    /* 1: Clay Bonus 2 — Night Crater Sky */
    {
        0x0F, 0x01, 0x11, 0x30,  /* BG0: Starry deep crater sky & peak */
        0x0F, 0x0F, 0x0A, 0x1A,  /* BG1: Moonlit pines */
        0x0F, 0x0F, 0x2C, 0x30,  /* BG2: Accent */
        0x0F, 0x0F, 0x27, 0x30,  /* BG3: HUD */
        0x0F, 0x0F, 0x27, 0x30,
        0x0F, 0x07, 0x17, 0x37,
        0x0F, 0x0F, 0x2A, 0x3C,  /* SP2: Neon Emerald UFO Armada */
        0x0F, 0x0A, 0x16, 0x37,
    },
};

static const unsigned char pal_summit[32] = {
    /* BG 0: Stormy blizzard Mt. Hood peak */ 0x01, 0x0F, 0x21, 0x30,
    /* BG 1: Snow-capped rocky summit crags*/ 0x01, 0x0F, 0x00, 0x30,
    /* BG 2: Blizzard accents */              0x01, 0x0F, 0x27, 0x30,
    /* BG 3: Summit HUD (crimson hearts/HP)*/ 0x01, 0x0F, 0x16, 0x30,
    /* SP 0: White hitbox / Snowballs */      0x01, 0x0F, 0x21, 0x30,
    /* SP 1: Alpha 'Squatch (Glacier Yeti) */ 0x01, 0x0F, 0x1C, 0x30,
    /* SP 2: Alpha Hit Flash (Crimson) */     0x01, 0x0F, 0x16, 0x30,
    /* SP 3: Ranger / Gold Sparkle */         0x01, 0x0A, 0x27, 0x37,
};

static const unsigned char loc_chr_bank[NUM_LOCATIONS] = { 1, 2, 3, 3 };
static const unsigned char * const loc_nametables[NUM_LOCATIONS] = {
    nt_trillium_rle,
    nt_timberline_rle,
    nt_ramona_rle,
    nt_lostlake_rle,
};
static const char * const loc_names[NUM_LOCATIONS] = {
    "TRILLIUM LAKE   ",
    "TIMBERLINE LODGE",
    "RAMONA FALLS    ",
    "LOST LAKE CAMP  ",
};
static const char * const loc_subtitles[NUM_LOCATIONS] = {
    "DAWN MIST",
    "ALPINE SNOW",
    "EMERALD FALLS",
    "MOONLIT CAMP",
};

/* Signature interactive prop config per location */
static const unsigned char prop_x_tbl[NUM_LOCATIONS]   = { 184, 114,  52,  76 };
static const unsigned char prop_y_tbl[NUM_LOCATIONS]   = { 126, 112,  68, 144 };
static const unsigned char prop_spr_tbl[NUM_LOCATIONS] = {
    SPR_PROP_BUOY, SPR_PROP_BELL, SPR_PROP_CONE0, SPR_PROP_LANTERN
};
static const unsigned char prop_pal_tbl[NUM_LOCATIONS] = {
    OAM_PAL3, OAM_PAL0, OAM_PAL1, OAM_PAL0
};

/* Story dispatch text (6 scenes x 4 lines, max 21 chars per line for x=9..29!) */
static const char * const story_headers[6] = {
    "RANGER FIELD DISPATCH",
    "TRAIL UPDATE: STAGE 2",
    "TRAIL UPDATE: STAGE 3",
    "TRAIL UPDATE: STAGE 4",
    "ALERT: SUMMIT PEAK!  ",
    "MT. HOOD IS SAFE!    ",
};

static const char * const story_lines[6][4] = {
    { /* 0: Intro */
        "GIANT TRACKS AND UFO",
        "LIGHTS SPOTTED NEAR",
        "TRILLIUM LAKE! GRAB",
        "YOUR ZAPPER, HUNTER!",
    },
    { /* 1: Before Timberline Lodge */
        "NICE SHOOTIN'! BIG",
        "PRINTS LEAD UPHILL",
        "TO TIMBERLINE LODGE!",
        "WATCH FOR THE BELL!",
    },
    { /* 2: After Clay Bonus 1 -> Ramona Falls */
        "THOSE WEREN'T BIRDS!",
        "THE CRYPTID TRAIL",
        "HEADS DEEP INTO",
        "RAMONA FALLS CANYON!",
    },
    { /* 3: Before Lost Lake Camp */
        "EERIE SAUCERS OVER",
        "LOST LAKE CAMP! HOLD",
        "YOUR FIRE ON HIKERS",
        "AND BLACK BEARS!",
    },
    { /* 4: After Clay Bonus 2 -> Summit Boss */
        "ALL TRACKS LEAD TO",
        "THE SUMMIT! IT'S THE",
        "ALPHA 'SQUATCH! BLAST",
        "HIS SNOWBALLS MIDAIR!",
    },
    { /* 5: Victory Ending */
        "THE ALPHA 'SQUATCH",
        "RETREATS INTO LEGEND!",
        "MT. HOOD THANKS YOU,",
        "ACE CRYPTID HUNTER!",
    },
};

/* ============================================================================
 * Game State Variables
 * ============================================================================ */

typedef struct {
    unsigned char state;
    unsigned char kind;       /* 0=Brown, 1=Silverback, 2=Golden/Albino! */
    unsigned char x;
    unsigned char y;
    signed char   vx;
    signed char   vy;
    unsigned char dir;        /* 0=right, 1=left */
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
    unsigned char active;     /* 0=off, 1=flying, 2=hit burst */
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
    unsigned char active;     /* 0=off, 1=walking, 2=scolded! */
    unsigned char kind;       /* 0=Hiker (16x24), 1=Black Bear (24x16) */
    unsigned char x;
    unsigned char y;
    signed char   vx;
    unsigned char dir;
    unsigned char anim;
    unsigned char timer;
    unsigned char pop_timer;
} Decoy;

typedef struct {
    unsigned char active;     /* 1=visible & shootable */
    unsigned char shot;       /* 1=already claimed this round */
    unsigned char x;
    unsigned char y;
    unsigned char pop_timer;
} StageProp;

typedef struct {
    unsigned char active;     /* 0=off, 1=flying, 2=hit burst, 3=missed */
    unsigned char kind;       /* 0=Pinecone (+500), 1=UFO (+1000) */
    unsigned char x;
    unsigned char y;
    signed char   vx;
    signed char   vy;
    unsigned char anim;
    unsigned char grav_cnt;
    unsigned char slot_idx;
    unsigned char pop_timer;
    unsigned char pop_x;
    unsigned char pop_y;
} ClayTarget;

typedef struct {
    unsigned char active;     /* 0=off, 1=incoming, 2=shattered burst */
    unsigned char x;
    unsigned char y;
    signed char   vx;
    signed char   vy;
    unsigned char age;        /* Grows from 8x8 -> 16x16; hits player at age>=68! */
    unsigned char pop_timer;
} Snowball;

static Squatch    sq[2];
static UfoBonus   ufo;
static Decoy      decoy;
static StageProp  prop;
static ClayTarget clay[2];
static Snowball   snow[2];

static unsigned char game_mode;       /* MODE_STORY or MODE_FREE */
static unsigned char game_state;
static unsigned char story_scene;     /* 0..5 */
static unsigned char story_stage;     /* 0=Loc0, 1=Loc1, 2=Clay1, 3=Loc2, 4=Loc3, 5=Clay2, 6=Boss */
static unsigned char clay_variant;    /* 0=Sunset Ridge, 1=Night Crater */
static unsigned char retry_target;    /* State to retry: ST_ROUND_INIT or ST_BOSS_INIT */

static unsigned char menu_cursor;
static unsigned char ctrl_mode;       /* 0=ZAPPER, 1=GAMEPAD */
static unsigned char two_squatch;     /* 0=1-squatch, 1=2-squatch (Free Hunt) */
static unsigned char cur_loc;         /* 0..3 */
static unsigned char round_num;       /* 1..99 */
static unsigned char round_targets;   /* 6 in Story Hunt, 10 in Free Hunt */
static unsigned char wave_idx;
static unsigned char shots_left;      /* 0..3 */
static unsigned char hits_arr[10];    /* 0=pending, 1=hit, 2=miss */
static unsigned char round_hits;
static unsigned char round_quota;
static unsigned char wave_result;     /* 0=missed, 1=got 1+, 2=scolded decoy */
static unsigned char decoy_scolded;
static unsigned char golden_seen;
static unsigned char popup_y;
static unsigned char state_timer;
static unsigned char oam_idx;

/* Summit Boss state */
static unsigned char boss_hp;         /* 10 down to 0 */
static unsigned char player_hearts;   /* 3 down to 0 */
static unsigned char boss_state;      /* 0=hidden, 1=peek/move, 2=throw, 3=hitstun, 4=defeated */
static unsigned char boss_crag;       /* 0=left, 1=center, 2=right */
static unsigned char boss_x;
static unsigned char boss_y;
static signed char   boss_vx;
static unsigned char boss_dir;
static unsigned char boss_timer;
static unsigned char boss_hit_flash;
static unsigned char boss_cooldown;   /* Snappy shot cooldown */
static unsigned char hurt_flash;      /* Red sky warning when Ranger takes a snowball */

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

/* 6-digit BCD scores */
static unsigned char score_d[6];
static unsigned char hi_score_d[6];
static unsigned char stage_start_score_d[6];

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
    if (c == '+') return T_PLUS;
    if (c == '[') return 0x3D;
    if (c == ']') return 0x3E;
    if (c == '?') return T_QUEST;
    if (c == ',') return T_COMMA;
    return T_BLACK;
}

static void save_stage_score(void) {
    unsigned char i;
    for (i = 0; i < 6; i++) stage_start_score_d[i] = score_d[i];
}

static void restore_stage_score(void) {
    unsigned char i;
    for (i = 0; i < 6; i++) score_d[i] = stage_start_score_d[i];
}

static void add_score_hundreds(unsigned char hundreds) {
    unsigned char carry = hundreds;
    signed char i = 3;
    while (i >= 0 && carry > 0) {
        unsigned char sum = (unsigned char)(score_d[i] + carry);
        carry = 0;
        while (sum >= 10) {
            sum -= 10;
            carry++;
        }
        score_d[i] = sum;
        i--;
    }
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

static void sub_score_hundreds(unsigned char hundreds) {
    /* Pure BCD subtract hundreds*100 from score_d[0..3], clamping at 000000 */
    unsigned char borrow = hundreds;
    signed char i;
    /* Quick check if score < hundreds*100 */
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
    if (vram_buf_len + 3 + len >= 96) {
        wait_vblank();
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
    /* Set attribute palette 3 for banner rows 4..11, cols 4..27 */
    for (y = 1; y <= 2; y++) {
        ppu_set_addr(0x23C0 + (y << 3) + 1);
        for (x = 1; x <= 6; x++) {
            *(volatile unsigned char *)0x2007 = 0xFF;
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

static void draw_meta(unsigned char x, unsigned char y, unsigned char base_tile,
                      unsigned char w, unsigned char h, unsigned char pal,
                      unsigned char flip_h, unsigned char clip_y) {
    unsigned char r, c;
    unsigned char attr = (pal & 3) | (flip_h ? OAM_FLIP_H : 0);
    for (r = 0; r < h; r++) {
        unsigned char sy = (unsigned char)(y + (r << 3));
        if (sy >= clip_y) continue;
        for (c = 0; c < w; c++) {
            unsigned char sc = flip_h ? (unsigned char)(w - 1 - c) : c;
            unsigned char sx = (unsigned char)(x + (c << 3));
            oam_spr(sx, sy, (unsigned char)(base_tile + r * w + sc), attr);
        }
    }
}

static void draw_squatch_meta(unsigned char x, unsigned char y, unsigned char base_tile,
                              unsigned char pal, unsigned char flip_h, unsigned char clip_y) {
    draw_meta(x, y, base_tile, 3, 4, pal, flip_h, clip_y);
}

static void draw_ranger_meta(unsigned char x, unsigned char y, unsigned char clip_y) {
    draw_meta(x, y, SPR_RANGER, 3, 3, OAM_PAL3, 0, clip_y);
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

static void draw_score_popup(unsigned char x, unsigned char y, unsigned char code) {
    static const unsigned char pop_tbl[7][4] = {
        { SPR_DIG_5,     SPR_DIG_0, SPR_DIG_0, 0         }, /* POP_500 */
        { SPR_DIG_8,     SPR_DIG_0, SPR_DIG_0, 0         }, /* POP_800 */
        { SPR_DIG_1,     SPR_DIG_0, SPR_DIG_0, SPR_DIG_0 }, /* POP_1000 */
        { SPR_DIG_1,     SPR_DIG_5, SPR_DIG_0, SPR_DIG_0 }, /* POP_1500 */
        { SPR_DIG_2,     SPR_DIG_0, SPR_DIG_0, SPR_DIG_0 }, /* POP_2000 */
        { SPR_DIG_2,     SPR_DIG_0, SPR_DIG_0, 0         }, /* POP_200 */
        { SPR_DIG_MINUS, SPR_DIG_5, SPR_DIG_0, SPR_DIG_0 }, /* POP_NEG500 */
    };
    unsigned char i;
    unsigned char pal = (code == POP_NEG500) ? OAM_PAL3 : OAM_PAL0;
    for (i = 0; i < 4; i++) {
        unsigned char t = pop_tbl[code][i];
        if (t != 0) oam_spr((unsigned char)(x + (i << 3)), y, t, pal);
    }
}

static void draw_crosshair_if_gamepad(void) {
    if (ctrl_mode == 1) {
        oam_spr(cross_x, cross_y, SPR_CROSS, OAM_PAL0);
        oam_spr((unsigned char)(cross_x + 8), cross_y, SPR_CROSS + 1, OAM_PAL0);
        oam_spr(cross_x, (unsigned char)(cross_y + 8), SPR_CROSS + 2, OAM_PAL0);
        oam_spr((unsigned char)(cross_x + 8), (unsigned char)(cross_y + 8), SPR_CROSS + 3, OAM_PAL0);
    }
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
    unsigned char is_two = (game_mode == MODE_FREE && two_squatch);
    unsigned char base_slot = is_two ? (unsigned char)(wave_idx << 1) : wave_idx;
    unsigned char active_cnt = is_two ? 2 : 1;
    vq_begin(0x2000 + (26u << 5) + 12, 10);
    for (i = 0; i < 10; i++) {
        unsigned char t = T_BLACK;
        if (i < round_targets) {
            t = T_SQ_MISS;
            if (hits_arr[i] == 1) {
                t = T_SQ_HIT;
            } else if (blink_active && i >= base_slot && i < base_slot + active_cnt) {
                t = (nmi_count & 0x08) ? T_BLACK : T_SQ_MISS;
            }
        }
        vram_buf[vram_buf_len++] = t;
    }
}

static void hud_update_boss_bars(void) {
    unsigned char i;
    vq_begin(0x2000 + (26u << 5) + 2, 3);
    for (i = 0; i < 3; i++) {
        vram_buf[vram_buf_len++] = (i < player_hearts) ? T_HEART_FULL : T_HEART_EMP;
    }
    vq_begin(0x2000 + (26u << 5) + 12, 10);
    for (i = 0; i < 10; i++) {
        vram_buf[vram_buf_len++] = (i < boss_hp) ? T_HP_FULL : T_HP_EMP;
    }
}

static void hud_write_round_off(void) {
    char rbuf[5];
    unsigned char tens = 0, ones = round_num;
    unsigned char i;
    while (ones >= 10) { ones -= 10; tens++; }
    rbuf[0] = (game_mode == MODE_STORY) ? 'S' : 'R';
    rbuf[1] = '=';
    rbuf[2] = (char)('0' + tens);
    rbuf[3] = (char)('0' + ones);
    rbuf[4] = '\0';
    ppu_write_text_off(2, 24, rbuf);
    ppu_write_text_off(8, 24, loc_names[cur_loc]);

    ppu_set_addr(0x2000 + (27u << 5) + 12);
    for (i = 0; i < 10; i++) {
        *(volatile unsigned char *)0x2007 = (i < round_quota) ? T_PASSBAR : T_BLACK;
    }
    ppu_set_addr(0x2000 + (26u << 5) + 24);
    for (i = 0; i < 6; i++) {
        *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + score_d[i]);
    }
    ppu_set_addr(0x2000 + (26u << 5) + 12);
    for (i = 0; i < 10; i++) {
        unsigned char t = T_BLACK;
        if (i < round_targets) t = (hits_arr[i] == 1) ? T_SQ_HIT : T_SQ_MISS;
        *(volatile unsigned char *)0x2007 = t;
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

    rng_seed ^= ((unsigned int)nmi_count << 8) ^ pad_curr;

    zap_now = zapper_trigger_raw();
    if (zap_debounce > 0) {
        zap_debounce--;
    } else if (zap_now && !zap_prev) {
        zap_edge = 1;
        zap_debounce = 10;
    }
    zap_prev = zap_now;
    return zap_edge;
}

static unsigned char zapper_check_menu_rows(const unsigned char *row_y, unsigned char count) {
    unsigned char i;
    unsigned char cheat;
    unsigned char matched = 0xFF;

    sfx_play(SFX_SHOT);

    oam_clear_all();
    flash_mode = FLASH_BLACK;
    wait_vblank();
    cheat = zapper_poll_black_frame();

    if (!cheat) {
        for (i = 0; i < count; i++) {
            unsigned char c;
            oam_clear_all();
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

    oam_clear_all();
    flash_mode = FLASH_NONE;
    pal_dirty = 1;
    wait_vblank();
    return matched;
}

/* ============================================================================
 * Ambient Location Sprites
 * ============================================================================ */

static void draw_ambient_sprites(void) {
    unsigned char f = (nmi_count >> 3) & 1;
    if (cur_loc == LOC_LOSTLAKE) {
        oam_spr(148, 144, (unsigned char)(SPR_FLAME0 + f), OAM_PAL3);
        oam_spr(155, 142, (unsigned char)(SPR_FLAME0 + (f ^ 1)), OAM_PAL3);
        oam_spr(161, 145, (unsigned char)(SPR_FLAME0 + f), OAM_PAL3);
    } else if (cur_loc == LOC_RAMONA) {
        unsigned char y1 = (unsigned char)(40 + ((nmi_count * 2) & 0x5F));
        unsigned char y2 = (unsigned char)(48 + (((nmi_count * 2) + 48) & 0x5F));
        oam_spr(116, y1, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
        oam_spr(134, y2, (unsigned char)(SPR_GLINT0 + (f ^ 1)), OAM_PAL0);
    } else if (cur_loc == LOC_TRILLIUM) {
        if ((nmi_count & 0x20) == 0) {
            oam_spr(92, 124, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
        } else {
            oam_spr(164, 132, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
        }
    } else if (cur_loc == LOC_TIMBERLINE) {
        unsigned char sx = (unsigned char)(32 + ((nmi_count >> 1) & 0x7F));
        unsigned char sy = (unsigned char)(48 + ((nmi_count) & 0x3F));
        oam_spr(sx, sy, (unsigned char)(SPR_GLINT0 + f), OAM_PAL0);
    }
}

static void draw_blizzard_ambient(void) {
    unsigned char f = (nmi_count >> 2) & 1;
    unsigned char i;
    for (i = 0; i < 4; i++) {
        unsigned char sx = (unsigned char)((nmi_count * 3 + i * 64) & 0xFF);
        unsigned char sy = (unsigned char)(16 + ((nmi_count * 2 + i * 37) & 0x7F));
        oam_spr(sx, sy, (unsigned char)(SPR_GLINT0 + ((f + i) & 1)), OAM_PAL0);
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

    ppu_write_text_off(7, 23, two_squatch ? "MODE: 2-'SQUATCH" : "MODE: 1-'SQUATCH");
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
    music_play(MUS_TITLE);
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

    /* Clear rows 12..29 cleanly so all 7 stage rows sit comfortably inside CRT safe area */
    for (ty = 12; ty < 30; ty++) {
        ppu_set_addr(0x2000 + ((unsigned int)ty << 5));
        for (tx = 0; tx < 32; tx++) {
            *(volatile unsigned char *)0x2007 = T_BLACK;
        }
    }
    /* Set attribute palette 3 for rows 12..29 */
    for (ty = 3; ty < 8; ty++) {
        ppu_set_addr(0x23C0 + (ty << 3));
        for (tx = 0; tx < 8; tx++) {
            *(volatile unsigned char *)0x2007 = 0xFF;
        }
    }

    ppu_write_text_off(7, 13, "CHOOSE MT. HOOD:");
    ppu_write_text_off(7, 15, "1. TRILLIUM LAKE");
    ppu_write_text_off(7, 17, "2. TIMBERLINE LODGE");
    ppu_write_text_off(7, 19, "3. RAMONA FALLS");
    ppu_write_text_off(7, 21, "4. LOST LAKE CAMP");
    ppu_write_text_off(7, 23, "5. CLAY BONUS STAGE");
    ppu_write_text_off(7, 25, "6. MT. HOOD SUMMIT");
    ppu_write_text_off(7, 27, "BACK TO TITLE");
    ppu_on();

    menu_cursor = cur_loc;
    game_state = ST_LOC_SELECT;
}

static void enter_story_scene(unsigned char scene_id) {
    unsigned char i;
    story_scene = scene_id;
    ppu_off();
    flash_mode = FLASH_NONE;
    vram_buf_len = 0;
    oam_clear_all();
    cnrom_bank(0);
    vram_unrle(nt_story_rle);
    load_palette(pal_title);

    ppu_write_text_off(5, 2, story_headers[scene_id]);
    for (i = 0; i < 4; i++) {
        ppu_write_text_off(9, (unsigned char)(15 + (i << 1)), story_lines[scene_id][i]);
    }
    if (scene_id == SCENE_VICTORY) {
        ppu_write_text_off(9, 23, "FINAL SCORE:");
        ppu_set_addr(0x2000 + (23u << 5) + 22);
        for (i = 0; i < 6; i++) {
            *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + score_d[i]);
        }
    }
    ppu_on();

    state_timer = 24; /* Prevent accidental double-trigger skip on entry */
    game_state = ST_STORY;
    if (scene_id == SCENE_VICTORY) {
        music_play(MUS_STOP);
        sfx_play(SFX_VICTORY);
    } else {
        music_play(MUS_STORY);
    }
}

static void start_story_hunt(void) {
    unsigned char i;
    game_mode = MODE_STORY;
    story_stage = 0;
    cur_loc = LOC_TRILLIUM;
    round_num = 1;
    for (i = 0; i < 6; i++) score_d[i] = 0;
    save_stage_score();
    cross_x = 120;
    cross_y = 112;
    enter_story_scene(SCENE_INTRO);
}

static void start_free_stage(unsigned char sel) {
    unsigned char i;
    music_play(MUS_STOP);
    game_mode = MODE_FREE;
    for (i = 0; i < 6; i++) score_d[i] = 0;
    save_stage_score();
    cross_x = 120;
    cross_y = 112;

    if (sel < NUM_LOCATIONS) {
        cur_loc = sel;
        round_num = 1;
        game_state = ST_ROUND_INIT;
    } else if (sel == 4) {
        clay_variant = 0;
        game_state = ST_CLAY_INIT;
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
        if (game_mode == MODE_STORY) {
            buf[0]='S'; buf[1]='T'; buf[2]='A'; buf[3]='G'; buf[4]='E'; buf[5]=' ';
            buf[6]=(char)('1' + cur_loc); buf[7]='\0';
            ppu_write_text_off(12, 5, buf);
        } else {
            buf[0]='R'; buf[1]='O'; buf[2]='U'; buf[3]='N'; buf[4]='D'; buf[5]=' ';
            buf[6]=(char)('0'+tens); buf[7]=(char)('0'+ones); buf[8]='\0';
            ppu_write_text_off(12, 5, buf);
        }
        ppu_write_text_off(8, 7, loc_names[cur_loc]);
        ppu_write_text_off(9, 8, loc_subtitles[cur_loc]);
        if (round_targets == 6) {
            ppu_write_text_off(10, 10, "HIT 4 OF 6 ");
        } else {
            buf[0]='H'; buf[1]='I'; buf[2]='T'; buf[3]=' ';
            buf[4]=(char)('0'+round_quota); buf[5]=' '; buf[6]='O'; buf[7]='F';
            buf[8]=' '; buf[9]='1'; buf[10]='0'; buf[11]='\0';
            ppu_write_text_off(10, 10, buf);
        }
    }

    ppu_on();
}

/* ============================================================================
 * Regular Hunt: Sasquatch, Golden 'Squatch, UFO, Friendly Decoy & Stage Prop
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

    for (i = 0; i < 2; i++) {
        sq[i].state = SQ_OFF;
        sq[i].pop_timer = 0;
    }

    /* Activate signature interactive stage prop starting Wave 1 if not yet claimed! */
    if (!prop.shot && wave_idx >= 1) {
        prop.active = 1;
        prop.x = prop_x_tbl[cur_loc];
        prop.y = prop_y_tbl[cur_loc];
    } else {
        prop.active = 0;
    }
    prop.pop_timer = 0;

    /* Spawn Flying UFO bonus (~40% chance, guaranteed on wave 2 & wave 4!) */
    ufo.active = 0;
    ufo.pop_timer = 0;
    if (wave_idx == 2 || wave_idx == 4 || (r & 3) == 0) {
        ufo.active = 1;
        ufo.vx = (r & 4) ? -2 : 2;
        ufo.x = (ufo.vx > 0) ? 4 : 226;
        ufo.base_y = (unsigned char)(26 + (r & 0x18));
        ufo.y = ufo.base_y;
        ufo.anim = 0;
    }

    /* Spawn Friendly Decoy (Hiker or Black Bear) on wave 1, wave 3, or ~35% chance! */
    decoy.active = 0;
    decoy.pop_timer = 0;
    if (!is_two && (wave_idx == 1 || wave_idx == 3 || ((r >> 3) & 3) == 0)) {
        spawn_decoy = 1;
        decoy.active = 1;
        if (cur_loc == LOC_TIMBERLINE) decoy.kind = 0; /* Hiker */
        else if (cur_loc == LOC_RAMONA) decoy.kind = 1; /* Black Bear */
        else decoy.kind = (r & 1);
        decoy.dir = (r & 2) ? 1 : 0;
        decoy.x = decoy.dir ? 216 : 16;
        decoy.y = decoy.kind ? 142 : 134;
        decoy.vx = decoy.dir ? -1 : 1;
        decoy.anim = 0;
        decoy.timer = 170;
    }

    /* Spawn Sasquatch target(s) */
    for (i = 0; i < count; i++) {
        unsigned char r2 = rand8();
        unsigned char is_gold = 0;
        sq[i].slot_idx = (unsigned char)(base_slot + i);

        /* Rare Golden/Albino 'Squatch! Guaranteed by wave 4 if unseen! */
        if ((!golden_seen && wave_idx >= 4 && i == 0) || (r2 < 46)) {
            is_gold = 1;
            golden_seen = 1;
        }
        if (is_gold) {
            sq[i].kind = 2;
        } else {
            sq[i].kind = ((r2 & 3) == 0 || (cur_loc == LOC_TIMBERLINE && (r2 & 1) == 0)) ? 1 : 0;
        }

        if (count == 2) {
            sq[i].x = (i == 0) ? (unsigned char)(40 + (r2 & 0x3F)) : (unsigned char)(144 + (r2 & 0x3F));
        } else {
            sq[i].x = (unsigned char)(36 + (r2 % 168));
        }
        sq[i].y = 166;
        sq[i].dir = (r2 & 1);
        sq[i].vx = sq[i].dir ? (signed char)(-speed) : (signed char)speed;
        if (sq[i].kind >= 1) {
            sq[i].vx = (sq[i].vx > 0) ? (signed char)(sq[i].vx + 1) : (signed char)(sq[i].vx - 1);
        }
        sq[i].vy = -1;
        sq[i].anim = 0;
        sq[i].timer = (unsigned char)(210 - (round_num * 8));
        if (sq[i].timer < 120) sq[i].timer = 120;

        /* On wave 3 fake-out, let the Hiker/Bear stroll out 0.6s BEFORE Sasquatch emerges! */
        if (spawn_decoy && wave_idx == 3 && i == 0) {
            sq[i].state = SQ_WAIT;
            sq[i].sub_timer = 36;
        } else {
            sq[i].state = SQ_EMERGE;
            sq[i].sub_timer = 24;
        }

        if (sq[i].kind == 2) sq[i].score_code = POP_2000;
        else if (sq[i].kind == 1) sq[i].score_code = (round_num >= 3) ? POP_1500 : POP_1000;
        else sq[i].score_code = (round_num >= 3) ? POP_800 : POP_500;
    }

    sfx_play(ufo.active ? SFX_UFO : SFX_RUSTLE);
    game_state = ST_WAVE_PLAY;
}

static void register_squatch_hit(unsigned char idx) {
    static const unsigned char pts_h[5] = { 5, 8, 10, 15, 20 };
    sq[idx].state = SQ_HIT;
    sq[idx].sub_timer = 22;
    sq[idx].pop_x = sq[idx].x;
    sq[idx].pop_y = (sq[idx].y > 24) ? (unsigned char)(sq[idx].y - 12) : 12;
    sq[idx].pop_timer = 45;

    hits_arr[sq[idx].slot_idx] = 1;
    round_hits++;
    add_score_hundreds(pts_h[sq[idx].score_code]);

    sfx_play((sq[idx].kind == 2) ? SFX_GOLD : SFX_HIT);
    hud_update_score();
    hud_update_hits(1);
}

static void register_ufo_hit(void) {
    ufo.active = 2;
    ufo.pop_x = ufo.x;
    ufo.pop_y = ufo.y;
    ufo.pop_timer = 42;
    add_score_hundreds(15); /* +1500 */
    sfx_play(SFX_GOLD);
    hud_update_score();
}

static void register_prop_hit(void) {
    prop.active = 0;
    prop.shot = 1;
    prop.pop_timer = 42;
    add_score_hundreds(10); /* +1000 */
    if (shots_left < 3) shots_left++; /* +1 shell refill! */
    sfx_play(SFX_PROP);
    hud_update_shots();
    hud_update_score();
}

static void register_decoy_hit(void) {
    decoy.active = 2;
    decoy.pop_timer = 46;
    decoy_scolded = 1;
    sub_score_hundreds(5); /* -500 */
    sfx_play(SFX_DECOY);
    hud_update_score();
}

static unsigned char is_hittable(unsigned char i) {
    return (sq[i].state == SQ_EMERGE || sq[i].state == SQ_ROAM ||
            sq[i].state == SQ_LOOK || sq[i].state == SQ_ESCAPE);
}

static void fire_zapper_shot(void) {
    unsigned char i;
    unsigned char is_two = (game_mode == MODE_FREE && two_squatch);
    unsigned char count = is_two ? 2 : 1;
    unsigned char hit_type = 0; /* 0=miss, 1=sq, 2=ufo, 3=prop, 4=decoy */
    unsigned char hit_idx = 0;
    unsigned char cheat;

    if (shots_left == 0) {
        sfx_play(SFX_EMPTY);
        return;
    }

    shots_left--;
    sfx_play(SFX_SHOT);

    /* Phase 1: Anti-cheat all-black frame */
    oam_clear_all();
    flash_mode = FLASH_BLACK;
    wait_vblank();
    cheat = zapper_poll_black_frame();

    /* Phase 2: Sequential white hitbox frames (Sasquatches -> UFO -> Prop -> Decoy) */
    if (!cheat) {
        for (i = 0; i < count; i++) {
            Squatch *s = &sq[i];
            if (!is_hittable(i)) continue;
            if (zapper_test_box((s->x > 4) ? (unsigned char)(s->x - 4) : 0, s->y, 4, 4)) {
                hit_type = 1;
                hit_idx = i;
                break;
            }
        }
        if (hit_type == 0 && ufo.active == 1 &&
            zapper_test_box((ufo.x > 4) ? (unsigned char)(ufo.x - 4) : 0,
                            (ufo.y > 4) ? (unsigned char)(ufo.y - 4) : 0, 4, 3)) {
            hit_type = 2;
        }
        if (hit_type == 0 && prop.active == 1 &&
            zapper_test_box((prop.x > 4) ? (unsigned char)(prop.x - 4) : 0,
                            (prop.y > 4) ? (unsigned char)(prop.y - 4) : 0, 3, 3)) {
            hit_type = 3;
        }
        if (hit_type == 0 && decoy.active == 1 &&
            zapper_test_box((decoy.x > 4) ? (unsigned char)(decoy.x - 4) : 0, decoy.y, 3, 3)) {
            hit_type = 4;
        }
    }

    /* Phase 3: Restore normal palette & apply hit */
    flash_mode = FLASH_NONE;
    pal_dirty = 1;
    hud_update_shots();
    if (hit_type == 1) register_squatch_hit(hit_idx);
    else if (hit_type == 2) register_ufo_hit();
    else if (hit_type == 3) register_prop_hit();
    else if (hit_type == 4) register_decoy_hit();
    wait_vblank();
}

static void fire_gamepad_shot(void) {
    unsigned char i;
    unsigned char is_two = (game_mode == MODE_FREE && two_squatch);
    unsigned char count = is_two ? 2 : 1;
    unsigned char cx = (unsigned char)(cross_x + 8);
    unsigned char cy = (unsigned char)(cross_y + 8);

    if (shots_left == 0) {
        sfx_play(SFX_EMPTY);
        return;
    }

    shots_left--;
    sfx_play(SFX_SHOT);
    hud_update_shots();

    flash_mode = FLASH_BLACK;
    wait_vblank();
    flash_mode = FLASH_NONE;
    pal_dirty = 1;

    for (i = 0; i < count; i++) {
        if (!is_hittable(i)) continue;
        if (cx >= (sq[i].x > 4 ? sq[i].x - 4 : 0) && cx <= sq[i].x + 28 &&
            cy >= sq[i].y && cy <= sq[i].y + 34) {
            register_squatch_hit(i);
            return;
        }
    }
    if (ufo.active == 1 && cx >= (ufo.x > 4 ? ufo.x - 4 : 0) && cx <= ufo.x + 28 &&
        cy >= (ufo.y > 4 ? ufo.y - 4 : 0) && cy <= ufo.y + 20) {
        register_ufo_hit();
        return;
    }
    if (prop.active == 1 && cx >= (prop.x > 4 ? prop.x - 4 : 0) && cx <= prop.x + 20 &&
        cy >= (prop.y > 4 ? prop.y - 4 : 0) && cy <= prop.y + 20) {
        register_prop_hit();
        return;
    }
    if (decoy.active == 1 && cx >= (decoy.x > 4 ? decoy.x - 4 : 0) && cx <= decoy.x + 26 &&
        cy >= decoy.y && cy <= decoy.y + 26) {
        register_decoy_hit();
        return;
    }
}

static void update_bonus_entities(void) {
    /* UFO motion */
    if (ufo.active == 1) {
        int nx = (int)ufo.x + ufo.vx;
        ufo.anim++;
        if (nx < 2 || nx > 230) {
            ufo.active = 0;
        } else {
            ufo.x = (unsigned char)nx;
            ufo.y = (unsigned char)(ufo.base_y + (((ufo.anim >> 3) & 1) ? 3 : 0));
        }
    }
    if (ufo.pop_timer > 0) {
        ufo.pop_timer--;
        if (ufo.pop_timer == 0 && ufo.active == 2) ufo.active = 0;
        if ((ufo.pop_timer & 3) == 0 && ufo.pop_y > 12) ufo.pop_y--;
    }

    /* Friendly Decoy motion */
    if (decoy.active == 1) {
        decoy.anim++;
        if ((decoy.anim & 1) == 0) {
            int nx = (int)decoy.x + decoy.vx;
            if (nx < 8 || nx > 224) {
                decoy.vx = (signed char)(-decoy.vx);
                decoy.dir = (decoy.vx < 0) ? 1 : 0;
            } else {
                decoy.x = (unsigned char)nx;
            }
        }
        if (decoy.timer > 0) decoy.timer--;
        else decoy.active = 0;
    }
    if (decoy.pop_timer > 0) {
        decoy.pop_timer--;
        if (decoy.pop_timer == 0 && decoy.active == 2) decoy.active = 0;
    }

    /* Stage Prop pop timer */
    if (prop.pop_timer > 0) prop.pop_timer--;
}

static void update_squatches(void) {
    unsigned char i;
    unsigned char is_two = (game_mode == MODE_FREE && two_squatch);
    unsigned char count = is_two ? 2 : 1;
    unsigned char all_done = 1;
    unsigned char any_escaping = 0;

    update_bonus_entities();

    if (shots_left == 0) {
        for (i = 0; i < count; i++) {
            if (sq[i].state == SQ_EMERGE || sq[i].state == SQ_ROAM ||
                sq[i].state == SQ_LOOK || sq[i].state == SQ_WAIT) {
                if (sq[i].state == SQ_WAIT) sq[i].y = 140;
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
            case SQ_WAIT:
                all_done = 0;
                if (s->sub_timer > 0) s->sub_timer--;
                else {
                    s->state = SQ_EMERGE;
                    s->sub_timer = 24;
                    sfx_play(SFX_RUSTLE);
                }
                break;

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
                {
                    int nx = (int)s->x + s->vx;
                    if (nx < 20) { nx = 20; s->vx = (signed char)(-s->vx); s->dir = 0; }
                    if (nx > 212) { nx = 212; s->vx = (signed char)(-s->vx); s->dir = 1; }
                    s->x = (unsigned char)nx;
                }
                if ((s->anim & 3) == 0) {
                    int ny = (int)s->y + s->vy;
                    if (ny < 84) { ny = 84; s->vy = 1; }
                    if (ny > 142) { ny = 142; s->vy = -1; }
                    s->y = (unsigned char)ny;
                }
                if (s->sub_timer > 0) {
                    s->sub_timer--;
                } else {
                    unsigned char r = rand8();
                    if ((r & 3) == 0) {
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
                if (s->y >= 170) s->state = SQ_GONE;
                break;

            default:
                break;
        }
    }

    if (any_escaping) {
        flash_mode = FLASH_SKY_WARN;
    } else if (flash_mode == FLASH_SKY_WARN) {
        flash_mode = FLASH_NONE;
        pal_dirty = 1;
    }

    if (all_done) {
        unsigned char got = 0;
        flash_mode = FLASH_NONE;
        pal_dirty = 1;
        for (i = 0; i < count; i++) {
            if (hits_arr[sq[i].slot_idx] == 1) got++;
        }
        wave_result = decoy_scolded ? 2 : (got > 0 ? 1 : 0);
        popup_y = 172;
        state_timer = 76;
        if (wave_result == 2) sfx_play(SFX_DECOY);
        else sfx_play((wave_result > 0) ? SFX_BLIP : SFX_LAUGH);
        hud_update_hits(0);
        game_state = ST_WAVE_END;
    }
}

static void draw_hunt_sprites(void) {
    unsigned char i;
    unsigned char is_two = (game_mode == MODE_FREE && two_squatch);
    unsigned char count = is_two ? 2 : 1;

    /* 1. Signature interactive stage prop */
    if (prop.active) {
        unsigned char py = prop.y;
        if (cur_loc == LOC_TRILLIUM && (nmi_count & 0x10)) py++;
        draw_meta(prop.x, py, prop_spr_tbl[cur_loc], 2, 2, prop_pal_tbl[cur_loc], 0, 184);
        if ((nmi_count & 0x18) == 0) {
            oam_spr((unsigned char)(prop.x + 10), (unsigned char)(py - 4), SPR_SPARKLE, OAM_PAL0);
        }
    }
    if (prop.pop_timer > 0) {
        unsigned char py = (prop.y > 16) ? (unsigned char)(prop.y - 12) : 10;
        if (prop.pop_timer > 30) {
            oam_spr((unsigned char)(prop.x + 4), prop.y, SPR_BURST0, OAM_PAL0);
        }
        draw_score_popup(prop.x, py, POP_1000);
        oam_spr((unsigned char)(prop.x + 8), (unsigned char)(py - 10), SPR_PLUS1, OAM_PAL0);
    }

    /* 2. Flying UFO Bonus */
    if (ufo.active == 1) {
        unsigned char base = (ufo.anim & 8) ? SPR_UFO1 : SPR_UFO0;
        draw_meta(ufo.x, ufo.y, base, 3, 2, OAM_PAL2, 0, 184);
    }
    if (ufo.pop_timer > 0) {
        if (ufo.pop_timer > 28) {
            oam_spr((unsigned char)(ufo.pop_x + 8), (unsigned char)(ufo.pop_y + 4),
                    (ufo.pop_timer & 2) ? SPR_BURST0 : (SPR_BURST0 + 1), OAM_PAL0);
        }
        draw_score_popup(ufo.pop_x, ufo.pop_y, POP_1500);
    }

    /* 3. Friendly Decoy (Hiker or Black Bear) */
    if (decoy.active == 1) {
        if (decoy.kind == 0) {
            unsigned char base = (decoy.anim & 16) ? SPR_HIKER1 : SPR_HIKER0;
            draw_meta(decoy.x, decoy.y, base, 2, 3, OAM_PAL3, decoy.dir, 160);
        } else {
            unsigned char base = (decoy.anim & 8) ? SPR_BEAR1 : SPR_BEAR0;
            draw_meta(decoy.x, decoy.y, base, 3, 2, OAM_PAL2, decoy.dir, 160);
        }
    }
    if (decoy.pop_timer > 0) {
        unsigned char py = (decoy.y > 16) ? (unsigned char)(decoy.y - 12) : 12;
        oam_spr((unsigned char)(decoy.x + 6), decoy.y, SPR_CROSS_X, OAM_PAL3);
        draw_score_popup(decoy.x, py, POP_NEG500);
    }

    /* 4. Sasquatches (Brown / Silverback / Golden!) */
    for (i = 0; i < count; i++) {
        Squatch *s = &sq[i];
        unsigned char pal;
        unsigned char base = SPR_WALK1;
        unsigned char clip_y = 184;

        if (s->pop_timer > 0) {
            draw_score_popup(s->pop_x, s->pop_y, s->score_code);
        }

        if (s->state == SQ_OFF || s->state == SQ_WAIT || s->state == SQ_GONE) continue;

        if (s->kind == 2) {
            pal = (nmi_count & 4) ? OAM_PAL0 : OAM_PAL2; /* Shimmering Golden/Albino! */
            if (s->state != SQ_FALL && (nmi_count & 8) == 0 && s->y > 8) {
                oam_spr((unsigned char)(s->x + 18), (unsigned char)(s->y - 4), SPR_SPARKLE, OAM_PAL0);
            }
        } else {
            pal = s->kind ? OAM_PAL2 : OAM_PAL1;
        }

        if (s->state == SQ_EMERGE) {
            base = SPR_PEEK;
            clip_y = 160;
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
            if (s->y > 12) {
                oam_spr((unsigned char)(s->x + 8), (unsigned char)(s->y - 10), SPR_ALERT, OAM_PAL3);
            }
            if (s->sub_timer > 12) {
                oam_spr((unsigned char)(s->x + 8), (unsigned char)(s->y + 8),
                        (s->sub_timer & 2) ? SPR_BURST0 : (SPR_BURST0 + 1), OAM_PAL0);
            }
        } else if (s->state == SQ_FALL) {
            base = SPR_FALL;
            clip_y = 160;
        }

        draw_squatch_meta(s->x, s->y, base, pal, s->dir, clip_y);
    }
}

/* ============================================================================
 * Clay-Shooting Bonus Stage (Flying Pinecones & UFO Saucers, No Fail State!)
 * ============================================================================ */

static void load_clay_screen(unsigned char show_banner) {
    unsigned char i;
    ppu_off();
    flash_mode = FLASH_NONE;
    vram_buf_len = 0;
    oam_clear_all();
    cnrom_bank(1);
    vram_unrle(nt_clay_rle);
    load_palette(pal_clay[clay_variant]);

    ppu_write_text_off(2, 24, "BNS ");
    ppu_write_text_off(8, 24, clay_variant ? "NIGHT UFO SKIES " : "SUNSET PINECONES");
    ppu_set_addr(0x2000 + (27u << 5) + 12);
    for (i = 0; i < 10; i++) *(volatile unsigned char *)0x2007 = T_BLACK;
    ppu_set_addr(0x2000 + (26u << 5) + 24);
    for (i = 0; i < 6; i++) *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + score_d[i]);
    ppu_set_addr(0x2000 + (26u << 5) + 12);
    for (i = 0; i < 10; i++) *(volatile unsigned char *)0x2007 = (hits_arr[i] == 1) ? T_SQ_HIT : T_SQ_MISS;

    if (show_banner) {
        ppu_write_box_off(4, 4, 24, 8);
        ppu_write_text_off(9, 5, "BONUS STAGE!");
        ppu_write_text_off(7, 7, clay_variant ? "CRATER UFO ARMADA" : "PINECONE & UFO SKEET");
        ppu_write_text_off(7, 9, "BLAST 10 FOR +5000!");
    }
    ppu_on();
}

static void spawn_clay_volley(void) {
    unsigned char i;
    unsigned char base_slot = (unsigned char)(wave_idx << 1);
    shots_left = 3;
    hud_update_shots();

    for (i = 0; i < 2; i++) {
        ClayTarget *c = &clay[i];
        unsigned char r = rand8();
        c->active = 1;
        c->slot_idx = (unsigned char)(base_slot + i);
        if (clay_variant == 0) c->kind = (i == 1 && (r & 1)) ? 1 : 0;
        else c->kind = (i == 0 || (r & 1)) ? 1 : 0;

        c->x = (i == 0) ? 10 : 220;
        c->y = c->kind ? (unsigned char)(34 + (r & 0x2F)) : (unsigned char)(132 - (r & 0x1F));
        c->vx = (i == 0) ? (signed char)(2 + clay_variant) : (signed char)(-2 - clay_variant);
        c->vy = c->kind ? 0 : -3;
        c->anim = 0;
        c->grav_cnt = 0;
        c->pop_timer = 0;
    }
    sfx_play(clay_variant ? SFX_UFO : SFX_RUSTLE);
    game_state = ST_CLAY_PLAY;
}

static void register_clay_hit(unsigned char idx) {
    ClayTarget *c = &clay[idx];
    c->active = 2;
    c->pop_x = c->x;
    c->pop_y = c->y;
    c->pop_timer = 32;
    hits_arr[c->slot_idx] = 1;
    round_hits++;
    add_score_hundreds(c->kind ? 10 : 5);
    sfx_play(c->kind ? SFX_GOLD : SFX_HIT);
    hud_update_score();
    hud_update_hits(0);
}

static void fire_clay_shot(unsigned char is_zapper) {
    unsigned char i;
    unsigned char hit_idx = 0xFF;

    if (shots_left == 0) {
        sfx_play(SFX_EMPTY);
        return;
    }
    shots_left--;
    sfx_play(SFX_SHOT);

    if (is_zapper) {
        unsigned char cheat;
        oam_clear_all();
        flash_mode = FLASH_BLACK;
        wait_vblank();
        cheat = zapper_poll_black_frame();
        if (!cheat) {
            for (i = 0; i < 2; i++) {
                ClayTarget *c = &clay[i];
                if (c->active != 1) continue;
                if (zapper_test_box((c->x > 4) ? (unsigned char)(c->x - 4) : 0,
                                    (c->y > 4) ? (unsigned char)(c->y - 4) : 0, 4, 3)) {
                    hit_idx = i;
                    break;
                }
            }
        }
        flash_mode = FLASH_NONE;
        pal_dirty = 1;
        hud_update_shots();
        if (hit_idx != 0xFF) register_clay_hit(hit_idx);
        wait_vblank();
    } else {
        unsigned char cx = (unsigned char)(cross_x + 8);
        unsigned char cy = (unsigned char)(cross_y + 8);
        hud_update_shots();
        flash_mode = FLASH_BLACK;
        wait_vblank();
        flash_mode = FLASH_NONE;
        pal_dirty = 1;
        for (i = 0; i < 2; i++) {
            ClayTarget *c = &clay[i];
            if (c->active != 1) continue;
            if (cx >= (c->x > 4 ? c->x - 4 : 0) && cx <= c->x + 28 &&
                cy >= (c->y > 4 ? c->y - 4 : 0) && cy <= c->y + 22) {
                register_clay_hit(i);
                break;
            }
        }
    }
}

static void update_clay_play(void) {
    unsigned char i;
    unsigned char all_done = 1;

    for (i = 0; i < 2; i++) {
        ClayTarget *c = &clay[i];
        if (c->pop_timer > 0) {
            c->pop_timer--;
            if (c->pop_timer == 0 && c->active == 2) c->active = 0;
        }
        if (c->active == 1) {
            int nx = (int)c->x + c->vx;
            int ny = (int)c->y + c->vy;
            all_done = 0;
            c->anim++;
            if (c->kind == 0) {
                c->grav_cnt++;
                if (c->grav_cnt >= 14) {
                    c->grav_cnt = 0;
                    if (c->vy < 3) c->vy++;
                }
            } else {
                if ((c->anim & 15) == 0) {
                    c->vy = (c->anim & 16) ? -1 : 1;
                }
            }
            if (nx < 4 || nx > 232 || ny < 12 || ny > 158) {
                c->active = 0;
                hits_arr[c->slot_idx] = 2;
            } else {
                c->x = (unsigned char)nx;
                c->y = (unsigned char)ny;
            }
        } else if (c->active == 2) {
            all_done = 0;
        }
    }

    if (all_done) {
        wave_idx++;
        if (wave_idx < 5) spawn_clay_volley();
        else game_state = ST_CLAY_END;
    }
}

static void draw_clay_sprites(void) {
    unsigned char i;
    for (i = 0; i < 2; i++) {
        ClayTarget *c = &clay[i];
        if (c->active == 1) {
            if (c->kind == 0) {
                draw_meta(c->x, c->y, (c->anim & 4) ? SPR_PROP_CONE1 : SPR_PROP_CONE0, 2, 2, OAM_PAL1, 0, 168);
            } else {
                draw_meta(c->x, c->y, (c->anim & 8) ? SPR_UFO1 : SPR_UFO0, 3, 2, OAM_PAL2, 0, 168);
            }
        } else if (c->pop_timer > 0) {
            if (c->pop_timer > 20) {
                oam_spr((unsigned char)(c->pop_x + 4), c->pop_y,
                        (c->pop_timer & 2) ? SPR_BURST0 : (SPR_BURST0 + 1), OAM_PAL0);
            }
            draw_score_popup(c->pop_x, c->pop_y, c->kind ? POP_1000 : POP_500);
        }
    }
}

/* ============================================================================
 * Mt. Hood Summit Finale: 10-Hit Alpha 'Squatch Boss Duel!
 * ============================================================================ */

static const unsigned char crag_x_tbl[3] = { 28, 114, 198 };

static void load_summit_screen(unsigned char show_banner) {
    unsigned char i;
    ppu_off();
    flash_mode = FLASH_NONE;
    vram_buf_len = 0;
    oam_clear_all();
    cnrom_bank(0);
    vram_unrle(nt_summit_rle);
    load_palette(pal_summit);

    ppu_set_addr(0x2000 + (26u << 5) + 2);
    for (i = 0; i < 3; i++) *(volatile unsigned char *)0x2007 = (i < player_hearts) ? T_HEART_FULL : T_HEART_EMP;
    ppu_set_addr(0x2000 + (26u << 5) + 12);
    for (i = 0; i < 10; i++) *(volatile unsigned char *)0x2007 = (i < boss_hp) ? T_HP_FULL : T_HP_EMP;
    ppu_set_addr(0x2000 + (26u << 5) + 24);
    for (i = 0; i < 6; i++) *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + score_d[i]);

    if (show_banner) {
        ppu_write_box_off(4, 4, 24, 8);
        ppu_write_text_off(7, 5, "MT. HOOD SUMMIT!");
        ppu_write_text_off(6, 7, "ALPHA 'SQUATCH BOSS");
        ppu_write_text_off(6, 9, "BLAST HIS SNOWBALLS!");
    }
    ppu_on();
}

static void spawn_snowball(void) {
    unsigned char i;
    for (i = 0; i < 2; i++) {
        Snowball *sn = &snow[i];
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

static void register_snowball_hit(unsigned char idx) {
    Snowball *sn = &snow[idx];
    sn->active = 2;
    sn->pop_timer = 24;
    add_score_hundreds(2);
    sfx_play(SFX_SNOW_HIT);
    hud_update_score();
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
        snow[0].active = 0;
        snow[1].active = 0;
        add_score_hundreds(50);
        hud_update_score();
        music_play(MUS_STOP);
        sfx_play(SFX_VICTORY);
    }
}

static void fire_boss_shot(unsigned char is_zapper) {
    unsigned char i;
    unsigned char hit_type = 0;
    unsigned char hit_idx = 0;

    if (boss_cooldown > 0) return;
    boss_cooldown = 10;
    sfx_play(SFX_SHOT);

    if (is_zapper) {
        unsigned char cheat;
        oam_clear_all();
        flash_mode = FLASH_BLACK;
        wait_vblank();
        cheat = zapper_poll_black_frame();

        if (!cheat) {
            for (i = 0; i < 2; i++) {
                Snowball *sn = &snow[i];
                if (sn->active != 1) continue;
                if (zapper_test_box((sn->x > 4) ? (unsigned char)(sn->x - 4) : 0,
                                    (sn->y > 4) ? (unsigned char)(sn->y - 4) : 0, 3, 3)) {
                    hit_type = 1;
                    hit_idx = i;
                    break;
                }
            }
            if (hit_type == 0 && (boss_state == 1 || boss_state == 2) &&
                zapper_test_box((boss_x > 4) ? (unsigned char)(boss_x - 4) : 0,
                                (boss_y > 8) ? (unsigned char)(boss_y - 8) : 0, 4, 5)) {
                hit_type = 2;
            }
        }
        flash_mode = FLASH_NONE;
        pal_dirty = 1;
        if (hit_type == 1) register_snowball_hit(hit_idx);
        else if (hit_type == 2) register_boss_hit();
        wait_vblank();
    } else {
        unsigned char cx = (unsigned char)(cross_x + 8);
        unsigned char cy = (unsigned char)(cross_y + 8);
        flash_mode = FLASH_BLACK;
        wait_vblank();
        flash_mode = FLASH_NONE;
        pal_dirty = 1;

        for (i = 0; i < 2; i++) {
            Snowball *sn = &snow[i];
            if (sn->active != 1) continue;
            if (cx >= (sn->x > 6 ? sn->x - 6 : 0) && cx <= sn->x + 22 &&
                cy >= (sn->y > 6 ? sn->y - 6 : 0) && cy <= sn->y + 22) {
                register_snowball_hit(i);
                return;
            }
        }
        if ((boss_state == 1 || boss_state == 2) &&
            cx >= (boss_x > 4 ? boss_x - 4 : 0) && cx <= boss_x + 28 &&
            cy >= (boss_y > 8 ? boss_y - 8 : 0) && cy <= boss_y + 34) {
            register_boss_hit();
        }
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
        Snowball *sn = &snow[i];
        if (sn->pop_timer > 0) {
            sn->pop_timer--;
            if (sn->pop_timer == 0 && sn->active == 2) sn->active = 0;
        }
        if (sn->active == 1) {
            sn->age++;
            if ((sn->age & 1) == 0) {
                int nx = (int)sn->x + sn->vx;
                if (nx >= 12 && nx <= 228) sn->x = (unsigned char)nx;
            }
            if (sn->age < 20) {
                if ((sn->age & 1) == 0 && sn->y > 24) sn->y--;
            } else if (sn->age > 34) {
                if ((sn->age & 1) == 0 && sn->y < 146) sn->y++;
            }
            if (sn->age >= 88) {
                sn->active = 0;
                if (player_hearts > 0) player_hearts--;
                hurt_flash = 16;
                sfx_play(SFX_PLAYER_HIT);
                hud_update_boss_bars();
                if (player_hearts == 0) {
                    flash_mode = FLASH_NONE;
                    pal_dirty = 1;
                    game_state = ST_BOSS_END;
                    return;
                }
            }
        }
    }

    switch (boss_state) {
        case 0:
            if (boss_timer > 0) boss_timer--;
            else {
                unsigned char next_c = (unsigned char)(rand8() % 3);
                if (next_c == boss_crag) next_c = (unsigned char)((next_c + 1) % 3);
                boss_crag = next_c;
                boss_x = crag_x_tbl[boss_crag];
                boss_y = 148;
                boss_dir = (boss_x > 128) ? 1 : 0;
                boss_vx = boss_dir ? -1 : 1;
                boss_state = 1;
                boss_timer = (unsigned char)(64 + (boss_hp << 2));
            }
            break;

        case 1:
            if (boss_y > 106) {
                boss_y -= 2;
            } else {
                int nx = (int)boss_x + boss_vx;
                if (nx < 16 || nx > 212) {
                    boss_vx = (signed char)(-boss_vx);
                    boss_dir = (boss_vx < 0) ? 1 : 0;
                } else if ((nmi_count & 1) == 0 || boss_hp <= 4) {
                    boss_x = (unsigned char)nx;
                }
            }
            if (boss_timer > 0) {
                boss_timer--;
                if (boss_timer == 28 || (boss_hp <= 4 && boss_timer == 52)) {
                    boss_state = 2;
                    spawn_snowball();
                }
            } else {
                boss_state = 0;
                boss_timer = (unsigned char)(26 + (boss_hp << 1));
            }
            break;

        case 2:
            if (boss_timer > 0) boss_timer--;
            if ((boss_timer & 0x0F) == 0) boss_state = 1;
            break;

        case 3:
            if (boss_y < 152) boss_y += 2;
            if (boss_timer > 0) boss_timer--;
            else {
                boss_state = 0;
                boss_timer = 22;
            }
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
        unsigned char base = SPR_LOOK;
        if (boss_state == 1) base = (nmi_count & 8) ? SPR_WALK1 : SPR_WALK2;
        else if (boss_state == 2) base = SPR_LAUGH1;
        else if (boss_state == 3) base = SPR_HIT;
        else if (boss_state == 4) base = SPR_FALL;

        if (boss_y >= 10 && boss_state != 4) {
            draw_meta(boss_x, (unsigned char)(boss_y - 8), SPR_BOSS_CROWN, 3, 1, pal, boss_dir, 148);
        }
        draw_squatch_meta(boss_x, boss_y, base, pal, boss_dir, 148);
        if (boss_hit_flash > 10) {
            oam_spr((unsigned char)(boss_x + 8), (unsigned char)(boss_y + 6), SPR_BURST0, OAM_PAL3);
        }
    }

    for (i = 0; i < 2; i++) {
        Snowball *sn = &snow[i];
        if (sn->active == 1) {
            if (sn->age < 32) {
                oam_spr(sn->x, sn->y, SPR_SNOW_SM, OAM_PAL0);
            } else {
                draw_meta(sn->x, sn->y, SPR_SNOW_LG, 2, 2,
                          (sn->age > 66 && (nmi_count & 4)) ? OAM_PAL2 : OAM_PAL0, 0, 184);
            }
        } else if (sn->pop_timer > 0) {
            if (sn->pop_timer > 14) {
                oam_spr(sn->x, sn->y, SPR_BURST0, OAM_PAL0);
            }
            draw_score_popup(sn->x, sn->y, POP_200);
        }
    }
}

/* ============================================================================
 * Main Loop
 * ============================================================================ */

void main(void) {
    static const unsigned char title_row_y[4] = { 152, 168, 184, 200 };
    static const unsigned char loc_row_y[7]   = { 120, 136, 152, 168, 184, 200, 216 };
    static const unsigned char retry_row_y[2] = { 56, 72 };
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
                        title_sq_pause = 44;
                    }
                }

                oam_clear_all();
                draw_squatch_meta(
                    title_sq_x, 108,
                    (title_sq_pause > 0) ? SPR_LOOK : ((nmi_count & 8) ? SPR_WALK1 : SPR_WALK2),
                    OAM_PAL1, title_sq_dir, 184
                );

                for (i = 0; i < 4; i++) {
                    vq_put_tile(5, (unsigned char)(19 + (i << 1)), (i == menu_cursor) ? T_CURSOR : T_BLACK);
                }

                if (pad_new & (PAD_DOWN | PAD_SELECT)) {
                    menu_cursor = (unsigned char)((menu_cursor + 1) & 3);
                    sfx_play(SFX_BLIP);
                }
                if (pad_new & PAD_UP) {
                    menu_cursor = (unsigned char)((menu_cursor + 3) & 3);
                    sfx_play(SFX_BLIP);
                }
                if ((pad_new & (PAD_LEFT | PAD_RIGHT)) && menu_cursor == 2) {
                    two_squatch ^= 1;
                    sfx_play(SFX_BLIP);
                    vq_put_text(7, 23, two_squatch ? "MODE: 2-'SQUATCH" : "MODE: 1-'SQUATCH");
                }
                if ((pad_new & (PAD_LEFT | PAD_RIGHT)) && menu_cursor == 3) {
                    ctrl_mode ^= 1;
                    sfx_play(SFX_BLIP);
                    vq_put_text(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
                }

                if (zap_fired) {
                    unsigned char shot_row = zapper_check_menu_rows(title_row_y, 4);
                    if (shot_row != 0xFF) menu_cursor = shot_row;
                    if (menu_cursor == 0) start_story_hunt();
                    else if (menu_cursor == 1) enter_loc_select_screen();
                    else if (menu_cursor == 2) {
                        two_squatch ^= 1;
                        sfx_play(SFX_BLIP);
                        vq_put_text(7, 23, two_squatch ? "MODE: 2-'SQUATCH" : "MODE: 1-'SQUATCH");
                    } else {
                        ctrl_mode ^= 1;
                        sfx_play(SFX_BLIP);
                        vq_put_text(7, 25, ctrl_mode ? "CTRL: GAMEPAD" : "CTRL: ZAPPER ");
                    }
                    break;
                }

                if (pad_new & (PAD_START | PAD_A)) {
                    sfx_play(SFX_BLIP);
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

            /* ------------------------------------------------------------
             * LOCATION SELECT (4 Locations + Clay Bonus + Summit Boss!)
             * ------------------------------------------------------------ */
            case ST_LOC_SELECT: {
                unsigned char i;
                oam_clear_all();
                /* Small peeking Sasquatch above menu */
                draw_squatch_meta(220, 64, SPR_LOOK, OAM_PAL1, 1, 96);

                for (i = 0; i < 7; i++) {
                    vq_put_tile(5, (unsigned char)(15 + (i << 1)), (i == menu_cursor) ? T_CURSOR : T_BLACK);
                }

                if (pad_new & (PAD_DOWN | PAD_SELECT)) {
                    menu_cursor = (menu_cursor >= 6) ? 0 : (unsigned char)(menu_cursor + 1);
                    sfx_play(SFX_BLIP);
                }
                if (pad_new & PAD_UP) {
                    menu_cursor = (menu_cursor == 0) ? 6 : (unsigned char)(menu_cursor - 1);
                    sfx_play(SFX_BLIP);
                }
                if (pad_new & PAD_B) {
                    sfx_play(SFX_BLIP);
                    enter_title_screen();
                    break;
                }

                if (zap_fired) {
                    unsigned char shot_row = zapper_check_menu_rows(loc_row_y, 7);
                    if (shot_row != 0xFF) menu_cursor = shot_row;
                    if (menu_cursor < 6) start_free_stage(menu_cursor);
                    else enter_title_screen();
                    break;
                }

                if (pad_new & (PAD_START | PAD_A)) {
                    sfx_play(SFX_BLIP);
                    if (menu_cursor < 6) start_free_stage(menu_cursor);
                    else enter_title_screen();
                }
                break;
            }

            /* ------------------------------------------------------------
             * STORY CUTSCENE / VICTORY SCREEN (Trigger or Start advances!)
             * ------------------------------------------------------------ */
            case ST_STORY: {
                oam_clear_all();
                /* Portrait inside cols 2..7, rows 15..22 -> x=28, y=136 */
                if (story_scene == SCENE_SUMMIT) {
                    draw_meta(28, 128, SPR_BOSS_CROWN, 3, 1, OAM_PAL2, 0, 180);
                    draw_squatch_meta(28, 136, (nmi_count & 16) ? SPR_LAUGH1 : SPR_LAUGH2, OAM_PAL2, 0, 180);
                } else {
                    draw_ranger_meta(28, 140, 180);
                }
                /* Subtle UFO drifting across top sky during mystery cutscenes! */
                if (story_scene <= SCENE_LOSTLAKE) {
                    unsigned char ux = (unsigned char)((nmi_count) & 0xFF);
                    if (ux > 16 && ux < 224) {
                        draw_meta(ux, 28, (nmi_count & 8) ? SPR_UFO1 : SPR_UFO0, 3, 2, OAM_PAL2, 0, 96);
                    }
                } else if (story_scene == SCENE_VICTORY) {
                    /* Celebratory sparkles over Mt. Hood! */
                    oam_spr(108, 32, (nmi_count & 8) ? SPR_SPARKLE : SPR_GLINT0, OAM_PAL0);
                    oam_spr(148, 28, (nmi_count & 8) ? SPR_GLINT0 : SPR_SPARKLE, OAM_PAL0);
                }

                if (state_timer > 0) {
                    state_timer--;
                } else if (zap_fired || (pad_new & (PAD_START | PAD_A))) {
                    sfx_play(SFX_BLIP);
                    music_play(MUS_STOP);
                    if (story_scene == SCENE_INTRO) {
                        cur_loc = LOC_TRILLIUM;
                        round_num = 1;
                        game_state = ST_ROUND_INIT;
                    } else if (story_scene == SCENE_TIMBERLINE) {
                        cur_loc = LOC_TIMBERLINE;
                        round_num = 2;
                        game_state = ST_ROUND_INIT;
                    } else if (story_scene == SCENE_RAMONA) {
                        cur_loc = LOC_RAMONA;
                        round_num = 3;
                        game_state = ST_ROUND_INIT;
                    } else if (story_scene == SCENE_LOSTLAKE) {
                        cur_loc = LOC_LOSTLAKE;
                        round_num = 4;
                        game_state = ST_ROUND_INIT;
                    } else if (story_scene == SCENE_SUMMIT) {
                        game_state = ST_BOSS_INIT;
                    } else {
                        enter_title_screen();
                    }
                }
                break;
            }

            /* ------------------------------------------------------------
             * REGULAR HUNT ROUND INIT
             * ------------------------------------------------------------ */
            case ST_ROUND_INIT: {
                unsigned char i;
                save_stage_score();
                for (i = 0; i < 10; i++) hits_arr[i] = 0;
                round_hits = 0;
                wave_idx = 0;
                golden_seen = 0;
                prop.shot = 0;
                prop.active = 0;

                if (game_mode == MODE_STORY) {
                    round_targets = 6;
                    round_quota = 4;
                } else {
                    round_targets = 10;
                    round_quota = (unsigned char)(6 + ((round_num - 1) >> 1));
                    if (round_quota > 9) round_quota = 9;
                }

                load_location_screen(1);
                sfx_play(SFX_CLEAR);

                for (i = 0; i < 100; i++) {
                    wait_vblank();
                    poll_inputs();
                    oam_clear_all();
                    draw_ambient_sprites();
                    if (pad_new & (PAD_START | PAD_A)) break;
                }

                load_location_screen(0);
                spawn_wave();
                break;
            }

            /* ------------------------------------------------------------
             * LIVE HUNTING WAVE
             * ------------------------------------------------------------ */
            case ST_WAVE_PLAY: {
                update_gamepad_crosshair();

                if (ctrl_mode == 0 && zap_fired) {
                    fire_zapper_shot();
                } else if (ctrl_mode == 1 && (pad_new & (PAD_A | PAD_B))) {
                    fire_gamepad_shot();
                }

                update_squatches();
                hud_update_hits(1);

                oam_clear_all();
                draw_ambient_sprites();
                draw_hunt_sprites();
                draw_crosshair_if_gamepad();
                break;
            }

            /* ------------------------------------------------------------
             * WAVE END POPUP (Ranger Cheer / Ranger Scold / Laughing 'Squatch)
             * ------------------------------------------------------------ */
            case ST_WAVE_END: {
                unsigned char is_two = (game_mode == MODE_FREE && two_squatch);
                unsigned char max_waves = is_two ? 5 : round_targets;

                if (state_timer > 54) {
                    if (popup_y > 136) popup_y -= 2;
                } else if (state_timer < 18) {
                    if (popup_y < 166) popup_y += 2;
                }

                oam_clear_all();
                draw_ambient_sprites();
                if (wave_result == 2) {
                    /* Ranger pops up scolding you with flashing red X! */
                    draw_ranger_meta(116, popup_y, 160);
                    if ((nmi_count & 4) == 0 && popup_y > 12) {
                        oam_spr(124, (unsigned char)(popup_y - 10), SPR_CROSS_X, OAM_PAL3);
                    }
                } else if (wave_result == 1) {
                    draw_ranger_meta(116, popup_y, 160);
                } else {
                    draw_squatch_meta(116, popup_y, (nmi_count & 8) ? SPR_LAUGH1 : SPR_LAUGH2, OAM_PAL1, 0, 160);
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
             * END OF ROUND TALLY & STORY/ARCADE PROGRESSION
             * ------------------------------------------------------------ */
            case ST_ROUND_END: {
                unsigned char i, k;
                unsigned char sorted = 0;

                oam_clear_all();
                for (i = 0; i < round_targets; i++) {
                    if (hits_arr[i] == 1) sorted++;
                }
                for (i = 0; i < round_targets; i++) {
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
                    ppu_off();
                    ppu_write_box_off(4, 4, 24, 8);
                    if (round_hits == round_targets) {
                        ppu_write_text_off(9, 6, "PERFECT HUNT!");
                        ppu_write_text_off(9, 8, (round_targets == 6) ? "BONUS +5000 " : "BONUS +10000");
                        add_score_hundreds((round_targets == 6) ? 50 : 100);
                    } else {
                        ppu_write_text_off(10, 6, "STAGE CLEAR!");
                        ppu_write_text_off(7, 8, "ONWARD UP MT. HOOD");
                    }
                    hud_write_round_off();
                    ppu_on();

                    sfx_play((round_hits == round_targets) ? SFX_PERFECT : SFX_CLEAR);
                    for (k = 0; k < 110; k++) {
                        wait_vblank();
                        poll_inputs();
                        oam_clear_all();
                        draw_ambient_sprites();
                        if (pad_new & (PAD_START | PAD_A)) break;
                    }

                    if (game_mode == MODE_STORY) {
                        /* Advance along the Mt. Hood Story Trail! */
                        if (cur_loc == LOC_TRILLIUM) {
                            enter_story_scene(SCENE_TIMBERLINE);
                        } else if (cur_loc == LOC_TIMBERLINE) {
                            clay_variant = 0; /* Sunset Ridge Clay Bonus! */
                            game_state = ST_CLAY_INIT;
                        } else if (cur_loc == LOC_RAMONA) {
                            enter_story_scene(SCENE_LOSTLAKE);
                        } else {
                            clay_variant = 1; /* Night Crater Clay Bonus! */
                            game_state = ST_CLAY_INIT;
                        }
                    } else {
                        round_num++;
                        if (round_num > 99) round_num = 99;
                        cur_loc = (unsigned char)((cur_loc + 1) & 3);
                        game_state = ST_ROUND_INIT;
                    }
                } else {
                    if (game_mode == MODE_STORY) {
                        enter_retry_screen(ST_ROUND_INIT, "QUOTA MISSED!     ");
                    } else {
                        ppu_off();
                        ppu_write_box_off(4, 4, 24, 8);
                        ppu_write_text_off(11, 6, "GAME OVER!");
                        ppu_write_text_off(8, 8, "'SQUATCH ESCAPED");
                        hud_write_round_off();
                        ppu_on();

                        sfx_play(SFX_GAMEOVER);
                        popup_y = 136;
                        state_timer = 150;
                        game_state = ST_GAMEOVER;
                    }
                }
                break;
            }

            /* ------------------------------------------------------------
             * CLAY-SHOOTING BONUS STAGE (Init, Play, Summary)
             * ------------------------------------------------------------ */
            case ST_CLAY_INIT: {
                unsigned char i;
                for (i = 0; i < 10; i++) hits_arr[i] = 0;
                round_targets = 10;
                round_hits = 0;
                wave_idx = 0;

                load_clay_screen(1);
                music_play(MUS_CLAY);

                for (i = 0; i < 100; i++) {
                    wait_vblank();
                    poll_inputs();
                    oam_clear_all();
                    if (pad_new & (PAD_START | PAD_A)) break;
                }

                load_clay_screen(0);
                spawn_clay_volley();
                break;
            }

            case ST_CLAY_PLAY: {
                update_gamepad_crosshair();
                if (ctrl_mode == 0 && zap_fired) fire_clay_shot(1);
                else if (ctrl_mode == 1 && (pad_new & (PAD_A | PAD_B))) fire_clay_shot(0);

                update_clay_play();

                oam_clear_all();
                draw_clay_sprites();
                draw_crosshair_if_gamepad();
                break;
            }

            case ST_CLAY_END: {
                unsigned char k;
                music_play(MUS_STOP);
                ppu_off();
                ppu_write_box_off(4, 4, 24, 8);
                if (round_hits == 10) {
                    ppu_write_text_off(8, 6, "PERFECT BONUS!");
                    ppu_write_text_off(9, 8, "BONUS +5000");
                    add_score_hundreds(50);
                } else {
                    ppu_write_text_off(8, 6, "BONUS COMPLETE!");
                    ppu_write_text_off(8, 8, "GREAT SHOOTIN'!");
                }
                ppu_set_addr(0x2000 + (26u << 5) + 24);
                for (k = 0; k < 6; k++) *(volatile unsigned char *)0x2007 = (unsigned char)(0x10 + score_d[k]);
                ppu_on();

                sfx_play((round_hits == 10) ? SFX_PERFECT : SFX_CLEAR);
                for (k = 0; k < 110; k++) {
                    wait_vblank();
                    poll_inputs();
                    oam_clear_all();
                    if (pad_new & (PAD_START | PAD_A)) break;
                }

                if (game_mode == MODE_STORY) {
                    if (clay_variant == 0) enter_story_scene(SCENE_RAMONA);
                    else enter_story_scene(SCENE_SUMMIT);
                } else {
                    enter_loc_select_screen();
                }
                break;
            }

            /* ------------------------------------------------------------
             * MT. HOOD SUMMIT BOSS DUEL (Init, Play, End)
             * ------------------------------------------------------------ */
            case ST_BOSS_INIT: {
                unsigned char i;
                save_stage_score();
                boss_hp = 10;
                player_hearts = 3;
                boss_state = 0;
                boss_crag = 1;
                boss_x = crag_x_tbl[1];
                boss_y = 148;
                boss_timer = 30;
                boss_hit_flash = 0;
                boss_cooldown = 0;
                hurt_flash = 0;
                snow[0].active = 0;
                snow[1].active = 0;

                load_summit_screen(1);
                music_play(MUS_BOSS);

                for (i = 0; i < 110; i++) {
                    wait_vblank();
                    poll_inputs();
                    oam_clear_all();
                    draw_blizzard_ambient();
                    if (pad_new & (PAD_START | PAD_A)) break;
                }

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
                unsigned char k;
                music_play(MUS_STOP);
                flash_mode = FLASH_NONE;
                pal_dirty = 1;

                if (boss_hp == 0) {
                    if (game_mode == MODE_STORY) {
                        enter_story_scene(SCENE_VICTORY);
                    } else {
                        ppu_off();
                        ppu_write_box_off(4, 4, 24, 8);
                        ppu_write_text_off(7, 6, "ALPHA DEFEATED!");
                        ppu_write_text_off(9, 8, "BONUS +5000");
                        ppu_on();
                        for (k = 0; k < 120; k++) {
                            wait_vblank();
                            poll_inputs();
                            oam_clear_all();
                            draw_blizzard_ambient();
                            if (pad_new & (PAD_START | PAD_A)) break;
                        }
                        enter_loc_select_screen();
                    }
                } else {
                    if (game_mode == MODE_STORY) {
                        enter_retry_screen(ST_BOSS_INIT, "SNOWED OUT!       ");
                    } else {
                        enter_retry_screen(ST_BOSS_INIT, "SNOWED OUT!       ");
                    }
                }
                break;
            }

            /* ------------------------------------------------------------
             * UNLIMITED RETRY SCREEN (Zeroes stage points, retries cleanly)
             * ------------------------------------------------------------ */
            case ST_RETRY: {
                unsigned char i;
                oam_clear_all();
                draw_squatch_meta(116, 136, (nmi_count & 8) ? SPR_LAUGH1 : SPR_LAUGH2, OAM_PAL1, 0, 160);

                for (i = 0; i < 2; i++) {
                    vq_put_tile(6, (unsigned char)(7 + (i << 1)), (i == menu_cursor) ? T_CURSOR : T_BLACK);
                }

                if (pad_new & (PAD_UP | PAD_DOWN | PAD_SELECT)) {
                    menu_cursor ^= 1;
                    sfx_play(SFX_BLIP);
                }

                if (state_timer > 0) {
                    state_timer--;
                } else if (zap_fired) {
                    unsigned char shot_row = zapper_check_menu_rows(retry_row_y, 2);
                    if (shot_row != 0xFF) menu_cursor = shot_row;
                    if (menu_cursor == 0) {
                        restore_stage_score();
                        game_state = retry_target;
                    } else {
                        enter_title_screen();
                    }
                } else if (pad_new & (PAD_START | PAD_A)) {
                    sfx_play(SFX_BLIP);
                    if (menu_cursor == 0) {
                        restore_stage_score();
                        game_state = retry_target;
                    } else {
                        enter_title_screen();
                    }
                }
                break;
            }

            /* ------------------------------------------------------------
             * GAME OVER (Free Hunt Mode)
             * ------------------------------------------------------------ */
            case ST_GAMEOVER: {
                oam_clear_all();
                draw_ambient_sprites();
                draw_squatch_meta(116, 136, (nmi_count & 8) ? SPR_LAUGH1 : SPR_LAUGH2, OAM_PAL1, 0, 160);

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
