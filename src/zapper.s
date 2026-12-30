; ============================================================================
; Mt. Hood 'Squatch Hunter — Real-Hardware NES Zapper Driver (Port 2: $4017)
;
; Port 2 ($4017):
;   Bit 4 ($10): Trigger switch (1 = pulled, 0 = released)
;   Bit 3 ($08): Light sensor   (0 = light detected, 1 = dark / no light)
;
; Real CRT hardware notes:
;   - Photodiode stays LOW (~20-30 scanlines) after beam passes bright phosphor.
;   - On the all-black anti-cheat frame, we wait ~55 scanlines (~6200 cycles)
;     past VBlank so residual glow from the previous frame's bottom scanlines
;     decays completely, THEN poll until next NMI to catch lamps/cheats.
;   - On white-hitbox target frames (preceded by an all-black frame!), there is
;     zero residual glow, so we poll $4017 bit 3 continuously across the ENTIRE
;     visible frame until _nmi_count increments.
; ============================================================================

.export _zapper_trigger_raw
.export _zapper_poll_black_frame
.export _zapper_poll_target_frame

.importzp _nmi_count

ZAPPER_PORT = $4017

.segment "ZEROPAGE"
zap_nmi_snap: .res 1
zap_seen:     .res 1

.segment "CODE"

; unsigned char __fastcall__ zapper_trigger_raw(void);
_zapper_trigger_raw:
    lda ZAPPER_PORT
    and #$10
    beq @not_pulled
    lda #1
    ldx #0
    rts
@not_pulled:
    lda #0
    ldx #0
    rts

; unsigned char __fastcall__ zapper_poll_black_frame(void);
; Call immediately after wait_vblank() once FLASH_BLACK palette is active!
_zapper_poll_black_frame:
    lda _nmi_count
    sta zap_nmi_snap
    lda #0
    sta zap_seen

    ; Wait ~6400 CPU cycles (~56 scanlines) for any CRT phosphor afterglow
    ; from the bottom of the previous normal frame to fully decay.
    ldy #5
@delay_outer:
    ldx #0
@delay_inner:
    dex
    bne @delay_inner
    dey
    bne @delay_outer

    ; Now poll $4017 bit 3 until next NMI fires.
    ; If bit 3 == 0 (light detected) on an all-black screen -> pointing at lamp!
@black_poll:
    lda ZAPPER_PORT
    and #$08
    bne @black_dark
    lda #1
    sta zap_seen
@black_dark:
    lda _nmi_count
    cmp zap_nmi_snap
    beq @black_poll

    lda zap_seen
    ldx #0
    rts

; unsigned char __fastcall__ zapper_poll_target_frame(void);
; Call immediately after wait_vblank() once FLASH_TARGET (white hitbox) is active!
_zapper_poll_target_frame:
    lda _nmi_count
    sta zap_nmi_snap
    lda #0
    sta zap_seen

    ; Poll continuously across the ENTIRE visible CRT scan (lines 0..239)
    ; until the next NMI fires! Works on real NES + CRT + Zapper AND FCEUX/Mesen.
@tgt_poll:
    lda ZAPPER_PORT
    and #$08
    bne @tgt_dark
    lda #1
    sta zap_seen
@tgt_dark:
    lda _nmi_count
    cmp zap_nmi_snap
    beq @tgt_poll

    lda zap_seen
    ldx #0
    rts
