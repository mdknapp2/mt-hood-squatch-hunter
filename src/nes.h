#ifndef NES_H
#define NES_H

/* Controller 1 bitmasks (standard NES order) */
#define PAD_A      0x80
#define PAD_B      0x40
#define PAD_SELECT 0x20
#define PAD_START  0x10
#define PAD_UP     0x08
#define PAD_DOWN   0x04
#define PAD_LEFT   0x02
#define PAD_RIGHT  0x01

/* OAM attribute bits */
#define OAM_PAL0   0x00
#define OAM_PAL1   0x01
#define OAM_PAL2   0x02
#define OAM_PAL3   0x03
#define OAM_BEHIND 0x20
#define OAM_FLIP_H 0x40
#define OAM_FLIP_V 0x80

/* Zapper flash modes read by NMI handler */
#define FLASH_NONE       0
#define FLASH_BLACK      1  /* All BG & sprites pure black $0F */
#define FLASH_TARGET     2  /* All BG $0F black, sprite pal 0 color 3 = $30 white */
#define FLASH_SKY_WARN   3  /* Brief red/pink sky tint when Sasquatch escapes */

/* Sound effects IDs (audio.s) */
#define SFX_SHOT         1
#define SFX_EMPTY        2
#define SFX_HIT          3
#define SFX_LAUGH        4
#define SFX_RUSTLE       5
#define SFX_BLIP         6
#define SFX_CLEAR        7
#define SFX_GAMEOVER     8
#define SFX_PERFECT      9
#define SFX_GOLD         10
#define SFX_UFO          11
#define SFX_DECOY        12
#define SFX_PROP         13
#define SFX_SNOW_THROW   14
#define SFX_SNOW_HIT     15
#define SFX_PLAYER_HIT   16
#define SFX_BOSS_HIT     17
#define SFX_VICTORY      18

/* Music track IDs (audio.s) */
#define MUS_STOP         0
#define MUS_TITLE        1
#define MUS_STORY        2
#define MUS_CLAY         3
#define MUS_BOSS         4

/* Shared globals defined in crt0.s / BSS */
extern volatile unsigned char nmi_count;
extern volatile unsigned char flash_mode;
extern volatile unsigned char pal_dirty;
extern volatile unsigned char vram_buf_len;
#pragma zpsym("nmi_count")
#pragma zpsym("flash_mode")
#pragma zpsym("pal_dirty")
#pragma zpsym("vram_buf_len")
extern unsigned char oam_buf[256];
extern unsigned char pal_buf[32];
extern unsigned char vram_buf[96];

/* Hardware & PPU routines (crt0.s) */
void __fastcall__ ppu_off(void);
void __fastcall__ ppu_on(void);
void __fastcall__ wait_vblank(void);
void __fastcall__ cnrom_bank(unsigned char bank);
void __fastcall__ vram_unrle(const unsigned char *data);
unsigned char __fastcall__ pad_read(void);

/* Zapper hardware routines (zapper.s) */
/* Returns non-zero if Zapper trigger on Port 2 ($4017 bit 4) is currently pulled */
unsigned char __fastcall__ zapper_trigger_raw(void);
/* Waits ~55 scanlines past VBlank to clear CRT phosphor afterglow, then polls $4017 bit 3 until next NMI.
   Returns 1 if light was detected (e.g. aimed at a lamp -> anti-cheat), 0 if dark (legit CRT). */
unsigned char __fastcall__ zapper_poll_black_frame(void);
/* Polls $4017 bit 3 across the entire visible frame until next NMI.
   Returns 1 if bright white target box was detected, 0 otherwise. */
unsigned char __fastcall__ zapper_poll_target_frame(void);

/* Audio routines (audio.s) */
void __fastcall__ audio_init(void);
void __fastcall__ sfx_play(unsigned char id);
void __fastcall__ music_play(unsigned char track); /* 0=stop, 1=title, 2=story, 3=clay, 4=boss */

#endif
