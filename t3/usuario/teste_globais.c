#define SYS_ESCREVE 1
#define SYS_MATA_PROC 3
int so_chama(int num, int a1, int a2, int a3, int a4);
int contador;
char *msg = "GLOB";
void main(void)
{
    int i;
    contador = contador + 1;
    for (i = 0; i < 4; i++) so_chama(SYS_ESCREVE, msg[i], 0, 0, 0);
    so_chama(SYS_ESCREVE, '0' + contador, 0, 0, 0);
    so_chama(SYS_ESCREVE, ' ', 0, 0, 0);
    so_chama(SYS_MATA_PROC, -1, 0, 0, 0);
    for (;;) {}
}
