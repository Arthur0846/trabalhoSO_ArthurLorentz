        .text
        jmp     _f_main
_f_so_chama:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        ld      r1, (bp+6)
        ld      r2, (bp+8)
        ld      r3, (bp+10)
        ld      r4, (bp+12)
        trap    7
        ld      sp, bp
        pop     bp
        ret
