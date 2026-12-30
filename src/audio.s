; ============================================================================
; Mt. Hood 'Squatch Hunter — Authentic NES 2A03 APU Sound & Chiptune Engine
; ============================================================================

.export _audio_init, _audio_tick, _sfx_play, _music_play

.segment "BSS"
sfx_id:       .res 1
sfx_timer:    .res 1
music_on:     .res 1
music_idx:    .res 1
music_wait:   .res 1

.segment "CODE"

_audio_init:
    lda #$0F
    sta $4015
    lda #$30
    sta $4000
    sta $4004
    sta $400C
    lda #$00
    sta $4008
    sta sfx_id
    sta sfx_timer
    sta music_on
    sta music_idx
    sta music_wait
    rts

_music_play:
    sta music_on
    lda #0
    sta music_idx
    sta music_wait
    lda music_on
    bne @mp_done
    lda #$30
    sta $4000
    sta $4004
    lda #$00
    sta $4008
@mp_done:
    rts

_sfx_play:
    sta sfx_id
    lda #0
    sta sfx_timer
    rts

_audio_tick:
    lda sfx_id
    bne @dispatch_sfx
    jmp check_music

@dispatch_sfx:
    cmp #10
    bcc @sfx_ok
    jmp sfx_end
@sfx_ok:
    ; Indirect jump via RTS trick (or simple cmp + jmp)
    cmp #1
    bne @c2
    jmp do_shot
@c2: cmp #2
    bne @c3
    jmp do_empty
@c3: cmp #3
    bne @c4
    jmp do_hit
@c4: cmp #4
    bne @c5
    jmp do_laugh
@c5: cmp #5
    bne @c6
    jmp do_rustle
@c6: cmp #6
    bne @c7
    jmp do_blip
@c7: cmp #7
    bne @c8
    jmp do_clear
@c8: cmp #8
    bne @c9
    jmp do_gameover
@c9:
    jmp do_perfect

sfx_end:
    lda #0
    sta sfx_id
    sta sfx_timer
    rts

; --- SFX 1: Zapper Gunshot Blast ---
do_shot:
    lda sfx_timer
    bne @shot_cont
    lda #$1F
    sta $400C
    lda #$06
    sta $400E
    lda #$18
    sta $400F
    lda #$8F
    sta $4008
    lda #$D0
    sta $400A
    lda #$08
    sta $400B
@shot_cont:
    inc sfx_timer
    lda sfx_timer
    cmp #6
    bne @shot_chk
    lda #$00
    sta $4008
@shot_chk:
    cmp #14
    bcc @shot_ret
    lda #$30
    sta $400C
    jmp sfx_end
@shot_ret:
    rts

; --- SFX 2: Empty Click ---
do_empty:
    lda sfx_timer
    bne @empty_cont
    lda #$18
    sta $400C
    lda #$01
    sta $400E
    lda #$08
    sta $400F
@empty_cont:
    inc sfx_timer
    lda sfx_timer
    cmp #5
    bcc @empty_ret
    lda #$30
    sta $400C
    jmp sfx_end
@empty_ret:
    rts

; --- SFX 3: Sasquatch HIT! ---
do_hit:
    lda sfx_timer
    cmp #0
    beq @hit_p0
    cmp #8
    beq @hit_p1
    cmp #16
    beq @hit_p2
    cmp #28
    beq @hit_done
    inc sfx_timer
    rts
@hit_p0:
    lda #$9F
    sta $4000
    lda #$8C
    sta $4001
    lda #$90
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@hit_p1:
    lda #$9D
    sta $4000
    lda #$00
    sta $4001
    lda #$D5
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@hit_p2:
    lda #$9D
    sta $4000
    lda #$9F
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@hit_done:
    lda #$30
    sta $4000
    jmp sfx_end

; --- SFX 4: Cheeky Laughing Sasquatch Taunt ---
do_laugh:
    lda sfx_timer
    cmp #0
    beq @l_a
    cmp #6
    beq @l_b
    cmp #12
    beq @l_a
    cmp #18
    beq @l_b
    cmp #24
    beq @l_a
    cmp #30
    beq @l_b
    cmp #38
    beq @l_done
    inc sfx_timer
    rts
@l_a:
    lda #$5C
    sta $4000
    lda #$00
    sta $4001
    lda #$1C
    sta $4002
    lda #$09
    sta $4003
    inc sfx_timer
    rts
@l_b:
    lda #$5A
    sta $4000
    lda #$68
    sta $4002
    lda #$09
    sta $4003
    inc sfx_timer
    rts
@l_done:
    lda #$30
    sta $4000
    jmp sfx_end

; --- SFX 5: Bush Rustle ---
do_rustle:
    lda sfx_timer
    bne @rus_cont
    lda #$16
    sta $400C
    lda #$0A
    sta $400E
    lda #$10
    sta $400F
@rus_cont:
    inc sfx_timer
    lda sfx_timer
    cmp #9
    bcc @rus_ret
    lda #$30
    sta $400C
    jmp sfx_end
@rus_ret:
    rts

; --- SFX 6: Menu / Tally Blip ---
do_blip:
    lda sfx_timer
    bne @blip_cont
    lda #$9B
    sta $4004
    lda #$00
    sta $4005
    lda #$B0
    sta $4006
    lda #$08
    sta $4007
@blip_cont:
    inc sfx_timer
    lda sfx_timer
    cmp #5
    bcc @blip_ret
    lda #$30
    sta $4004
    jmp sfx_end
@blip_ret:
    rts

; --- SFX 7: Round Clear Fanfare ---
do_clear:
    lda sfx_timer
    ldx #0
    cmp #0
    beq @cl_play
    inx
    cmp #10
    beq @cl_play
    inx
    cmp #20
    beq @cl_play
    inx
    cmp #30
    beq @cl_play
    inx
    cmp #44
    beq @cl_play
    cmp #68
    beq @cl_stop
    inc sfx_timer
    rts
@cl_play:
    lda #$9E
    sta $4000
    lda #$00
    sta $4001
    lda clear_lo, x
    sta $4002
    lda clear_hi, x
    sta $4003
    inc sfx_timer
    rts
@cl_stop:
    lda #$30
    sta $4000
    jmp sfx_end

; --- SFX 8: Game Over Jingle ---
do_gameover:
    lda sfx_timer
    ldx #0
    cmp #0
    beq @go_play
    inx
    cmp #14
    beq @go_play
    inx
    cmp #28
    beq @go_play
    inx
    cmp #42
    beq @go_play
    cmp #68
    beq @go_stop
    inc sfx_timer
    rts
@go_play:
    lda #$5D
    sta $4000
    lda #$00
    sta $4001
    lda gmover_lo, x
    sta $4002
    lda gmover_hi, x
    sta $4003
    inc sfx_timer
    rts
@go_stop:
    lda #$30
    sta $4000
    jmp sfx_end

; --- SFX 9: Perfect Bonus Arpeggio ---
do_perfect:
    lda sfx_timer
    and #$03
    bne @pf_chk
    lda sfx_timer
    lsr a
    lsr a
    cmp #8
    bcs @pf_stop
    tax
    lda #$9F
    sta $4000
    lda #$00
    sta $4001
    lda perf_lo, x
    sta $4002
    lda #$08
    sta $4003
@pf_chk:
    inc sfx_timer
    lda sfx_timer
    cmp #36
    bcc @pf_ret
@pf_stop:
    lda #$30
    sta $4000
    jmp sfx_end
@pf_ret:
    rts

; --- Title Screen Looping Chiptune ("Mt. Hood Trail Rag") ---
check_music:
    lda music_on
    beq @mus_ret
    lda music_wait
    beq @next_note
    dec music_wait
@mus_ret:
    rts
@next_note:
    ldx music_idx
    lda title_mel_lo, x
    cmp #$FF
    bne @play_note
    ldx #0
    stx music_idx
    lda title_mel_lo, x
@play_note:
    cmp #$00
    beq @rest_mel
    lda #$99
    sta $4000
    lda #$00
    sta $4001
    lda title_mel_lo, x
    sta $4002
    lda title_mel_hi, x
    ora #$08
    sta $4003
    jmp @do_bass
@rest_mel:
    lda #$30
    sta $4000
@do_bass:
    lda title_bass_lo, x
    beq @rest_bass
    lda #$A0
    sta $4008
    lda title_bass_lo, x
    sta $400A
    lda title_bass_hi, x
    ora #$08
    sta $400B
    jmp @adv_note
@rest_bass:
    lda #$00
    sta $4008
@adv_note:
    lda #11
    sta music_wait
    inc music_idx
    rts

.segment "RODATA"
clear_lo:   .byte $D5, $A9, $8E, $6A, $6A
clear_hi:   .byte $08, $08, $08, $08, $18

gmover_lo:  .byte $1C, $3F, $53, $AB
gmover_hi:  .byte $09, $09, $09, $19

perf_lo:    .byte $D5, $A9, $8E, $6A, $A9, $8E, $6A, $54

title_mel_lo:
    .byte $53, $1C, $FD, $D5, $BE, $D5, $FD, $1C
    .byte $53, $1C, $FD, $00, $1C, $FD, $D5, $00
    .byte $A9, $8E, $A9, $D5, $BE, $D5, $FD, $1C
    .byte $FD, $D5, $BE, $1C, $D5, $00, $00, $00
    .byte $FF
title_mel_hi:
    .byte $01, $01, $00, $00, $00, $00, $00, $01
    .byte $01, $01, $00, $00, $01, $00, $00, $00
    .byte $00, $00, $00, $00, $00, $00, $00, $01
    .byte $00, $00, $00, $01, $00, $00, $00, $00

title_bass_lo:
    .byte $57, $00, $39, $00, $57, $00, $39, $00
    .byte $FA, $00, $57, $00, $39, $00, $F9, $00
    .byte $57, $00, $39, $00, $FA, $00, $57, $00
    .byte $39, $00, $F9, $00, $57, $00, $57, $00
title_bass_hi:
    .byte $03, $00, $02, $00, $03, $00, $02, $00
    .byte $01, $00, $03, $00, $02, $00, $02, $00
    .byte $03, $00, $02, $00, $01, $00, $03, $00
    .byte $02, $00, $02, $00, $03, $00, $03, $00
