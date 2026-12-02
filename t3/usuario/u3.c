#define SYS_ESCREVE 1
#define SYS_MATA_PROC 3

int so_chama(int num, int a1, int a2, int a3, int a4);

void main(void)
{
    int *p;
    so_chama(SYS_ESCREVE, 'F', 0, 0, 0);
    p = (int *) 0x7E00;
    so_chama(SYS_ESCREVE, '0' + (*p & 7), 0, 0, 0);
    so_chama(SYS_ESCREVE, '!', 0, 0, 0);
    so_chama(SYS_MATA_PROC, -1, 0, 0, 0);
    for (;;) {
    }
}
