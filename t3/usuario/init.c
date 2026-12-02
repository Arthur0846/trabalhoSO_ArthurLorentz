#define SYS_LE          0
#define SYS_ESCREVE     1
#define SYS_CRIA_PROC   2
#define SYS_MATA_PROC   3
#define SYS_ESPERA_PROC 4

int so_chama(int num, int a1, int a2, int a3, int a4);

void escreve(char *s)
{
    while (*s != 0) {
        so_chama(SYS_ESCREVE, *s, 0, 0, 0);
        s = s + 1;
    }
}

void escreve_num(int v)
{
    int buf[6];
    int i;
    if (v < 0) {
        so_chama(SYS_ESCREVE, '-', 0, 0, 0);
        v = -v;
    }
    if (v == 0) {
        so_chama(SYS_ESCREVE, '0', 0, 0, 0);
        return;
    }
    i = 0;
    while (v > 0) {
        buf[i] = '0' + v % 10;
        v = v / 10;
        i = i + 1;
    }
    while (i > 0) {
        i = i - 1;
        so_chama(SYS_ESCREVE, buf[i], 0, 0, 0);
    }
}

void main(void)
{
    int p1;
    int p2;
    int r;

    escreve("T3I\n");

    p1 = so_chama(SYS_CRIA_PROC, 1, 0, 0, 0);
    p2 = so_chama(SYS_CRIA_PROC, 1, 0, 0, 0);
    escreve("p1=");
    escreve_num(p1);
    escreve(" p2=");
    escreve_num(p2);
    so_chama(SYS_ESCREVE, '\n', 0, 0, 0);
    r = so_chama(SYS_ESPERA_PROC, p1, 0, 0, 0);
    r = so_chama(SYS_ESPERA_PROC, p2, 0, 0, 0);

    p1 = so_chama(SYS_CRIA_PROC, 2, 0, 0, 0);
    so_chama(SYS_ESPERA_PROC, p1, 0, 0, 0);

    p1 = so_chama(SYS_CRIA_PROC, 3, 0, 0, 0);
    so_chama(SYS_ESPERA_PROC, p1, 0, 0, 0);

    p1 = so_chama(SYS_CRIA_PROC, 4, 0, 0, 0);
    so_chama(SYS_ESPERA_PROC, p1, 0, 0, 0);

    escreve("FIM\n");
    so_chama(SYS_MATA_PROC, -1, 0, 0, 0);
    for (;;) {
    }
}
