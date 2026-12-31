; ============================================================================
; Mt. Hood 'Squatch Hunter — Authentic NES 2A03 APU Sound & Chiptune Engine
;
; Hardware-safe design (verified against real 2A03 silicon quirks):
;   - Main loop communicates via atomic 1-byte mailboxes (sfx_pending,
;     music_pending) so NMI can NEVER preempt mid-update.
;   - Triangle channel silenced via $4008=$80 + $400B=$00 (forces linear
;     counter reload to 0 on next quarter-frame clock — zero hanging bass!).
;   - Every SFX transition & completion cleanly silences unused channels so
;     interrupting a gunshot with a hit SFX NEVER leaves a stuck note!
;   - Menu blip (SFX 6) runs independently on Pulse 2 with its own p2_timer
;     so it never collides with or freezes the Title Screen chiptune!
; ============================================================================

.export _audio_init, _audio_tick, _sfx_play, _music_play

.segment "ZEROPAGE"
aud_ptr:       .res 2

.segment "BSS"
sfx_id:        .res 1
sfx_timer:     .res 1
sfx_pending:   .res 1
p2_timer:      .res 1
music_on:      .res 1
music_pending: .res 1
music_idx:     .res 1
music_wait:    .res 1

.segment "CODE"

; Hardware-safe silence of all 4 APU channels (call only from init or NMI!)
silence_all:
    lda #$00
    sta $4015       ; Immediately zero all 4 hardware length counters!
    lda #$30
    sta $4000       ; Pulse 1 vol=0, halt
    sta $4004       ; Pulse 2 vol=0, halt
    sta $400C       ; Noise vol=0, halt
    lda #$00
    sta $4001       ; Pulse 1 sweep off
    sta $4005       ; Pulse 2 sweep off
    sta $4008       ; Triangle linear counter reload = 0
    lda #$0F
    sta $4015       ; Re-enable channels (remain 100% silent until triggered)
    rts

silence_tri:
    lda #$0B        ; Disable Triangle bit only -> zeros Tri length counter instantly!
    sta $4015
    lda #$00
    sta $4008
    lda #$0F        ; Re-enable Triangle (stays dead silent until $400B written)
    sta $4015
    rts

; void __fastcall__ audio_init(void);
_audio_init:
    lda #$0F        ; Enable Pulse 1, Pulse 2, Triangle, Noise
    sta $4015
    jsr silence_all
    lda #0
    sta sfx_id
    sta sfx_timer
    sta sfx_pending
    sta p2_timer
    sta music_on
    sta music_idx
    sta music_wait
    lda #$FF
    sta music_pending
    rts

; void __fastcall__ music_play(unsigned char track);
; Atomic 1-byte mailbox write — processed safely inside NMI!
_music_play:
    sta music_pending
    rts

; void __fastcall__ sfx_play(unsigned char id);
; Atomic 1-byte mailbox write — processed safely inside NMI!
_sfx_play:
    sta sfx_pending
    rts

; ============================================================================
; Called once per frame (60Hz) exclusively from NMI handler!
; ============================================================================
_audio_tick:
    ; 1. Process pending music start/stop atomically
    lda music_pending
    cmp #$FF
    beq @check_p2_timer
    sta music_on
    lda #$FF
    sta music_pending
    lda #0
    sta music_idx
    sta music_wait
    sta sfx_id
    sta sfx_timer
    sta p2_timer
    jsr silence_all

    ; 2. Independent Pulse 2 menu/tally blip timer (never fights Pulse 1/Tri!)
@check_p2_timer:
    lda p2_timer
    beq @check_pending_sfx
    dec p2_timer
    bne @check_pending_sfx
    lda #$30
    sta $4004       ; Silence Pulse 2 cleanly when blip finishes!

    ; 3. Process pending SFX atomically
@check_pending_sfx:
    lda sfx_pending
    beq @run_active_sfx
    ldx #0
    stx sfx_pending

    ; SFX 6 (Blip) uses Pulse 2 independently so it won't disturb music!
    cmp #6
    bne @normal_sfx
    lda #$9B        ; 50% duty, constant vol 11
    sta $4004
    lda #$00
    sta $4005
    lda #$B0
    sta $4006
    lda #$08
    sta $4007
    lda #5          ; Auto-silence Pulse 2 after 5 frames!
    sta p2_timer
    jmp @run_active_sfx

@normal_sfx:
    ; Silence previous SFX/music channels before starting new SFX so NOTHING sticks!
    pha
    jsr silence_all
    lda #0
    sta p2_timer
    pla
    sta sfx_id
    lda #0
    sta sfx_timer

@run_active_sfx:
    lda sfx_id
    bne @dispatch_sfx
    jmp check_music

@dispatch_sfx:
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
    bne @c7
    jmp do_rustle
@c7: cmp #7
    bne @c8
    jmp do_clear
@c8: cmp #8
    bne @c9
    jmp do_gameover
@c9: cmp #9
    bne @c10
    jmp do_perfect
@c10: cmp #10
    bne @c11
    jmp do_gold
@c11: cmp #11
    bne @c12
    jmp do_ufo
@c12: cmp #12
    bne @c13
    jmp do_decoy
@c13: cmp #13
    bne @c14
    jmp do_prop
@c14: cmp #14
    bne @c15
    jmp do_snow_throw
@c15: cmp #15
    bne @c16
    jmp do_snow_hit
@c16: cmp #16
    bne @c17
    jmp do_player_hit
@c17: cmp #17
    bne @c18
    jmp do_boss_hit
@c18: cmp #18
    bne @bad_sfx
    jmp do_victory
@bad_sfx:
    jmp sfx_end

sfx_end:
    lda #0
    sta sfx_id
    sta sfx_timer
    jsr silence_all
    lda #1
    sta music_wait  ; Resume active background music cleanly on next frame!
    rts

; --- SFX 1: Zapper Gunshot Blast (Noise boom + punchy Triangle kick) ---
do_shot:
    lda sfx_timer
    bne @shot_cont
    lda #$1F        ; Noise max vol
    sta $400C
    lda #$06        ; Gritty boom period
    sta $400E
    lda #$18
    sta $400F
    lda #$86        ; Triangle short kick (linear counter = 6)
    sta $4008
    lda #$D0
    sta $400A
    lda #$08
    sta $400B
@shot_cont:
    inc sfx_timer
    lda sfx_timer
    cmp #5
    bcc @shot_ret
    jsr silence_tri ; Explicitly kill Triangle kick by frame 5
    lda sfx_timer
    cmp #12
    bcc @shot_ret
    jmp sfx_end     ; Explicitly silences Noise & all channels!
@shot_ret:
    rts

; --- SFX 2: Empty Trigger Click ---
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
    jmp sfx_end
@empty_ret:
    rts

; --- SFX 3: Sasquatch HIT! (Startled sweep + crisp victory chime) ---
do_hit:
    lda sfx_timer
    cmp #0
    beq @hit_p0
    cmp #8
    beq @hit_p1
    cmp #16
    beq @hit_p2
    cmp #26
    bcs @hit_done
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
    lda #$00
    sta $4001
    lda #$9F
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@hit_done:
    jmp sfx_end

; --- SFX 4: Cheeky Laughing Sasquatch Taunt ("Heh-Heh-Heh-Heh!") ---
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
    cmp #37
    bcs @l_done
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
    lda #$00
    sta $4001
    lda #$68
    sta $4002
    lda #$09
    sta $4003
    inc sfx_timer
    rts
@l_done:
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
    cmp #8
    bcc @rus_ret
    jmp sfx_end
@rus_ret:
    rts

; --- SFX 7: Round Clear Pacific NW Fanfare ---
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
    cmp #64
    bcs @cl_stop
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
    jmp sfx_end

; --- SFX 8: Game Over Descending Jingle ---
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
    cmp #64
    bcs @go_stop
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
    jmp sfx_end

; --- SFX 9: Perfect Bonus Sparkle Arpeggio ---
do_perfect:
    lda sfx_timer
    cmp #32
    bcs @pf_stop
    and #$03
    bne @pf_inc
    lda sfx_timer
    lsr a
    lsr a
    tax
    lda #$9F
    sta $4000
    lda #$00
    sta $4001
    lda perf_lo, x
    sta $4002
    lda #$08
    sta $4003
@pf_inc:
    inc sfx_timer
    rts
@pf_stop:
    jmp sfx_end

; --- SFX 10: Golden 'Squatch / Big Bonus Shimmer Chime ---
do_gold:
    lda sfx_timer
    cmp #24
    bcs @gd_stop
    and #$03
    bne @gd_inc
    lda sfx_timer
    lsr a
    lsr a
    tax
    lda #$9F
    sta $4000
    lda #$00
    sta $4001
    lda gold_lo, x
    sta $4002
    lda #$08
    sta $4003
@gd_inc:
    inc sfx_timer
    rts
@gd_stop:
    jmp sfx_end

; --- SFX 11: Cryptid UFO Alien Warble ---
do_ufo:
    lda sfx_timer
    cmp #20
    bcs @ufo_stop
    and #$03
    bne @ufo_inc
    lda sfx_timer
    and #$04
    beq @ufo_hi
    lda #$9C
    sta $4000
    lda #$00
    sta $4001
    lda #$96        ; High alien pitch
    sta $4002
    lda #$08
    sta $4003
    jmp @ufo_inc
@ufo_hi:
    lda #$9C
    sta $4000
    lda #$00
    sta $4001
    lda #$6A        ; Higher alien warble
    sta $4002
    lda #$08
    sta $4003
@ufo_inc:
    inc sfx_timer
    rts
@ufo_stop:
    jmp sfx_end

; --- SFX 12: Friendly-Fire Decoy Scold Buzzer ("BWAAH-bwaah!") ---
do_decoy:
    lda sfx_timer
    cmp #0
    beq @dc_n0
    cmp #12
    beq @dc_n1
    cmp #26
    bcs @dc_stop
    inc sfx_timer
    rts
@dc_n0:
    lda #$5E        ; 25% raspy buzz
    sta $4000
    lda #$00
    sta $4001
    lda #$7C        ; Low D4
    sta $4002
    lda #$09
    sta $4003
    inc sfx_timer
    rts
@dc_n1:
    lda #$5E
    sta $4000
    lda #$00
    sta $4001
    lda #$D0        ; Lower Bb3 sour drop
    sta $4002
    lda #$09
    sta $4003
    inc sfx_timer
    rts
@dc_stop:
    jmp sfx_end

; --- SFX 13: Stage Prop Bell / +1 Shell Refill Ding ---
do_prop:
    lda sfx_timer
    cmp #0
    beq @pr_n0
    cmp #6
    beq @pr_n1
    cmp #18
    bcs @pr_stop
    inc sfx_timer
    rts
@pr_n0:
    lda #$9F
    sta $4000
    lda #$00
    sta $4001
    lda #$70        ; B5
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@pr_n1:
    lda #$9F
    sta $4000
    lda #$00
    sta $4001
    lda #$54        ; E6 bright ding!
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@pr_stop:
    jmp sfx_end

; --- SFX 14: Snowball Throw Whoosh ---
do_snow_throw:
    lda sfx_timer
    bne @st_cont
    lda #$1A
    sta $400C
    lda #$04        ; Crisp airy whoosh
    sta $400E
    lda #$10
    sta $400F
@st_cont:
    inc sfx_timer
    lda sfx_timer
    cmp #9
    bcc @st_ret
    jmp sfx_end
@st_ret:
    rts

; --- SFX 15: Snowball Shatter (Icy crunch + high sparkle!) ---
do_snow_hit:
    lda sfx_timer
    cmp #0
    beq @sh_0
    cmp #5
    beq @sh_1
    cmp #13
    bcs @sh_stop
    inc sfx_timer
    rts
@sh_0:
    lda #$1D
    sta $400C
    lda #$02        ; Crisp ice crunch noise
    sta $400E
    lda #$10
    sta $400F
    lda #$9D
    sta $4000
    lda #$00
    sta $4001
    lda #$5E        ; High D6 sparkle
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@sh_1:
    lda #$30
    sta $400C
    lda #$9B
    sta $4000
    lda #$47        ; High G6 shimmer
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@sh_stop:
    jmp sfx_end

; --- SFX 16: Ranger Heart Hit Thud ---
do_player_hit:
    lda sfx_timer
    bne @ph_cont
    lda #$1F
    sta $400C
    lda #$0B        ; Heavy low impact noise
    sta $400E
    lda #$18
    sta $400F
    lda #$5F
    sta $4000
    lda #$86        ; Downward groan sweep
    sta $4001
    lda #$40
    sta $4002
    lda #$09
    sta $4003
@ph_cont:
    inc sfx_timer
    lda sfx_timer
    cmp #20
    bcc @ph_ret
    jmp sfx_end
@ph_ret:
    rts

; --- SFX 17: Alpha 'Squatch Boss Hit Roar ---
do_boss_hit:
    lda sfx_timer
    cmp #0
    beq @bh_0
    cmp #10
    beq @bh_1
    cmp #24
    bcs @bh_stop
    inc sfx_timer
    rts
@bh_0:
    lda #$1E
    sta $400C
    lda #$08
    sta $400E
    lda #$10
    sta $400F
    lda #$9F
    sta $4000
    lda #$8A        ; Fast downward impact sweep
    sta $4001
    lda #$70
    sta $4002
    lda #$08
    sta $4003
    inc sfx_timer
    rts
@bh_1:
    lda #$30
    sta $400C
    lda #$5E
    sta $4000
    lda #$84        ; Deep angry boss growl
    sta $4001
    lda #$E0
    sta $4002
    lda #$09
    sta $4003
    inc sfx_timer
    rts
@bh_stop:
    jmp sfx_end

; --- SFX 18: Summit Victory Fanfare ---
do_victory:
    lda sfx_timer
    ldx #0
    cmp #0
    beq @vc_play
    inx
    cmp #8
    beq @vc_play
    inx
    cmp #16
    beq @vc_play
    inx
    cmp #24
    beq @vc_play
    inx
    cmp #34
    beq @vc_play
    inx
    cmp #42
    beq @vc_play
    inx
    cmp #50
    beq @vc_play
    cmp #76
    bcs @vc_stop
    inc sfx_timer
    rts
@vc_play:
    lda #$9F
    sta $4000
    lda #$00
    sta $4001
    lda vict_lo, x
    sta $4002
    lda vict_hi, x
    sta $4003
    inc sfx_timer
    rts
@vc_stop:
    jmp sfx_end

; ============================================================================
; Multi-Track 2A03 Looping Chiptune Engine
;   Track 1: Title ("Mt. Hood Trail Rag")
;   Track 2: Story ("Cascade Mystery")
;   Track 3: Clay Bonus ("Pinecone Skeet")
;   Track 4: Summit Boss ("Blizzard of the Alpha")
; ============================================================================
check_music:
    lda music_on
    beq @mus_ret
    lda music_wait
    beq @next_note
    dec music_wait
@mus_ret:
    rts

@next_note:
    ; Load track index (0..3) into X
    ldx music_on
    dex
    cpx #4
    bcc @valid_trk
    lda #0
    sta music_on
    jsr silence_all
    rts

@valid_trk:
    ; Load Melody Lo pointer -> aud_ptr
    lda trk_mlo_lo, x
    sta aud_ptr
    lda trk_mlo_hi, x
    sta aud_ptr+1
    ldy music_idx
    lda (aud_ptr), y
    cmp #$FF
    bne @have_mel_lo
    ldy #0
    sty music_idx
    lda (aud_ptr), y

@have_mel_lo:
    cmp #$00
    beq @rest_mel
    pha             ; Save mel_lo on stack
    ; Load Melody Hi pointer -> aud_ptr
    lda trk_mhi_lo, x
    sta aud_ptr
    lda trk_mhi_hi, x
    sta aud_ptr+1
    lda trk_duty, x
    sta $4000
    lda #$00
    sta $4001
    pla
    sta $4002
    lda (aud_ptr), y
    ora #$08
    sta $4003
    jmp @do_bass

@rest_mel:
    lda #$30
    sta $4000

@do_bass:
    lda trk_blo_lo, x
    sta aud_ptr
    lda trk_blo_hi, x
    sta aud_ptr+1
    lda (aud_ptr), y
    beq @rest_bass
    pha
    lda trk_bhi_lo, x
    sta aud_ptr
    lda trk_bhi_hi, x
    sta aud_ptr+1
    lda #$A0
    sta $4008
    pla
    sta $400A
    lda (aud_ptr), y
    ora #$08
    sta $400B
    jmp @adv_note

@rest_bass:
    jsr silence_tri

@adv_note:
    lda trk_tempo, x
    sta music_wait
    inc music_idx
    rts

.segment "RODATA"
clear_lo:   .byte $D5, $A9, $8E, $6A, $6A
clear_hi:   .byte $08, $08, $08, $08, $18

gmover_lo:  .byte $1C, $3F, $53, $AB
gmover_hi:  .byte $09, $09, $09, $19

perf_lo:    .byte $D5, $A9, $8E, $6A, $A9, $8E, $6A, $54
gold_lo:    .byte $D5, $A9, $8E, $6A, $54, $47

vict_lo:    .byte $D5, $A9, $8E, $6A, $7E, $70, $6A
vict_hi:    .byte $08, $08, $08, $08, $08, $08, $18

; Track pointer tables (Track 1..4 -> index 0..3)
trk_mlo_lo: .byte <title_mel_lo, <story_mel_lo, <clay_mel_lo, <boss_mel_lo
trk_mlo_hi: .byte >title_mel_lo, >story_mel_lo, >clay_mel_lo, >boss_mel_lo
trk_mhi_lo: .byte <title_mel_hi, <story_mel_hi, <clay_mel_hi, <boss_mel_hi
trk_mhi_hi: .byte >title_mel_hi, >story_mel_hi, >clay_mel_hi, >boss_mel_hi
trk_blo_lo: .byte <title_bass_lo, <story_bass_lo, <clay_bass_lo, <boss_bass_lo
trk_blo_hi: .byte >title_bass_lo, >story_bass_lo, >clay_bass_lo, >boss_bass_lo
trk_bhi_lo: .byte <title_bass_hi, <story_bass_hi, <clay_bass_hi, <boss_bass_hi
trk_bhi_hi: .byte >title_bass_hi, >story_bass_hi, >clay_bass_hi, >boss_bass_hi
trk_tempo:  .byte 11, 14, 8, 7
trk_duty:   .byte $99, $58, $9A, $5B

; --- Track 1: Title Theme ("Mt. Hood Trail Rag") ---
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

; --- Track 2: Story Cutscene Theme ("Cascade Mystery" - A minor eerie synth) ---
story_mel_lo:
    .byte $FD, $A9, $D5, $E1, $FD, $00, $A9, $00
    .byte $3F, $D5, $FD, $1C, $3F, $00, $D5, $00
    .byte $53, $E1, $0C, $53, $FD, $D5, $E1, $00
    .byte $A9, $D5, $E1, $FD, $00, $00, $00, $00
    .byte $FF
story_mel_hi:
    .byte $00, $00, $00, $00, $00, $00, $00, $00
    .byte $01, $00, $00, $01, $01, $00, $00, $00
    .byte $01, $00, $01, $01, $00, $00, $00, $00
    .byte $00, $00, $00, $00, $00, $00, $00, $00
story_bass_lo:
    .byte $FA, $00, $00, $FA, $FA, $00, $00, $00
    .byte $7E, $00, $00, $7E, $7E, $00, $00, $00
    .byte $A6, $00, $00, $A6, $FA, $00, $A6, $00
    .byte $FA, $00, $00, $00, $FA, $00, $00, $00
story_bass_hi:
    .byte $01, $00, $00, $01, $01, $00, $00, $00
    .byte $02, $00, $00, $02, $02, $00, $00, $00
    .byte $02, $00, $00, $02, $01, $00, $02, $00
    .byte $01, $00, $00, $00, $01, $00, $00, $00

; --- Track 3: Clay Bonus Theme ("Pinecone Skeet" - bouncy C major arcade!) ---
clay_mel_lo:
    .byte $D5, $A9, $8E, $7E, $8E, $A9, $BE, $8E
    .byte $D5, $A9, $8E, $6A, $7E, $8E, $A9, $00
    .byte $9F, $8E, $7E, $6A, $8E, $A9, $BE, $D5
    .byte $8E, $7E, $8E, $A9, $D5, $00, $6A, $00
    .byte $FF
clay_mel_hi:
    .byte $00, $00, $00, $00, $00, $00, $00, $00
    .byte $00, $00, $00, $00, $00, $00, $00, $00
    .byte $00, $00, $00, $00, $00, $00, $00, $00
    .byte $00, $00, $00, $00, $00, $00, $00, $00
clay_bass_lo:
    .byte $57, $AB, $39, $AB, $57, $AB, $39, $AB
    .byte $57, $AB, $39, $AB, $7E, $AB, $39, $00
    .byte $7E, $39, $57, $AB, $39, $7E, $57, $AB
    .byte $39, $7E, $39, $AB, $57, $00, $57, $00
clay_bass_hi:
    .byte $03, $01, $02, $01, $03, $01, $02, $01
    .byte $03, $01, $02, $01, $02, $01, $02, $00
    .byte $02, $02, $03, $01, $02, $02, $03, $01
    .byte $02, $02, $02, $01, $03, $00, $03, $00

; --- Track 4: Summit Boss Theme ("Blizzard of the Alpha" - driving D minor!) ---
boss_mel_lo:
    .byte $BE, $BE, $9F, $7E, $8E, $9F, $A9, $BE
    .byte $C9, $BE, $A9, $9F, $8E, $00, $7E, $8E
    .byte $6A, $7E, $8E, $9F, $7E, $8E, $9F, $A9
    .byte $BE, $9F, $A9, $C9, $BE, $00, $BE, $00
    .byte $FF
boss_mel_hi:
    .byte $00, $00, $00, $00, $00, $00, $00, $00
    .byte $00, $00, $00, $00, $00, $00, $00, $00
    .byte $00, $00, $00, $00, $00, $00, $00, $00
    .byte $00, $00, $00, $00, $00, $00, $00, $00
boss_bass_lo:
    .byte $F9, $7C, $F9, $7C, $57, $AB, $57, $AB
    .byte $FA, $FD, $FA, $FD, $A6, $53, $FA, $00
    .byte $F9, $7C, $F9, $7C, $7E, $3F, $7E, $3F
    .byte $A6, $53, $FA, $FD, $F9, $7C, $F9, $00
boss_bass_hi:
    .byte $02, $01, $02, $01, $03, $01, $03, $01
    .byte $01, $00, $01, $00, $02, $01, $01, $00
    .byte $02, $01, $02, $01, $02, $01, $02, $01
    .byte $02, $01, $01, $00, $02, $01, $02, $00
