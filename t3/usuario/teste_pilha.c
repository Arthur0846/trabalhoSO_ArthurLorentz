#define SYS_ESCREVE 1
#define SYS_MATA_PROC 3

int so_chama(int num, int a1, int a2, int a3, int a4);

void escreve_hex(int valor)
{
    int deslocamento;
    int digito;
    int caractere;

    for (deslocamento = 12; deslocamento >= 0; deslocamento = deslocamento - 4) {
        digito = (valor >> deslocamento) & 15;
        if (digito < 10) {
            caractere = '0' + digito;
        } else {
            caractere = 'A' + digito - 10;
        }
        so_chama(SYS_ESCREVE, caractere, 0, 0, 0);
    }
}

void main(void)
{
    int local;
    int *ponteiro;

    ponteiro = &local;
    escreve_hex((int) ponteiro);
    so_chama(SYS_ESCREVE, ' ', 0, 0, 0);
    *ponteiro = 0x04D2;
    escreve_hex(*ponteiro);
    so_chama(SYS_ESCREVE, '\n', 0, 0, 0);
    so_chama(SYS_MATA_PROC, -1, 0, 0, 0);
    for (;;) {
    }
}
