; ============================================================================
; Mt. Hood 'Squatch Hunter — Startup, CNROM Header, NMI & PPU Helpers
; Mapper 3 (CNROM): 32KB PRG-ROM + 32KB CHR-ROM (4x 8KB switchable CHR banks)
; ============================================================================

.export _nmi_count, _flash_mode, _pal_dirty, _vram_buf_len
.export _oam_buf, _pal_buf, _vram_buf
.export _ppu_off, _ppu_on, _wait_vblank, _cnrom_bank, _vram_unrle, _pad_read
.export __STARTUP__:absolute=1

.import _main, _audio_tick
.import zerobss, copydata
.importzp sp

; Hardware registers
PPUCTRL   = $2000
PPUMASK   = $2001
PPUSTATUS = $2002
OAMADDR   = $2003
PPUSCROLL = $2005
PPUADDR   = $2006
PPUDATA   = $2007
OAMDMA    = $4014
JOY1      = $4016

; ----------------------------------------------------------------------------
; iNES 16-byte Header (Mapper 3 CNROM, 32KB PRG, 32KB CHR, Vertical Mirroring)
; ----------------------------------------------------------------------------
.segment "HEADER"
    .byte "NES", $1A
    .byte $02       ; 2 x 16KB PRG-ROM = 32KB
    .byte $04       ; 4 x 8KB  CHR-ROM = 32KB
    .byte $31       ; Mapper 3 (CNROM), Vertical mirroring
    .byte $00       ; Flags 7
    .byte $00, $00, $00, $00, $00, $00, $00, $00

; ----------------------------------------------------------------------------
; Zero Page variables
; ----------------------------------------------------------------------------
.segment "ZEROPAGE"
_nmi_count:    .res 1
_flash_mode:   .res 1
_pal_dirty:    .res 1
_vram_buf_len: .res 1
ppu_mask_sh:   .res 1
ptr_lo:        .res 1
ptr_hi:        .res 1
rle_cnt:       .res 1
pad_tmp:       .res 1

; ----------------------------------------------------------------------------
; OAM Shadow Buffer ($0200-$02FF)
; ----------------------------------------------------------------------------
.segment "OAMBUF"
_oam_buf:      .res 256

; ----------------------------------------------------------------------------
; RAM Buffers
; ----------------------------------------------------------------------------
.segment "BSS"
_pal_buf:      .res 32
_vram_buf:     .res 96

; ----------------------------------------------------------------------------
; Startup Code
; ----------------------------------------------------------------------------
.segment "STARTUP"
reset:
    sei
    cld
    ldx #$40
    stx $4017       ; Disable APU frame IRQ
    ldx #$FF
    txs             ; Init hardware stack
    inx             ; X = 0
    stx PPUCTRL     ; Disable NMI
    stx PPUMASK     ; Disable rendering
    stx $4010       ; Disable DMC IRQs

    ; Wait for 1st VBlank
    bit PPUSTATUS
@vb1:
    bit PPUSTATUS
    bpl @vb1

    ; Clear RAM ($0000-$07FF) and init OAM shadow to $FF (offscreen)
    lda #0
    tax
@clr_ram:
    sta $0000, x
    sta $0100, x
    sta $0300, x
    sta $0400, x
    sta $0500, x
    sta $0600, x
    sta $0700, x
    lda #$FF
    sta _oam_buf, x
    lda #0
    inx
    bne @clr_ram

    ; Wait for 2nd VBlank (PPU now fully warmed up on real NES hardware!)
@vb2:
    bit PPUSTATUS
    bpl @vb2

    ; Initialize cc65 C runtime data, BSS, and C parameter stack at $0800
    jsr zerobss
    jsr copydata
    lda #$00
    sta sp
    lda #$08
    sta sp+1

    ; Select CHR Bank 0 safely
    lda #0
    jsr _cnrom_bank

    ; Enable NMI (rendering stays off until main enables it)
    lda #$88        ; NMI on, BG=$0000, Sprites=$1000
    sta PPUCTRL

    jmp _main

; ----------------------------------------------------------------------------
; NMI Handler — Cycle-safe VBlank updates (OAM DMA, Palette, VRAM Queue, Audio)
; ----------------------------------------------------------------------------
nmi:
    pha
    txa
    pha
    tya
    pha

    ; Only perform PPU OAM/VRAM updates when rendering is active
    lda ppu_mask_sh
    bne @do_ppu
    jmp @skip_ppu
@do_ppu:

    ; 1. OAM Sprite DMA ($0200 -> OAM)
    lda #$00
    sta OAMADDR
    lda #>_oam_buf
    sta OAMDMA

    ; 2. Palette Upload (handles Zapper flash modes cleanly!)
    lda _flash_mode
    beq @check_normal_pal

    cmp #1          ; FLASH_BLACK: all 32 palette bytes = $0F pure black
    beq @pal_all_black
    cmp #2          ; FLASH_TARGET: BG = $0F black, sprite pal 0 color 3 = $30 white
    beq @pal_zapper_target
    cmp #3          ; FLASH_SKY_WARN: normal pal except sky ($3F00) = $25 warm pink-red
    beq @pal_sky_warn
    jmp @check_normal_pal

@pal_all_black:
    bit PPUSTATUS
    lda #$3F
    sta PPUADDR
    lda #$00
    sta PPUADDR
    lda #$0F
    ldx #32
@pb_loop:
    sta PPUDATA
    dex
    bne @pb_loop
    jmp @do_vram_queue

@pal_zapper_target:
    bit PPUSTATUS
    lda #$3F
    sta PPUADDR
    lda #$00
    sta PPUADDR
    lda #$0F
    ldx #16
@pt_bg:
    sta PPUDATA
    dex
    bne @pt_bg
    ; Sprite palette 0..3: $0F, $0F, $0F, $30 (pure white on color 3!)
    ldx #4
@pt_sp:
    lda #$0F
    sta PPUDATA
    sta PPUDATA
    sta PPUDATA
    lda #$30
    sta PPUDATA
    dex
    bne @pt_sp
    jmp @do_vram_queue

@pal_sky_warn:
    bit PPUSTATUS
    lda #$3F
    sta PPUADDR
    lda #$00
    sta PPUADDR
    lda #$25        ; Pink/coral sky flash (like Duck Hunt FLY AWAY!)
    sta PPUDATA
    ldx #1
@pw_loop:
    lda _pal_buf, x
    sta PPUDATA
    inx
    cpx #32
    bne @pw_loop
    jmp @do_vram_queue

@check_normal_pal:
    lda _pal_dirty
    beq @do_vram_queue
    lda #0
    sta _pal_dirty
    bit PPUSTATUS
    lda #$3F
    sta PPUADDR
    lda #$00
    sta PPUADDR
    ldx #0
@pn_loop:
    lda _pal_buf, x
    sta PPUDATA
    inx
    cpx #32
    bne @pn_loop

    ; 3. VRAM Update Queue (for HUD bullets/hits/score/banners during gameplay)
    ; Format: [hi_addr, lo_addr, count, b0, b1, ..., b(count-1)] repeated until vram_buf_len
@do_vram_queue:
    lda _vram_buf_len
    beq @reset_scroll
    bit PPUSTATUS
    ldx #0
@vq_cmd:
    cpx _vram_buf_len
    bcs @vq_done
    lda _vram_buf, x
    sta PPUADDR
    inx
    lda _vram_buf, x
    sta PPUADDR
    inx
    lda _vram_buf, x
    tay
    inx
@vq_bytes:
    lda _vram_buf, x
    sta PPUDATA
    inx
    dey
    bne @vq_bytes
    jmp @vq_cmd
@vq_done:
    lda #0
    sta _vram_buf_len

@reset_scroll:
    bit PPUSTATUS
    lda #0
    sta PPUSCROLL
    sta PPUSCROLL
    lda #$88        ; NMI on, BG=$0000, Spr=$1000, NT=$2000
    sta PPUCTRL
    lda ppu_mask_sh
    sta PPUMASK

@skip_ppu:
    ; 4. Tick NES APU audio engine
    jsr _audio_tick

    ; 5. Increment frame counter (wakes up wait_vblank and Zapper pollers!)
    inc _nmi_count

    pla
    tay
    pla
    tax
    pla
    rti

irq:
    rti

; ----------------------------------------------------------------------------
; CNROM Bank Switching (Bus-conflict free! ROM byte matches bank value)
; void __fastcall__ cnrom_bank(unsigned char bank);
; ----------------------------------------------------------------------------
.segment "RODATA"
cnrom_table:
    .byte 0, 1, 2, 3

.segment "CODE"
_cnrom_bank:
    and #$03
    tax
    lda cnrom_table, x
    sta cnrom_table, x
    rts

; ----------------------------------------------------------------------------
; PPU On / Off / VBlank Wait
; ----------------------------------------------------------------------------
_ppu_off:
    lda #0
    sta ppu_mask_sh
    jsr _wait_vblank
    lda #0
    sta PPUMASK
    rts

_ppu_on:
    lda #1
    sta _pal_dirty
    lda #$1E        ; Show BG + Sprites, no left-8px clipping
    sta ppu_mask_sh
    jsr _wait_vblank
    rts

_wait_vblank:
    lda _nmi_count
@wv:
    cmp _nmi_count
    beq @wv
    rts

; ----------------------------------------------------------------------------
; RLE Nametable + Attribute Decompressor into $2000 (call while ppu_off)
; void __fastcall__ vram_unrle(const unsigned char *data);
; ----------------------------------------------------------------------------
_vram_unrle:
    sta ptr_lo
    stx ptr_hi
    bit PPUSTATUS
    lda #$20
    sta PPUADDR
    lda #$00
    sta PPUADDR
    ldy #0
@rle_loop:
    jsr @next_byte
    cmp #$FF
    beq @rle_run
    sta PPUDATA
    jmp @rle_loop
@rle_run:
    jsr @next_byte
    cmp #0
    beq @rle_done
    sta rle_cnt
    jsr @next_byte
    ldx rle_cnt
@rle_rep:
    sta PPUDATA
    dex
    bne @rle_rep
    jmp @rle_loop
@rle_done:
    rts

@next_byte:
    lda (ptr_lo), y
    inc ptr_lo
    bne @nb_ok
    inc ptr_hi
@nb_ok:
    rts

; ----------------------------------------------------------------------------
; Controller 1 Reader (Standard NES strobe, returns 8-bit mask in A)
; unsigned char __fastcall__ pad_read(void);
; ----------------------------------------------------------------------------
_pad_read:
    lda #1
    sta JOY1
    lda #0
    sta JOY1
    sta pad_tmp
    ldx #8
@pr_loop:
    lda JOY1
    lsr a
    rol pad_tmp
    dex
    bne @pr_loop
    lda pad_tmp
    ldx #0
    rts

; ----------------------------------------------------------------------------
; Hardware Vectors ($FFFA-$FFFF)
; ----------------------------------------------------------------------------
.segment "VECTORS"
    .word nmi
    .word reset
    .word irq

; ----------------------------------------------------------------------------
; 4 x 8KB CNROM CHR Banks (32KB total)
; ----------------------------------------------------------------------------
.segment "CHARS0"
    .incbin "chr0.bin"
.segment "CHARS1"
    .incbin "chr1.bin"
.segment "CHARS2"
    .incbin "chr2.bin"
.segment "CHARS3"
    .incbin "chr3.bin"
