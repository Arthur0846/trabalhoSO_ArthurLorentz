#define SYS_ESCREVE 1
#define SYS_MATA_PROC 3

int so_chama(int num, int a1, int a2, int a3, int a4);

int desce(int n)
{
    int enchimento[16];
    enchimento[0] = n;
    if (n > 0) {
        return desce(n - 1) + enchimento[0];
    }
    return 0;
}

void main(void)
{
    int r;
    so_chama(SYS_ESCREVE, 'S', 0, 0, 0);
    r = desce(200);
    so_chama(SYS_ESCREVE, '0' + (r & 7), 0, 0, 0);
    so_chama(SYS_ESCREVE, '!', 0, 0, 0);
    so_chama(SYS_MATA_PROC, -1, 0, 0, 0);
    for (;;) {
    }
}