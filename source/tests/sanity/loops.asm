;
;       8502 programs for the speed test. Each starts at a multiple of $400 from $2000, and never ends.
;
        * = $2000
ordinary:                                       ; (zp),Y, calls, adding, branches
        lda #$00
        sta $20
        sta $22
        lda #$40
        sta $21
        lda #$50
        sta $23
-       ldy #0
_l1     lda ($20),y
        clc
        adc $24
        sta ($22),y
        sta $24
        jsr add
        iny
        bne _l1
        lda $21
        eor #1
        sta $21
        jmp -
add:    ldx $25
        inx
        stx $25
        cpx #$80
        bcc +
        inc $26
+       rts

        .align $400
banks:  sei                                     ; Changing the MMU's configuration
-       ldx #$3F
        stx $FF00
        lda $4000,y
        ldx #$7F
        stx $FF00
        adc $5000,y
        ldx #$3F
        stx $FF00
        sta $6000,y
        iny
        jmp -

        .align $400
rom:    lda #$3D
        sta $FF00                    ; 16K of ROM with no loops ($4000), that jumps to itself
        jmp $4000

        .align $400
moved:  sei                                     ; Page 0 moved to $3000, as fast C128 programs do
        lda #$3E
        sta $FF00
        lda #0
        sta $D508
        lda #$30
        sta $D507
        lda #$3F
        sta $FF00
-       lda $40
        adc $41
        sta $42
        inc $43
        ldx $43
        lda $44,x
        sta $45
        jmp -
