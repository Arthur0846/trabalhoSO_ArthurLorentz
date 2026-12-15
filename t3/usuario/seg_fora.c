#define SYS_ESCREVE 1
#define SYS_MATA_PROC 3

int so_chama(int num, int a1, int a2, int a3, int a4);

void main(void)
{
    int *alem;

    so_chama(SYS_ESCREVE, 'E', 0, 0, 0);
    alem = (int *) 0x4000;
    *alem = 1;
    so_chama(SYS_ESCREVE, '!', 0, 0, 0);
    so_chama(SYS_MATA_PROC, -1, 0, 0, 0);
    for (;;) {
    }
}
