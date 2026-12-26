; An external function ROM, of 32K : id 2, so BASIC starts and then calls it.
        *=$8000
        .logical $8000
        jmp cold
        jmp cold
        .byte 2,$43,$42,$4d
        .fill 6,0
        .byte $a8
cold    lda $ff00
        pha
        lda #$0a
        sta $ff00
        ldx #0
-       lda text,x
        beq +
        jsr $ffd2
        inx
        bne -
+       pla
        jsr hex
        lda $8010
        jsr hex
        lda $c012
        jsr hex
        lda $0ac1
        jsr hex
        lda $0ac2
        jsr hex
        lda $0ac3
        jsr hex
        lda $0ac4
        jsr hex
        rts
hex     pha
        lsr
        lsr
        lsr
        lsr
        jsr dig
        pla
        and #15
dig     cmp #10
        bcc +
        adc #6
+       adc #48
        jmp $ffd2
text    .byte 13
        .text "FUNCTION ROM "
        .byte 0
        .here
        .fill $4000-(*-$8000),$ff
        .logical $c000
        jmp hcold
        jmp hcold
        .byte 3,$43,$42,$4d
        .fill 8,0
        .byte $c7
hcold   rts
        .fill $ff05-*,$ff
        .here
        .fill $10000-*,$ff
