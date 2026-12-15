#define SYS_ESCREVE 1
#define SYS_CRIA_PROC 2
#define SYS_MATA_PROC 3
#define SYS_ESPERA_PROC 4

int so_chama(int num, int a1, int a2, int a3, int a4);

void escreve(char *s)
{
    while (*s != 0) {
        so_chama(SYS_ESCREVE, *s, 0, 0, 0);
        s = s + 1;
    }
}

int cria_e_espera(int programa)
{
    int pid;

    pid = so_chama(SYS_CRIA_PROC, programa, 0, 0, 0);
    if (pid < 0) {
        escreve("ERRO cria\n");
        return -1;
    }
    so_chama(SYS_ESPERA_PROC, pid, 0, 0, 0);
    return pid;
}

void main(void)
{
    escreve("SEG\n");
    cria_e_espera(2);
    cria_e_espera(3);
    cria_e_espera(4);
    cria_e_espera(1);
    escreve("\nFIM\n");
    so_chama(SYS_MATA_PROC, -1, 0, 0, 0);
    for (;;) {
    }
}
