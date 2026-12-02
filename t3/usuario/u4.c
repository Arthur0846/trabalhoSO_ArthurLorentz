#define SYS_ESCREVE 1
#define SYS_MATA_PROC 3

int so_chama(int num, int a1, int a2, int a3, int a4);

int gira(int n)
{
    int i;
    int s;
    s = 0;
    for (i = 0; i < n; i++) {
        s = s + i;
    }
    return s;
}

int quente1(int x)
{
    int a;
    a = gira(40);
    a = a + x * 3 + 7;
    if ((a & 1) == 0) {
        a = a + 5;
    } else {
        a = a + 9;
    }
    a = a + gira(30);
    return a & 255;
}

int quente2(int x)
{
    int b;
    b = gira(40);
    b = b + x * 5 + 11;
    if ((b & 2) == 0) {
        b = b + 3;
    } else {
        b = b + 13;
    }
    b = b + gira(30);
    return b & 255;
}

int fria1(int x)
{
    int c;
    c = gira(20);
    c = c + x + 17;
    c = c + gira(20);
    c = c + x * 2 + 19;
    c = c + gira(20);
    c = c + x * 3 + 23;
    return c & 255;
}

int fria2(int x)
{
    int d;
    d = gira(20);
    d = d + x + 29;
    d = d + gira(20);
    d = d + x * 2 + 31;
    d = d + gira(20);
    d = d + x * 3 + 37;
    return d & 255;
}

int fria3(int x)
{
    int e;
    e = gira(20);
    e = e + x + 41;
    e = e + gira(20);
    e = e + x * 2 + 43;
    e = e + gira(20);
    e = e + x * 3 + 47;
    return e & 255;
}

int fria4(int x)
{
    int f;
    f = gira(20);
    f = f + x + 53;
    f = f + gira(20);
    f = f + x * 2 + 59;
    f = f + gira(20);
    f = f + x * 3 + 61;
    return f & 255;
}

void main(void)
{
    int k;
    int acc;

    acc = 0;
    for (k = 0; k < 24; k++) {
        acc = acc + quente1(k);
        acc = acc + quente2(k);
        if ((k % 4) == 0) {
            acc = acc + fria1(k);
            acc = acc + fria2(k);
            acc = acc + fria3(k);
            acc = acc + fria4(k);
        }
    }

    so_chama(SYS_ESCREVE, 'U', 0, 0, 0);
    so_chama(SYS_ESCREVE, '0' + (acc % 10), 0, 0, 0);
    so_chama(SYS_ESCREVE, '\n', 0, 0, 0);
    so_chama(SYS_MATA_PROC, -1, 0, 0, 0);
    for (;;) {
    }
}
