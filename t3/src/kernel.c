#include "config.h"

#define N_PROCESSOS 8
#define N_REGISTROS 256

#define MORTO      0
#define PRONTO     1
#define EXECUTANDO 2
#define BLOQUEADO  3

#define BLQ_NADA 0
#define BLQ_ES   1
#define BLQ_PROC 2

#define SYS_LE          0
#define SYS_ESCREVE     1
#define SYS_CRIA_PROC   2
#define SYS_MATA_PROC   3
#define SYS_ESPERA_PROC 4

#define ESCALA 256
#define PRIORIDADE_PADRAO (ESCALA / 2)

#define PAG_TAM 512
#define PAGINAS_VIRTUAIS_DADOS 128
#define PAG_ENTRADAS 256
#define QUADROS_MEMORIA 2048
#define QUADROS_RESERVADOS 128

#define DADOS_PAGINAS 1
#define PILHA_PAGINAS 1
#define ULTIMA_PAGINA_DADOS 127
#define SP_INICIAL_PILHA 0
#define MAX_COD_PAGINAS 32
#define MAX_DAD_PAGINAS 40

#define PT_AUSENTE 0
#define PT_RO      1
#define PT_RW      2
#define PT_RW_DIRTY 3

#define SUBST_FIFO 0
#define SUBST_LRU  1

#ifndef SUBST
#define SUBST SUBST_FIFO
#endif

#ifndef CARGA_TOTAL
#define CARGA_TOTAL 0
#endif

#ifndef QUADROS
#define QUADROS 0
#endif

#define MAX_QUADROS_GERENCIADOS 64

#define SR_USUARIO_PAG 0x4000

struct Programa {
    int face;
    int trilha;
    int setor;
    int paginas;
    int dados_pag_ini;
    int dados_pag_fim;
    int pagina_ro_extra;
};

#define N_PROGRAMAS 5
struct Programa programas[N_PROGRAMAS];

struct Processo {
    int quadro[16];
    int pid;
    int estado;
    int bloqueio;
    int espera_pid;
    int prioridade;
    int tempo_em[4];
    int entradas_em[4];
    int desde;
    int t_desbloq;
    int resp_total;
    int resp_n;
    int preemp;
    int t_criacao;
    int vida;
    int pt[256];
    int quadros_codigo[MAX_COD_PAGINAS];
    int n_cod;
    int quadros_dados[MAX_DAD_PAGINAS];
    int n_dad;
    int prog;
    int faltas;
};

struct Processo processos[N_PROCESSOS];

struct Registro {
    int pid;
    int vida;
    int tempo_em[4];
    int entradas_em[4];
    int resp_total;
    int resp_n;
    int preemp;
    int vivo;
    int faltas;
};

struct Registro registros[N_REGISTROS];
int n_registros;
int registros_descartados;
int processo_atual;
int proximo_pid;
int so_contexto_mudou;
int so_sem_processos;
int fila[N_PROCESSOS];
int fila_n;
int quantum_restante;
int quantum_atual;
int escalonador_prioridade;
int ocioso_total;
int ocioso_inicio;
int preemp_total;
int int_relogio;
int int_syscalls;
int int_console;
int int_excecoes;
int intervalo_relogio;
int int_tipo[16];
int pid_init;
int relatorio_impresso;

struct QuadroInfo {
    int ocupado;
    int fixo;
    int slot;
    int vpn;
    int lba;
    int ordem;
    int idade;
};

int quadros_bitmap[128];
struct QuadroInfo qinfo[MAX_QUADROS_GERENCIADOS];
int quadros_limite;
int fifo_contador;
int total_substituicoes;
int substituicoes_codigo;
int substituicoes_copia_dados;
int total_writebacks;
int total_faltas;
int quadros_fixos_atuais;
int max_quadros_fixos;
int kernel_pt[256];
#define JANELA_VPN 255
#define JANELA_VA  ((int *) 0xFE00)

void dispositivo_escreve(int c);
int  dispositivo_tem_entrada(void);
int  dispositivo_le(void);
int  tempo(void);
int  le_tiques_bios(void);
void programa_relogio(int intervalo);
void disco_le_setor(int face, int trilha, int setor, int quadro);
void disco_escreve_setor(int face, int trilha, int setor, int quadro);
void janela_liga(int quadro, int *pt);
void janela_desliga(void);
void so_conta_interrupcao(int vetor);
void desbloqueia_espera(int vitima);
void so_excecao(int *quadro, int vetor);
void so_relatorio(void);
void init(void);
void ocioso(void);

int pilha_ociosa[64];

int tempo(void)
{
    return le_tiques_bios();
}

void so_conta_interrupcao(int vetor)
{
    if (vetor >= 0 && vetor < 16) {
        int_tipo[vetor] = int_tipo[vetor] + 1;
    }
    if (vetor == 8) {
        int_console = int_console + 1;
    }
}

void kernel_num(int n)
{
    int buf[6];
    int i;

    if (n < 0) {
        dispositivo_escreve('-');
        n = -n;
    }
    if (n == 0) {
        dispositivo_escreve('0');
        return;
    }
    i = 0;
    while (n > 0) {
        buf[i] = n % 10;
        n = n / 10;
        i = i + 1;
    }
    while (i > 0) {
        i = i - 1;
        dispositivo_escreve('0' + buf[i]);
    }
}

void kernel_texto(char *s)
{
    while (*s != 0) {
        dispositivo_escreve(*s);
        s = s + 1;
    }
}

void bitmap_set(int q)
{
    int w;
    int b;
    w = q >> 4;
    b = q & 15;
    quadros_bitmap[w] = quadros_bitmap[w] | (1 << b);
}

void bitmap_clr(int q)
{
    int w;
    int b;
    w = q >> 4;
    b = q & 15;
    quadros_bitmap[w] = quadros_bitmap[w] & ~(1 << b);
}

int bitmap_get(int q)
{
    int w;
    int b;
    w = q >> 4;
    b = q & 15;
    if ((quadros_bitmap[w] & (1 << b)) != 0) {
        return 1;
    }
    return 0;
}

void disco_le_lba(int lba, int quadro);
void disco_escreve_lba(int lba, int quadro);

void quadros_inicializa(void)
{
    int i;
    for (i = 0; i < 128; i++) {
        quadros_bitmap[i] = 0;
    }
    for (i = 0; i < QUADROS_RESERVADOS; i++) {
        bitmap_set(i);
    }
    quadros_limite = QUADROS;
    if (quadros_limite <= 0 || quadros_limite > MAX_QUADROS_GERENCIADOS) {
        quadros_limite = MAX_QUADROS_GERENCIADOS;
    }
    for (i = 0; i < MAX_QUADROS_GERENCIADOS; i++) {
        qinfo[i].ocupado = 0;
        qinfo[i].fixo = 0;
        qinfo[i].slot = -1;
        qinfo[i].vpn = 0;
        qinfo[i].lba = 0;
        qinfo[i].ordem = 0;
        qinfo[i].idade = 0;
    }
    fifo_contador = 0;
    total_substituicoes = 0;
    substituicoes_codigo = 0;
    substituicoes_copia_dados = 0;
    total_writebacks = 0;
    total_faltas = 0;
    quadros_fixos_atuais = 0;
    max_quadros_fixos = 0;
}

int escolhe_vitima(void)
{
    int i;
    int melhor;

    melhor = -1;
    for (i = 0; i < quadros_limite; i++) {
        if (qinfo[i].ocupado && !qinfo[i].fixo && qinfo[i].vpn < 128) {
            if (melhor < 0) {
                melhor = i;
            } else if (SUBST == SUBST_LRU) {
                if (qinfo[i].idade < qinfo[melhor].idade ||
                    (qinfo[i].idade == qinfo[melhor].idade &&
                     qinfo[i].ordem < qinfo[melhor].ordem)) {
                    melhor = i;
                }
            } else {
                if (qinfo[i].ordem < qinfo[melhor].ordem) {
                    melhor = i;
                }
            }
        }
    }
    return melhor;
}

int substitui_quadro(int novo_slot, int novo_vpn, int novo_lba, int fixo)
{
    int idx;
    int q;
    int dono;
    int vpn_antigo;
    int ent;
    int tipo;
    int i;

    idx = escolhe_vitima();
    if (idx < 0) {
        return -1;
    }
    q = QUADROS_RESERVADOS + idx;
    dono = qinfo[idx].slot;
    vpn_antigo = qinfo[idx].vpn;
    ent = processos[dono].pt[vpn_antigo];
    tipo = (ent >> 14) & 3;
    if (tipo == PT_RW_DIRTY && qinfo[idx].lba >= 0) {
        disco_escreve_lba(qinfo[idx].lba, q);
        total_writebacks = total_writebacks + 1;
    }
    processos[dono].pt[vpn_antigo] = 0;
    if (vpn_antigo < 128) {
        processos[dono].quadros_codigo[vpn_antigo] = -1;
    } else {
        for (i = 0; i < processos[dono].n_dad; i++) {
            if (processos[dono].quadros_dados[i] == q) {
                processos[dono].quadros_dados[i] = -1;
                break;
            }
        }
    }
    total_substituicoes = total_substituicoes + 1;
    if (vpn_antigo < 128) {
        substituicoes_codigo = substituicoes_codigo + 1;
    } else {
        substituicoes_copia_dados = substituicoes_copia_dados + 1;
    }

    qinfo[idx].ocupado = 1;
    qinfo[idx].fixo = fixo;
    if (fixo) {
        quadros_fixos_atuais = quadros_fixos_atuais + 1;
        if (quadros_fixos_atuais > max_quadros_fixos) {
            max_quadros_fixos = quadros_fixos_atuais;
        }
    }
    qinfo[idx].slot = novo_slot;
    qinfo[idx].vpn = novo_vpn;
    qinfo[idx].lba = novo_lba;
    qinfo[idx].ordem = fifo_contador;
    fifo_contador = fifo_contador + 1;
    qinfo[idx].idade = 0;
    return q;
}

int aloca_quadro_info(int fixo, int slot, int vpn, int lba)
{
    int i;
    int q;
    for (i = 0; i < quadros_limite; i++) {
        q = QUADROS_RESERVADOS + i;
        if (bitmap_get(q) == 0) {
            bitmap_set(q);
            qinfo[i].ocupado = 1;
            qinfo[i].fixo = fixo;
            qinfo[i].slot = slot;
            qinfo[i].vpn = vpn;
            qinfo[i].lba = lba;
            qinfo[i].ordem = fifo_contador;
            fifo_contador = fifo_contador + 1;
            qinfo[i].idade = 0;
            if (fixo) {
                quadros_fixos_atuais = quadros_fixos_atuais + 1;
                if (quadros_fixos_atuais > max_quadros_fixos) {
                    max_quadros_fixos = quadros_fixos_atuais;
                }
            }
            return q;
        }
    }
    return substitui_quadro(slot, vpn, lba, fixo);
}

void libera_quadro(int q)
{
    int idx;
    if (q >= QUADROS_RESERVADOS && q < QUADROS_RESERVADOS + quadros_limite) {
        bitmap_clr(q);
        idx = q - QUADROS_RESERVADOS;
        if (qinfo[idx].fixo && quadros_fixos_atuais > 0) {
            quadros_fixos_atuais = quadros_fixos_atuais - 1;
        }
        qinfo[idx].ocupado = 0;
        qinfo[idx].fixo = 0;
    }
}

void lru_envelhece(void)
{
    int i;
    int slot;
    int vpn;
    int ent;

    for (i = 0; i < quadros_limite; i++) {
        if (qinfo[i].ocupado && !qinfo[i].fixo && qinfo[i].vpn < 128) {
            qinfo[i].idade = (qinfo[i].idade >> 1) & 0x3FFF;
            slot = qinfo[i].slot;
            vpn = qinfo[i].vpn;
            ent = processos[slot].pt[vpn];
            if ((ent & 0x2000) != 0) {
                qinfo[i].idade = qinfo[i].idade | 0x4000;
                processos[slot].pt[vpn] = ent & ~0x2000;
            }
        }
    }
}

void muda_estado(int slot, int novo)
{
    int agora;
    int velho;

    agora = tempo();
    velho = processos[slot].estado;
    processos[slot].tempo_em[velho] = processos[slot].tempo_em[velho]
                                      + agora - processos[slot].desde;
    processos[slot].desde = agora;
    processos[slot].entradas_em[novo] = processos[slot].entradas_em[novo] + 1;
    processos[slot].estado = novo;
}

void salva_quadro(int slot, int *quadro)
{
    int i;
    for (i = 0; i < 16; i++) {
        processos[slot].quadro[i] = quadro[i];
    }
}

void restaura_quadro(int slot, int *quadro)
{
    int i;
    for (i = 0; i < 16; i++) {
        quadro[i] = processos[slot].quadro[i];
    }
}

int slot_do_pid(int pid)
{
    int i;
    for (i = 0; i < N_PROCESSOS; i++) {
        if (processos[i].estado != MORTO && processos[i].pid == pid) {
            return i;
        }
    }
    return -1;
}

int slot_livre(void)
{
    int i;
    for (i = 0; i < N_PROCESSOS; i++) {
        if (processos[i].estado == MORTO) {
            return i;
        }
    }
    return -1;
}

int fila_menor_prioridade(void)
{
    int i;
    int melhor;
    melhor = fila[0];
    for (i = 1; i < fila_n; i++) {
        if (processos[fila[i]].prioridade < processos[melhor].prioridade) {
            melhor = fila[i];
        }
    }
    return melhor;
}

void fila_insere(int slot)
{
    fila[fila_n] = slot;
    fila_n = fila_n + 1;
}

int fila_retira(void)
{
    int s;
    int i;
    s = fila[0];
    for (i = 1; i < fila_n; i++) {
        fila[i - 1] = fila[i];
    }
    fila_n = fila_n - 1;
    return s;
}

void fila_remove(int slot)
{
    int i;
    int j;
    for (i = 0; i < fila_n; i++) {
        if (fila[i] == slot) {
            for (j = i + 1; j < fila_n; j++) {
                fila[j - 1] = fila[j];
            }
            fila_n = fila_n - 1;
            return;
        }
    }
}

void monta_quadro_ocioso(int *quadro)
{
    int i;
    for (i = 0; i < 16; i++) {
        quadro[i] = 0;
    }
    quadro[6] = (int) &pilha_ociosa[64];
    quadro[7] = (int) ocioso;
    quadro[8] = 0xA000;
}

void ocioso(void)
{
    for (;;) {
    }
}

void inicializa_kernel_pt(void)
{
    int i;
    for (i = 0; i < 128; i++) {
        kernel_pt[i] = (PT_RO << 14) | i;
        kernel_pt[128 + i] = (PT_RW << 14) | i;
    }
}

void zera_pt(int slot)
{
    int i;
    for (i = 0; i < 256; i++) {
        processos[slot].pt[i] = 0;
    }
}

void monta_entrada_pt(int *pt, int pagina, int tipo, int quadro)
{
    pt[pagina] = (tipo << 14) | quadro;
}

void copia_quadro_fisico(int src, int dst)
{
    int *s;
    int *d;
    int k;
    janela_liga(src, kernel_pt);
    s = JANELA_VA;
    for (k = 0; k < PAG_TAM / 2; k++) {
        ((int *) pilha_ociosa)[k % 64] = s[k];
        if ((k % 64) == 63 || k == PAG_TAM / 2 - 1) {
            int base;
            int j;
            int maxj;
            base = k - (k % 64);
            maxj = k % 64;
            janela_desliga();
            janela_liga(dst, kernel_pt);
            d = JANELA_VA;
            for (j = 0; j <= maxj; j++) {
                d[base + j] = ((int *) pilha_ociosa)[j];
            }
            janela_desliga();
            if (k < PAG_TAM / 2 - 1) {
                janela_liga(src, kernel_pt);
                s = JANELA_VA;
            }
        }
    }
    janela_desliga();
}

void zera_quadro_fisico(int q)
{
    int *p;
    int k;
    janela_liga(q, kernel_pt);
    p = JANELA_VA;
    for (k = 0; k < PAG_TAM / 2; k++) {
        p[k] = 0;
    }
    janela_desliga();
}

void disco_le_lba(int lba, int quadro)
{
    int setor;
    int t;
    int trilha;
    int face;

    setor = lba % 18;
    t = lba / 18;
    trilha = t % 40;
    face = t / 40;
    disco_le_setor(face, trilha, setor, quadro);
}

void disco_escreve_lba(int lba, int quadro)
{
    int setor;
    int t;
    int trilha;
    int face;

    setor = lba % 18;
    t = lba / 18;
    trilha = t % 40;
    face = t / 40;
    disco_escreve_setor(face, trilha, setor, quadro);
}

void rollback_criacao(int slot)
{
    int j;
    for (j = 0; j < processos[slot].n_cod; j++) {
        if (processos[slot].quadros_codigo[j] >= 0) {
            libera_quadro(processos[slot].quadros_codigo[j]);
            processos[slot].quadros_codigo[j] = -1;
        }
    }
    for (j = 0; j < processos[slot].n_dad; j++) {
        if (processos[slot].quadros_dados[j] >= 0) {
            libera_quadro(processos[slot].quadros_dados[j]);
            processos[slot].quadros_dados[j] = -1;
        }
    }
    processos[slot].n_cod = 0;
    processos[slot].n_dad = 0;
    zera_pt(slot);
}

int cria_processo_do_programa(int prog, int arg, int prioridade)
{
    int slot;
    int i;
    int qd;
    int lba_base;
    int tem_dados;

    if (prog < 0 || prog >= N_PROGRAMAS) {
        return -1;
    }
    if (programas[prog].paginas <= 0 || programas[prog].paginas > MAX_COD_PAGINAS) {
        return -1;
    }
    if (programas[prog].paginas + DADOS_PAGINAS + PILHA_PAGINAS > MAX_DAD_PAGINAS) {
        return -1;
    }
    if (programas[prog].dados_pag_ini < -1 ||
        programas[prog].dados_pag_fim < -1 ||
        (programas[prog].dados_pag_ini == -1 && programas[prog].dados_pag_fim != -1) ||
        (programas[prog].dados_pag_ini != -1 && programas[prog].dados_pag_fim < programas[prog].dados_pag_ini) ||
        programas[prog].dados_pag_fim >= programas[prog].paginas ||
        programas[prog].pagina_ro_extra < -1 ||
        programas[prog].pagina_ro_extra >= programas[prog].paginas) {
        return -1;
    }
    slot = slot_livre();
    if (slot < 0) {
        return -1;
    }

    processos[slot].n_cod = programas[prog].paginas;
    processos[slot].n_dad = 0;
    processos[slot].faltas = 0;
    processos[slot].prog = prog;
    zera_pt(slot);
    for (i = 0; i < MAX_COD_PAGINAS; i++) {
        processos[slot].quadros_codigo[i] = -1;
    }
    for (i = 0; i < MAX_DAD_PAGINAS; i++) {
        processos[slot].quadros_dados[i] = -1;
    }

    lba_base = (programas[prog].face * 40 + programas[prog].trilha) * 18 + programas[prog].setor;

#if CARGA_TOTAL
    for (i = 0; i < programas[prog].paginas; i++) {
        qd = aloca_quadro_info(1, slot, i, lba_base + i);
        if (qd < 0) { rollback_criacao(slot); return -1; }
        processos[slot].quadros_codigo[i] = qd;
        disco_le_lba(lba_base + i, qd);
        monta_entrada_pt(processos[slot].pt, i, PT_RO, qd);
    }
#endif

    for (i = 0; i < programas[prog].paginas; i++) {
        int dados_rw;
        dados_rw = (programas[prog].dados_pag_ini >= 0 &&
                    i >= programas[prog].dados_pag_ini &&
                    i <= programas[prog].dados_pag_fim);
        tem_dados = dados_rw || i == programas[prog].pagina_ro_extra;
        if (tem_dados) {
            qd = aloca_quadro_info(1, slot, 128 + i, lba_base + i);
            if (qd < 0) { rollback_criacao(slot); return -1; }
            processos[slot].quadros_dados[processos[slot].n_dad] = qd;
            processos[slot].n_dad = processos[slot].n_dad + 1;
            disco_le_lba(lba_base + i, qd);
            monta_entrada_pt(processos[slot].pt, 128 + i,
                             dados_rw ? PT_RW_DIRTY : PT_RO, qd);
        }
    }

    for (i = 0; i < DADOS_PAGINAS; i++) {
        int pag;
        pag = programas[prog].paginas + i;
        if (pag >= PAGINAS_VIRTUAIS_DADOS - PILHA_PAGINAS) { rollback_criacao(slot); return -1; }
        qd = aloca_quadro_info(1, slot, 128 + pag, -1);
        if (qd < 0) { rollback_criacao(slot); return -1; }
        processos[slot].quadros_dados[processos[slot].n_dad] = qd;
        processos[slot].n_dad = processos[slot].n_dad + 1;
        zera_quadro_fisico(qd);
        monta_entrada_pt(processos[slot].pt, 128 + pag, PT_RW_DIRTY, qd);
    }

    for (i = 0; i < PILHA_PAGINAS; i++) {
        int pag;
        pag = ULTIMA_PAGINA_DADOS - i;
        qd = aloca_quadro_info(1, slot, 128 + pag, -1);
        if (qd < 0) { rollback_criacao(slot); return -1; }
        processos[slot].quadros_dados[processos[slot].n_dad] = qd;
        processos[slot].n_dad = processos[slot].n_dad + 1;
        zera_quadro_fisico(qd);
        monta_entrada_pt(processos[slot].pt, 128 + pag, PT_RW_DIRTY, qd);
    }

    for (i = 0; i < 16; i++) {
        processos[slot].quadro[i] = 0;
    }
    processos[slot].quadro[0] = arg;
    processos[slot].quadro[6] = SP_INICIAL_PILHA;
    processos[slot].quadro[7] = 0;
    processos[slot].quadro[8] = SR_USUARIO_PAG;
    processos[slot].quadro[12] = (int) processos[slot].pt;

    processos[slot].pid = proximo_pid;
    proximo_pid = proximo_pid + 1;
    processos[slot].bloqueio = BLQ_NADA;
    processos[slot].espera_pid = 0;
    processos[slot].prioridade = prioridade;
    processos[slot].preemp = 0;
    processos[slot].resp_total = 0;
    processos[slot].resp_n = 0;
    processos[slot].t_desbloq = -1;
    processos[slot].t_criacao = tempo();
    for (i = 0; i < 4; i++) {
        processos[slot].tempo_em[i] = 0;
        processos[slot].entradas_em[i] = 0;
    }
    processos[slot].desde = tempo();
    muda_estado(slot, PRONTO);
    fila_insere(slot);
    return processos[slot].pid;
}

void arquiva(int slot)
{
    if (n_registros >= N_REGISTROS) {
        registros_descartados = registros_descartados + 1;
        return;
    }
    registros[n_registros].pid = processos[slot].pid;
    registros[n_registros].vida = processos[slot].vida;
    registros[n_registros].resp_total = processos[slot].resp_total;
    registros[n_registros].resp_n = processos[slot].resp_n;
    registros[n_registros].preemp = processos[slot].preemp;
    registros[n_registros].vivo = 0;
    registros[n_registros].faltas = processos[slot].faltas;
    registros[n_registros].tempo_em[MORTO] = processos[slot].tempo_em[MORTO];
    registros[n_registros].tempo_em[PRONTO] = processos[slot].tempo_em[PRONTO];
    registros[n_registros].tempo_em[EXECUTANDO] = processos[slot].tempo_em[EXECUTANDO];
    registros[n_registros].tempo_em[BLOQUEADO] = processos[slot].tempo_em[BLOQUEADO];
    registros[n_registros].entradas_em[MORTO] = processos[slot].entradas_em[MORTO];
    registros[n_registros].entradas_em[PRONTO] = processos[slot].entradas_em[PRONTO];
    registros[n_registros].entradas_em[EXECUTANDO] = processos[slot].entradas_em[EXECUTANDO];
    registros[n_registros].entradas_em[BLOQUEADO] = processos[slot].entradas_em[BLOQUEADO];
    n_registros = n_registros + 1;
}

void desbloqueia_espera(int vitima)
{
    int i;
    for (i = 0; i < N_PROCESSOS; i++) {
        if (processos[i].estado == BLOQUEADO &&
            processos[i].bloqueio == BLQ_PROC &&
            processos[i].espera_pid == vitima) {
            processos[i].bloqueio = BLQ_NADA;
            muda_estado(i, PRONTO);
            processos[i].t_desbloq = tempo();
            fila_insere(i);
        }
    }
}

void libera_quadros_processo(int slot)
{
    int i;
    for (i = 0; i < processos[slot].n_cod; i++) {
        if (processos[slot].quadros_codigo[i] >= 0) {
            libera_quadro(processos[slot].quadros_codigo[i]);
            processos[slot].quadros_codigo[i] = -1;
        }
    }
    for (i = 0; i < processos[slot].n_dad; i++) {
        if (processos[slot].quadros_dados[i] >= 0) {
            libera_quadro(processos[slot].quadros_dados[i]);
            processos[slot].quadros_dados[i] = -1;
        }
    }
    processos[slot].n_cod = 0;
    processos[slot].n_dad = 0;
    zera_pt(slot);
}

int so_mata_proc(int pid)
{
    int slot;
    int vitima;

    if (pid < 0) {
        slot = processo_atual;
    } else {
        slot = slot_do_pid(pid);
    }
    if (slot < 0) {
        return -1;
    }
    vitima = processos[slot].pid;
    if (processos[slot].estado == PRONTO) {
        fila_remove(slot);
    }
    libera_quadros_processo(slot);
    muda_estado(slot, MORTO);
    processos[slot].vida = tempo() - processos[slot].t_criacao;
    processos[slot].bloqueio = BLQ_NADA;
    arquiva(slot);
    desbloqueia_espera(vitima);

    if (vitima == pid_init) {
        so_relatorio();
        so_sem_processos = 1;
    }

    if (slot == processo_atual) {
        so_contexto_mudou = 1;
    }
    return 0;
}

int so_espera_proc(int pid)
{
    int slot;

    if (pid < 0) {
        return -1;
    }
    slot = slot_do_pid(pid);
    if (slot < 0) {
        return -1;
    }
    if (slot == processo_atual) {
        return -1;
    }
    muda_estado(processo_atual, BLOQUEADO);
    processos[processo_atual].bloqueio = BLQ_PROC;
    processos[processo_atual].espera_pid = pid;
    so_contexto_mudou = 1;
    return 0;
}

int so_le(void)
{
    if (dispositivo_tem_entrada()) {
        return dispositivo_le();
    }
    muda_estado(processo_atual, BLOQUEADO);
    processos[processo_atual].bloqueio = BLQ_ES;
    so_contexto_mudou = 1;
    return 0;
}

int so_escreve(int c)
{
    dispositivo_escreve(c & 255);
    return 0;
}

void so_trata_pendencias(void)
{
    int i;
    for (i = 0; i < N_PROCESSOS; i++) {
        if (processos[i].estado == BLOQUEADO &&
            processos[i].bloqueio == BLQ_ES &&
            dispositivo_tem_entrada()) {
            processos[i].quadro[0] = dispositivo_le();
            processos[i].bloqueio = BLQ_NADA;
            muda_estado(i, PRONTO);
            processos[i].t_desbloq = tempo();
            fila_insere(i);
        }
    }
}

void so_configura_escalonador(int modo, int novo_quantum, int novo_intervalo)
{
    escalonador_prioridade = modo;
    quantum_atual = novo_quantum;
    quantum_restante = novo_quantum;
    programa_relogio(novo_intervalo);
}

int so_despacha(int num, int a1, int a2, int a3, int a4)
{
    int_syscalls = int_syscalls + 1;
    int_tipo[7] = int_tipo[7] + 1;
    if (num == SYS_LE) {
        return so_le();
    }
    if (num == SYS_ESCREVE) {
        return so_escreve(a1);
    }
    if (num == SYS_CRIA_PROC) {
        return cria_processo_do_programa(a1, a2, PRIORIDADE_PADRAO);
    }
    if (num == SYS_MATA_PROC) {
        return so_mata_proc(a1);
    }
    if (num == SYS_ESPERA_PROC) {
        return so_espera_proc(a1);
    }
    return -1;
}

void kernel_mult(int n, int multiplicador)
{
    int a[8];
    int prod[10];
    int a_n;
    int p_n;
    int i;
    int j;
    int m;
    int carry;
    int t;

    a_n = 0;
    if (n == 0) {
        a[0] = 0;
        a_n = 1;
    }
    while (n > 0) {
        a[a_n] = n % 100;
        n = n / 100;
        a_n = a_n + 1;
    }
    if (multiplicador == 0) {
        a_n = 1;
        a[0] = 0;
    }
    p_n = 0;
    for (i = 0; i < 10; i++) {
        prod[i] = 0;
    }
    while (multiplicador > 0) {
        m = multiplicador % 100;
        carry = 0;
        for (i = 0; i < a_n; i++) {
            t = a[i] * m + prod[i + p_n] + carry;
            prod[i + p_n] = t % 100;
            carry = t / 100;
        }
        j = i + p_n;
        while (carry > 0) {
            prod[j] = prod[j] + carry;
            carry = prod[j] / 100;
            prod[j] = prod[j] % 100;
            j = j + 1;
        }
        multiplicador = multiplicador / 100;
        p_n = p_n + 1;
    }

    j = 9;
    while (j > 0 && prod[j] == 0) {
        j = j - 1;
    }
    for (i = j; i >= 0; i--) {
        if (i == j) {
            kernel_num(prod[i]);
        } else if (prod[i] < 10) {
            dispositivo_escreve('0');
            kernel_num(prod[i]);
        } else {
            kernel_num(prod[i]);
        }
    }
}

void kernel_tempo(int ticks)
{
    kernel_mult(ticks, intervalo_relogio);
}

void arquiva_vivos(void)
{
    int i;
    int k;
    int agora;

    agora = tempo();
    for (i = 0; i < N_PROCESSOS; i++) {
        if (processos[i].estado != MORTO) {
            processos[i].tempo_em[processos[i].estado] =
                processos[i].tempo_em[processos[i].estado] + agora - processos[i].desde;
            processos[i].desde = agora;
            processos[i].vida = agora - processos[i].t_criacao;
            k = n_registros;
            arquiva(i);
            if (n_registros > k) {
                registros[k].vivo = 1;
            }
        }
    }
}

void so_relatorio(void)
{
    int i;

    if (relatorio_impresso) {
        return;
    }
    relatorio_impresso = 1;
    arquiva_vivos();
    kernel_texto("\n=== RELATORIO DO SO ===\n");
    kernel_texto("Intervalo do relogio: ");
    kernel_num(intervalo_relogio);
    kernel_texto(" instrucoes/tick\n\n");
    kernel_texto("Processos (tempos em instrucoes):\n");
    for (i = 0; i < n_registros; i++) {
        kernel_texto("PID ");
        kernel_num(registros[i].pid);
        kernel_texto(" | vida=");
        kernel_tempo(registros[i].vida);
        kernel_texto(" | exec=");
        kernel_tempo(registros[i].tempo_em[EXECUTANDO]);
        kernel_texto(" | pronto=");
        kernel_tempo(registros[i].tempo_em[PRONTO]);
        kernel_texto(" | bloq=");
        kernel_tempo(registros[i].tempo_em[BLOQUEADO]);
        kernel_texto(" | faltas=");
        kernel_num(registros[i].faltas);
        kernel_texto(" | preempcoes=");
        kernel_num(registros[i].preemp);
        kernel_texto(" | resp_media=");
        if (registros[i].resp_n > 0) {
            kernel_tempo(registros[i].resp_total / registros[i].resp_n);
        } else {
            kernel_texto("-");
        }
        kernel_texto(" | vezes(Exec/Pronto/Bloq)=");
        kernel_num(registros[i].entradas_em[EXECUTANDO]);
        kernel_texto("/");
        kernel_num(registros[i].entradas_em[PRONTO]);
        kernel_texto("/");
        kernel_num(registros[i].entradas_em[BLOQUEADO]);
        if (registros[i].vivo) {
            kernel_texto(" [vivo]");
        }
        kernel_texto("\n");
    }
    kernel_texto("\nResumo do SO:\n");
    kernel_texto("- Tempo total: ");
    kernel_tempo(tempo());
    kernel_texto(" instrucoes | Ocioso: ");
    kernel_tempo(ocioso_total);
    kernel_texto(" instrucoes\n");
    kernel_texto("- Processos criados: ");
    kernel_num(proximo_pid - 1);
    kernel_texto(" | Preempcoes: ");
    kernel_num(preemp_total);
    kernel_texto("\n");
    kernel_texto("- Quadros fixos: maximo_simultaneo=");
    kernel_num(max_quadros_fixos);
    kernel_texto("\n");
    kernel_texto("- Interrupcoes: relogio=");
    kernel_num(int_relogio);
    kernel_texto(", syscalls=");
    kernel_num(int_syscalls);
    kernel_texto(", console=");
    kernel_num(int_console);
    kernel_texto(", excecoes=");
    kernel_num(int_excecoes);
    kernel_texto("\n");
    if (registros_descartados > 0) {
        kernel_texto("AVISO: ");
        kernel_num(registros_descartados);
        kernel_texto(" registros descartados (tabela cheia)\n");
    }
    kernel_texto("- Por vetor:");
    for (i = 0; i < 16; i++) {
        if (int_tipo[i] != 0) {
            kernel_texto(" v");
            kernel_num(i);
            if (i == 1) kernel_texto("(viol_seg)");
            else if (i == 2) kernel_texto("(inst_priv)");
            else if (i == 3) kernel_texto("(div_zero)");
            else if (i == 4) kernel_texto("(inst_ileg)");
            else if (i == 5) kernel_texto("(falta_pag)");
            else if (i == 7) kernel_texto("(syscall)");
            else if (i == 8) kernel_texto("(console)");
            else if (i == 10) kernel_texto("(relogio)");
            kernel_texto("=");
            kernel_num(int_tipo[i]);
        }
    }
    kernel_texto("\n");
    kernel_texto("- Paginacao: algoritmo=");
    if (SUBST == SUBST_LRU) {
        kernel_texto("LRU");
    } else {
        kernel_texto("FIFO");
    }
    kernel_texto(" | limite_quadros=");
    kernel_num(quadros_limite);
    kernel_texto(" | faltas_atendidas=");
    kernel_num(total_faltas);
    kernel_texto(" | substituicoes=");
    kernel_num(total_substituicoes);
    kernel_texto(" | substituicoes_codigo=");
    kernel_num(substituicoes_codigo);
    kernel_texto(" | substituicoes_copia_dados=");
    kernel_num(substituicoes_copia_dados);
    kernel_texto(" | writebacks=");
    kernel_num(total_writebacks);
    kernel_texto("\n");
}

int fracao_quantum(int t_exec, int q)
{
    if (q <= 0) {
        return 0;
    }
    while (q > 127) {
        q = q / 2;
        t_exec = t_exec / 2;
    }
    return t_exec * ESCALA / q;
}

void so_escalona(int *quadro)
{
    int interrompido;
    int escolhido;
    int t_exec;
    int i;

    interrompido = processo_atual;
    if (interrompido >= 0) {
        salva_quadro(interrompido, quadro);
        if (processos[interrompido].estado == EXECUTANDO) {
            t_exec = quantum_atual - quantum_restante;
            processos[interrompido].prioridade =
                (processos[interrompido].prioridade +
                 fracao_quantum(t_exec, quantum_atual)) / 2;
            muda_estado(interrompido, PRONTO);
            fila_insere(interrompido);
            processos[interrompido].preemp = processos[interrompido].preemp + 1;
            preemp_total = preemp_total + 1;
        } else if (processos[interrompido].estado == BLOQUEADO) {
            t_exec = quantum_atual - quantum_restante;
            processos[interrompido].prioridade =
                (processos[interrompido].prioridade +
                 fracao_quantum(t_exec, quantum_atual)) / 2;
        }
    }

    so_contexto_mudou = 0;

    escolhido = -1;
    if (fila_n > 0) {
        if (escalonador_prioridade) {
            escolhido = fila_menor_prioridade();
        } else {
            escolhido = fila[0];
        }
        fila_remove(escolhido);
    }
    (void) interrompido;

    if (escolhido >= 0) {
        if (escolhido != interrompido || quantum_restante <= 0) {
            quantum_restante = quantum_atual;
        }
        if (interrompido < 0) {
            ocioso_total = ocioso_total + tempo() - ocioso_inicio;
        }
        if (processos[escolhido].t_desbloq >= 0) {
            processos[escolhido].resp_total = processos[escolhido].resp_total
                                              + tempo() - processos[escolhido].t_desbloq;
            processos[escolhido].resp_n = processos[escolhido].resp_n + 1;
            processos[escolhido].t_desbloq = -1;
        }
        muda_estado(escolhido, EXECUTANDO);
        processo_atual = escolhido;
        restaura_quadro(escolhido, quadro);
        return;
    }

    processo_atual = -1;
    if (interrompido >= 0) {
        ocioso_inicio = tempo();
    }
    for (i = 0; i < N_PROCESSOS; i++) {
        if (processos[i].estado != MORTO) {
            monta_quadro_ocioso(quadro);
            return;
        }
    }
    if (!so_sem_processos) {
        so_relatorio();
    }
    so_sem_processos = 1;
}

void so_relogio(int *quadro)
{
    int_relogio = int_relogio + 1;
    int_tipo[10] = int_tipo[10] + 1;
    if (SUBST == SUBST_LRU) {
        lru_envelhece();
    }
    so_trata_pendencias();
    if (processo_atual >= 0) {
        quantum_restante = quantum_restante - 1;
        if (quantum_restante > 0) {
            return;
        }
    }
    so_escalona(quadro);
}

void mata_processo_atual_excecao(int *quadro, int vetor)
{
    int culpado;
    int ip;

    if (quadro[8] & 0x8000) {
        kernel_texto("\nPANICO: excecao no kernel v");
        kernel_num(vetor);
        kernel_texto(" ip=");
        kernel_num(quadro[7]);
        kernel_texto("\n");
        so_sem_processos = 1;
        return;
    }
    culpado = processo_atual;
    ip = quadro[7];
    kernel_texto("\nEXCECAO v");
    kernel_num(vetor);
    kernel_texto(" pid=");
    kernel_num(processos[culpado].pid);
    kernel_texto(" ip=");
    kernel_num(ip);
    kernel_texto("\n");
    salva_quadro(culpado, quadro);
    processos[culpado].bloqueio = BLQ_NADA;
    if (processos[culpado].estado == PRONTO) {
        fila_remove(culpado);
    }
    libera_quadros_processo(culpado);
    muda_estado(culpado, MORTO);
    processos[culpado].vida = tempo() - processos[culpado].t_criacao;
    arquiva(culpado);
    desbloqueia_espera(processos[culpado].pid);
    if (processos[culpado].pid == pid_init) {
        so_relatorio();
        so_sem_processos = 1;
    }
    so_contexto_mudou = 0;
    so_escalona(quadro);
}

void so_excecao(int *quadro, int vetor)
{
    int_excecoes = int_excecoes + 1;
    if (vetor >= 0 && vetor < 16) {
        int_tipo[vetor] = int_tipo[vetor] + 1;
    }
    mata_processo_atual_excecao(quadro, vetor);
}

void so_falta_pagina(int *quadro)
{
    int pag;
    int prog;
    int tipo;
    int qc;
    int lba;

    int_tipo[5] = int_tipo[5] + 1;

    if ((quadro[8] & 0x8000) || processo_atual < 0) {
        int_excecoes = int_excecoes + 1;
        mata_processo_atual_excecao(quadro, 5);
        return;
    }

    pag = (quadro[7] >> 9) & 0x7F;
    prog = processos[processo_atual].prog;

    tipo = (processos[processo_atual].pt[pag] >> 14) & 3;
    if (pag >= processos[processo_atual].n_cod || tipo != PT_AUSENTE) {
        int_excecoes = int_excecoes + 1;
        mata_processo_atual_excecao(quadro, 5);
        return;
    }

    lba = (programas[prog].face * 40 + programas[prog].trilha) * 18 + programas[prog].setor + pag;
    qc = aloca_quadro_info(0, processo_atual, pag, lba);
    if (qc < 0) {
        int_excecoes = int_excecoes + 1;
        mata_processo_atual_excecao(quadro, 5);
        return;
    }

    disco_le_lba(lba, qc);
    processos[processo_atual].quadros_codigo[pag] = qc;
    monta_entrada_pt(processos[processo_atual].pt, pag, PT_RO, qc);
    processos[processo_atual].faltas = processos[processo_atual].faltas + 1;
    total_faltas = total_faltas + 1;
}

void configura_programas(void)
{
    int i;
    for (i = 0; i < N_PROGRAMAS; i++) {
        programas[i].face = 0;
        programas[i].trilha = 0;
        programas[i].setor = 0;
        programas[i].paginas = 0;
        programas[i].dados_pag_ini = -1;
        programas[i].dados_pag_fim = -1;
        programas[i].pagina_ro_extra = -1;
    }
#if N_PROGRAMAS > 0
    programas[0].face = PROG0_FACE;
    programas[0].trilha = PROG0_TRILHA;
    programas[0].setor = PROG0_SETOR;
    programas[0].paginas = PROG0_PAGINAS;
    programas[0].dados_pag_ini = PROG0_DADOS_PAG_INI;
    programas[0].dados_pag_fim = PROG0_DADOS_PAG_FIM;
#endif
#if N_PROGRAMAS > 1
    programas[1].face = PROG1_FACE;
    programas[1].trilha = PROG1_TRILHA;
    programas[1].setor = PROG1_SETOR;
    programas[1].paginas = PROG1_PAGINAS;
    programas[1].dados_pag_ini = PROG1_DADOS_PAG_INI;
    programas[1].dados_pag_fim = PROG1_DADOS_PAG_FIM;
#endif
#if N_PROGRAMAS > 2
    programas[2].face = PROG2_FACE;
    programas[2].trilha = PROG2_TRILHA;
    programas[2].setor = PROG2_SETOR;
    programas[2].paginas = PROG2_PAGINAS;
    programas[2].dados_pag_ini = PROG2_DADOS_PAG_INI;
    programas[2].dados_pag_fim = PROG2_DADOS_PAG_FIM;
    programas[2].pagina_ro_extra = PROG2_PAGINA_RO_EXTRA;
#endif
#if N_PROGRAMAS > 3
    programas[3].face = PROG3_FACE;
    programas[3].trilha = PROG3_TRILHA;
    programas[3].setor = PROG3_SETOR;
    programas[3].paginas = PROG3_PAGINAS;
    programas[3].dados_pag_ini = PROG3_DADOS_PAG_INI;
    programas[3].dados_pag_fim = PROG3_DADOS_PAG_FIM;
#endif
#if N_PROGRAMAS > 4
    programas[4].face = PROG4_FACE;
    programas[4].trilha = PROG4_TRILHA;
    programas[4].setor = PROG4_SETOR;
    programas[4].paginas = PROG4_PAGINAS;
    programas[4].dados_pag_ini = PROG4_DADOS_PAG_INI;
    programas[4].dados_pag_fim = PROG4_DADOS_PAG_FIM;
#endif
}

void inicializa(int *quadro_boot)
{
    int i;

    for (i = 0; i < N_PROCESSOS; i++) {
        processos[i].estado = MORTO;
        processos[i].pid = 0;
        processos[i].bloqueio = BLQ_NADA;
        processos[i].espera_pid = 0;
        processos[i].n_cod = 0;
        processos[i].n_dad = 0;
        processos[i].faltas = 0;
    }
    processo_atual = -1;
    proximo_pid = 1;
    so_contexto_mudou = 0;
    so_sem_processos = 0;
    fila_n = 0;
    n_registros = 0;
    registros_descartados = 0;
    pid_init = 0;
    relatorio_impresso = 0;
    escalonador_prioridade = 0;
    quantum_atual = QUANTUM;
    quantum_restante = quantum_atual;
    ocioso_total = 0;
    ocioso_inicio = 0;
    preemp_total = 0;
    int_relogio = 0;
    int_syscalls = 0;
    int_console = 0;
    int_excecoes = 0;
    total_substituicoes = 0;
    substituicoes_codigo = 0;
    substituicoes_copia_dados = 0;
    total_writebacks = 0;
    total_faltas = 0;
    quadros_fixos_atuais = 0;
    max_quadros_fixos = 0;
    for (i = 0; i < 16; i++) {
        int_tipo[i] = 0;
    }

    quadros_inicializa();
    inicializa_kernel_pt();
    configura_programas();
    so_configura_escalonador(POLITICA, QUANTUM, INTERVALO);

    cria_processo_do_programa(0, 0, PRIORIDADE_PADRAO);
    pid_init = processos[0].pid;
    fila_retira();
    processo_atual = 0;
    muda_estado(0, EXECUTANDO);
    restaura_quadro(0, quadro_boot);
}
