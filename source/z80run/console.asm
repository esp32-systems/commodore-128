; *******************************************************************************************
;
;       Name :      console.asm
;       Purpose :   Enough of CP/M's console for a program run by -z80 <file>, on the 8568.
;       Date :      24th December 2026
;       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
;
; *******************************************************************************************
;
;       Functions 0 (stop), 2 (a character) and 9 (up to a $). The rest return 0. The KERNAL has already set
;       the 8568 up : 80 x 25 characters from 0, and their colours from $800.
;
;       make.sh assembles it, and makes z80_console.c.
;

        cpu     z80
        org     0F000h

        jp      0100h                   ; (Where to start)
bdos:   push    hl
        push    de
        push    bc
        ld      a,c
        or      a
        jr      z,stop
        cp      2
        jr      nz,notone
        ld      a,e
        call    print
        jr      done
notone: cp      9
        jr      nz,done
next:   ld      a,(de)
        cp      '$'
        jr      z,done
        call    print
        inc     de
        jr      next
done:   pop     bc
        pop     de
        pop     hl
        xor     a
        ld      l,a
        ld      h,a
        ret
stop:   di
        halt
        jr      stop

;       A character : 13 and 10 move, and it is cleared when it is full.
print:  push    de
        push    hl
        cp      13
        jr      z,return
        cp      10
        jr      z,down
        cp      32
        jr      c,printed
        cp      96                      ; a to z are 1 to 26
        jr      c,upper
        sub     96
upper:  ld      e,a
        ld      hl,(row)
        ld      a,(column)
        ld      d,0
        push    de
        ld      e,a
        add     hl,de
        pop     de
        call    place
        ld      a,e
        call    write
        push    hl
        ld      de,0800h
        add     hl,de
        call    place
        ld      a,8Fh                   ; white, and the characters with a to z
        call    write
        pop     hl
        ld      a,(column)
        inc     a
        ld      (column),a
        cp      80
        jr      c,printed
        xor     a
        ld      (column),a
down:   ld      hl,(row)
        ld      de,80
        add     hl,de
        ld      (row),hl
        ld      de,2000
        or      a
        sbc     hl,de
        jr      c,printed
        call    clear
return: xor     a
        ld      (column),a
printed:pop     hl
        pop     de
        ret

clear:  ld      hl,0
        ld      (row),hl
        call    place
        ld      de,2000
cloop:  ld      a,32
        call    write
        dec     de
        ld      a,d
        or      e
        jr      nz,cloop
        ret

;       Its registers : 18 and 19 are the place (HL), and 31 is the byte there
place:  ld      a,18
        ld      d,h
        call    set
        ld      a,19
        ld      d,l
set:    push    bc
        ld      bc,0D600h
        out     (c),a
wait1:  in      a,(c)
        rla
        jr      nc,wait1
        inc     c
        out     (c),d
        pop     bc
        ret
write:  push    bc
        push    af
        ld      bc,0D600h
        ld      a,31
        out     (c),a
wait2:  in      a,(c)
        rla
        jr      nc,wait2
        pop     af
        inc     c
        out     (c),a
        pop     bc
        ret

row:    dw      0
column: db      0
        end
