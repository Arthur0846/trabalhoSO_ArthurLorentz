function hexadecimal(s, i, c, n, v) {
    v = 0
    for (i = 1; i <= length(s); i++) {
        c = toupper(substr(s, i, 1))
        n = index("0123456789ABCDEF", c) - 1
        if (n < 0) return -1
        v = v * 16 + n
    }
    return v
}

function emite(    p, inicio, fim) {
    inicio = minimo
    fim = maximo
    if (quantidade == 0) {
        inicio = -1
        fim = -1
    } else {
        for (p = inicio; p <= fim; p++) {
            if (!paginas[p]) {
                print "registros D em paginas nao contiguas" > "/dev/stderr"
                exit 1
            }
        }
    }
    printf "#define PROG%d_DADOS_PAG_INI %d\n", arquivo_atual, inicio
    printf "#define PROG%d_DADOS_PAG_FIM %d\n", arquivo_atual, fim
    delete paginas
    quantidade = 0
}

FNR == 1 {
    if (NR > 1) {
        emite()
        arquivo_atual++
    }
}

$1 == "D" {
    endereco = hexadecimal($2)
    if (endereco < 0 || endereco > 65535) {
        print "endereco D invalido" > "/dev/stderr"
        exit 1
    }
    pagina = int(endereco / 512)
    if (pagina >= 128) {
        print "endereco D fora do espaco virtual" > "/dev/stderr"
        exit 1
    }
    paginas[pagina] = 1
    if (quantidade == 0 || pagina < minimo) minimo = pagina
    if (quantidade == 0 || pagina > maximo) maximo = pagina
    quantidade++
}

END {
    if (NR > 0) emite()
}
