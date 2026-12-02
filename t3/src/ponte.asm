        .text
_kernel_inicio:
        ld      r0, tabela_syscalls
        ld      r1, _trata_syscall
        st      r1, (r0)
        add     r0, 2
        st      r1, (r0)
        add     r0, 2
        st      r1, (r0)
        add     r0, 2
        st      r1, (r0)
        add     r0, 2
        st      r1, (r0)
        ld      r0, _exc_seg
        st      r0, (8)
        ld      r0, _exc_priv
        st      r0, (16)
        ld      r0, _exc_div0
        st      r0, (24)
        ld      r0, _exc_ilegal
        st      r0, (32)
        ld      r0, _exc_pagina
        st      r0, (40)
        ld      r0, _console_trampolim
        st      r0, (64)
        ld      r0, 5
        outb    r0, (0x30)
        ld      r0, escalonador_trampolim
        st      r0, (retomada_escalonador)
        ld      r0, pilha_sistema
        add     r0, -32
        push    r0
        call    _f_inicializa
        add     sp, 2
        ld      sp, pilha_sistema
        add     sp, -32
        rete
_trata_syscall:
        push    r4
        push    r3
        push    r2
        push    r1
        push    r0
        call    _f_so_despacha
        add     sp, 10
        ld      r1, (_g_so_contexto_mudou)
        cmp     r1, 0
        jmpc    eq, _so_fim_syscall
        ld      r1, pilha_sistema
        add     r1, -32
        st      r0, (r1)
        push    r1
        call    _f_so_escalona
        add     sp, 2
        ld      r1, (_g_so_sem_processos)
        cmp     r1, 0
        jmpc    ne, _so_parada
        ld      sp, pilha_sistema
        add     sp, -32
        rete
_so_fim_syscall:
        ret
_so_parada:
        halt
escalonador_trampolim:
        ld      r1, sp
        push    r1
        call    _f_so_relogio
        add     sp, 2
        ld      r1, (_g_so_sem_processos)
        cmp     r1, 0
        jmpc    ne, _so_parada
        ld      sp, pilha_sistema
        add     sp, -32
        rete
_f_so_chama:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        ld      r1, (bp+6)
        ld      r2, (bp+8)
        trap    7
        ld      sp, bp
        pop     bp
        ret
_f_dispositivo_escreve:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        outb    r0, (1)
        ld      sp, bp
        pop     bp
        ret
_f_dispositivo_tem_entrada:
        call    bios_console_disponivel
        ret
_f_dispositivo_le:
        call    bios_console_le
        ret
_f_le_tiques_bios:
        ld      r0, (contador_tiques)
        ret
_f_programa_relogio:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        st      r0, (_g_intervalo_relogio)
        ld      r1, r0
        shr     r1, 8
        outb    r1, (0x22)
        outb    r0, (0x23)
        ld      sp, bp
        pop     bp
        ret
_f_disco_le_setor:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        ld      r1, (bp+6)
        ld      r2, (bp+8)
        ld      r3, (bp+10)
        outb    r0, (0x10)
        outb    r1, (0x11)
        outb    r2, (0x12)
        ld      r0, r3
        shr     r0, 7
        outb    r0, (0x16)
        ld      r0, r3
        shl     r0, 8
        shl     r0, 1
        ld      r1, r0
        shr     r1, 8
        outb    r1, (0x14)
        outb    r0, (0x15)
        ld      r0, 0
        outb    r0, (0x13)
_dle_espera:
        inb     r0, (0x13)
        ld      r1, r0
        and     r0, 1
        cmp     r0, 0
        jmpc    ne, _dle_espera
        ld      sp, bp
        pop     bp
        ret
_f_disco_escreve_setor:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        ld      r1, (bp+6)
        ld      r2, (bp+8)
        ld      r3, (bp+10)
        outb    r0, (0x10)
        outb    r1, (0x11)
        outb    r2, (0x12)
        ld      r0, r3
        shr     r0, 7
        outb    r0, (0x16)
        ld      r0, r3
        shl     r0, 8
        shl     r0, 1
        ld      r1, r0
        shr     r1, 8
        outb    r1, (0x14)
        outb    r0, (0x15)
        ld      r0, 64
        outb    r0, (0x13)
_des_espera:
        inb     r0, (0x13)
        ld      r1, r0
        and     r0, 1
        cmp     r0, 0
        jmpc    ne, _des_espera
        ld      sp, bp
        pop     bp
        ret
_f_janela_liga:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        ld      r1, 0xA000
        or      r1, r0
        ld      r2, (bp+6)
        push    r2
        add     r2, 510
        st      r1, (r2)
        pop     r2
        ld      r0, 0
        push    r0
        push    r0
        push    r0
        push    r2
        push    r0
        push    r0
        push    r0
        sts     s0, r0
        or      r0, 0x4000
        push    r0
        ld      r0, _jl_fim
        push    r0
        push    bp
        push    bp
        ld      r0, 0
        push    r0
        push    r0
        push    r0
        push    r0
        push    r0
        rete
_jl_fim:
        ld      sp, bp
        pop     bp
        ret
_f_janela_desliga:
        push    bp
        ld      bp, sp
        ld      r0, 0
        push    r0
        push    r0
        push    r0
        push    r0
        push    r0
        push    r0
        push    r0
        sts     s0, r0
        ld      r1, 0x4000
        xor     r1, -1
        and     r0, r1
        push    r0
        ld      r0, _jd_fim
        push    r0
        push    bp
        push    bp
        ld      r0, 0
        push    r0
        push    r0
        push    r0
        push    r0
        push    r0
        rete
_jd_fim:
        ld      sp, bp
        pop     bp
        ret
_exc_seg:
        ld      r0, 1
        jmp     _exc_comum
_exc_priv:
        ld      r0, 2
        jmp     _exc_comum
_exc_div0:
        ld      r0, 3
        jmp     _exc_comum
_exc_ilegal:
        ld      r0, 4
        jmp     _exc_comum
_exc_pagina:
        ld      r1, sp
        push    r1
        call    _f_so_falta_pagina
        add     sp, 2
        ld      r1, (_g_so_sem_processos)
        cmp     r1, 0
        jmpc    ne, _exc_parada
        ld      sp, pilha_sistema
        add     sp, -32
        rete
_exc_comum:
        ld      r1, sp
        push    r0
        push    r1
        call    _f_so_excecao
        add     sp, 4
        ld      r1, (_g_so_sem_processos)
        cmp     r1, 0
        jmpc    ne, _exc_parada
        ld      sp, pilha_sistema
        add     sp, -32
        rete
_exc_parada:
        halt
_console_trampolim:
        ld      r0, 8
        push    r0
        call    _f_so_conta_interrupcao
        add     sp, 2
        jmp     _bios_trata_console
