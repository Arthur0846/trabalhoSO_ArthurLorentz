# Trabalho de Sistemas Operacionais 2026/2

## T1 — Número aleatório em assembly Mancha

Programa em linguagem de montagem do processador Mancha que gera um número
aleatório de 16 bits e o imprime em 4 dígitos hexadecimais a cada execução
(ex.: `BF6D`).

### Arquivos

- `T1/aleatorio.asm` — código-fonte
- `T1/aleatorio.mob` — código objeto montado (é o que o simulador executa)

### Como executar

O montador e o simulador do Mancha ficam no projeto `simulador_completo/`,
que **não** faz parte deste repositório. Com ele em mãos, compile uma vez:

```sh
cd simulador_completo
make
```

Depois aponte o simulador para o `.mob` deste repositório (o programa já vem
montado). Troque `CAMINHO` pelo local onde você clonou este repositório:

```sh
./bin/simulador CAMINHO/T1/aleatorio.mob
```

Para regerar o `.mob` a partir do `.asm` (opcional):

```sh
./bin/montador CAMINHO/T1/aleatorio.asm -o CAMINHO/T1/aleatorio.mob
```

Requer terminal de pelo menos 90 colunas x 36 linhas. No simulador, `C`
executa e `F` sai.

### Como funciona

Lê o contador do relógio (portas `0x20`/`0x21`) como semente e aplica
`x = (x * 25173 + 13849) mod 65536`; imprime o resultado em hexadecimal.

## T2 — Sistema Operacional de Processos sobre o Mancha

Mini SO para o processador Mancha, com multiprogramação, cinco chamadas de
sistema, bloqueio de E/S, espera pela morte de processos, escalonamento
circular e por prioridade, preempção e métricas de execução. O código está em
`t2/`; os binários são gerados pelo `make`. As decisões de projeto, as
configurações testadas e os resultados estão em
[`t2/RELATORIO.md`](t2/RELATORIO.md).

### Dependências

O `Makefile` do T2 espera `bios_mancha/`, `compilador_c/` e
`simulador_completo/` na raiz deste repositório, ao lado de `t2/`. Essas pastas
fazem parte do projeto Mancha fornecido e não são versionadas aqui.

O build usa `gcc` para recompilar o `mcc` localmente (o binário original exige
GLIBC 2.38) e copia `montador` e `simulador` para `t2/build/tools/`. Nenhum
arquivo dos diretórios originais é alterado.

### Como compilar

```sh
cd t2
make
```

O comando gera localmente seis binários de execução. Os arquivos `.mob` são artefatos gerados e não são versionados:

- `parte1/t2p1.mob` — processos e multiprogramação;
- `parte2/t2p2.mob` — bloqueio de E/S e `SO_ESPERA_PROC`;
- `parte3/t2.mob` — escalonadores e métricas;
- `parte3/t2ex.mob` — exceções em processos filhos;
- `parte3/t2initex.mob` — exceção no processo init;
- `parte3/t2vivos.mob` — processos vivos no relatório final.

Os arquivos intermediários e os binários de experimento ficam em `t2/build/`, que não faz parte da entrega. Os seis arquivos `.mob` listados acima também são gerados localmente e ignorados pelo Git.

### Como executar

A partir de `t2/`:

```sh
build/tools/simulador parte1/t2p1.mob
build/tools/simulador parte2/t2p2.mob
build/tools/simulador parte3/t2.mob
```

No simulador, use `D0` e depois `C` para executar; `F` sai. O terminal precisa
ter pelo menos 90 colunas por 36 linhas. Para a parte II, depois de `D0` e `C`,
digite `Eab` e Enter para enfileirar dois caracteres e desbloquear os dois
leitores.

Se precisar de mais linhas no console, `make simulador-largo` gera
`build/simulador_largo` com 60 linhas; nesse caso use
`TERM=xterm-256color COLUMNS=120 LINES=50` (necessário no WSL/Linux).

As saídas esperadas e os pontos que variam entre execuções estão em:

- `t2/parte1/SAIDA_ESPERADA.txt`
- `t2/parte2/SAIDA_ESPERADA.txt`
- `t2/parte3/SAIDA_ESPERADA.txt`

As evidências usadas no relatório ficam em `t2/parte1/resultados/`,
`t2/parte2/resultados/` e `t2/parte3/resultados/`.

Para gerar as configurações da parte III e os testes auxiliares:

```sh
make run-rr-q4
make run-prio-q4
make run-p1
make run-p2
make run-excecoes
make run-init-excecao
make run-vivos
```

Os binários de experimento ficam em `t2/build/exp/` e podem ser executados
com o mesmo simulador, por exemplo:

```sh
build/tools/simulador build/exp/out-P0-Q4-I4000-C2.mob
```

### Limpeza

```sh
cd t2
make clean       # remove apenas build/
make distclean   # remove build/ e os seis binários entregues
```

Não use o `make clean` da raiz do projeto Mancha, pois ele também apaga os
`.mob` dos exemplos originais.

## T3 — Paginação e processos de usuário

Sistema operacional para o Mancha com processos de usuário, espaços virtuais independentes iniciados em `0`, proteção de memória, carregamento sob demanda de páginas de código e substituição de páginas FIFO ou LRU por envelhecimento. O código, os programas de teste e os resultados ficam em `t3/`.

O relatório de implementação, experimentos e métricas está em [`t3/RELATORIO.md`](t3/RELATORIO.md), com versão PDF em [`t3/RELATORIO_T3.pdf`](t3/RELATORIO_T3.pdf). A variante de carga completa da Parte I tem Makefile, relatório e saída esperada próprios em `t3/parte1/`. Os registros de execução usados para validar o cenário funcional e comparar configurações ficam em `t3/resultados/`.

### Estrutura

- `t3/src/kernel.c` e `t3/src/ponte.asm` — kernel, paginação, proteção, interrupções, chamadas de sistema e escalonamento;
- `t3/usuario/` — processo inicial e programas de usuário usados nos testes de isolamento, proteção e localidade de páginas;
- `t3/Makefile` — compilação da versão principal, com paginação sob demanda;
- `t3/parte1/` — compilação separada com carga completa das páginas de código;
- `t3/run_headless.c` — executor sem interface gráfica usado para coletar métricas;
- `t3/resultados/` — saída funcional e matriz de experimentos FIFO/LRU;
- `t3/build/` — arquivos gerados durante a compilação; não faz parte da entrega.

### Dependências

Os Makefiles esperam `bios_mancha/`, `compilador_c/` e `simulador_completo/` na raiz do repositório, além de `gcc` e `make`. A execução interativa usa `ncurses`. Essas pastas do projeto Mancha são dependências externas ao trabalho versionado; os fontes originais não são alterados.

Para compilar o T2 e o T3, disponibilize `bios_mancha/`, `compilador_c/` e
`simulador_completo/` na raiz deste repositório. Se os fontes estiverem em
outro diretório, é possível criar links simbólicos a partir da raiz:

```sh
MANCHA="/caminho/para/mancha"
ln -s "$MANCHA/bios_mancha" bios_mancha
ln -s "$MANCHA/compilador_c" compilador_c
ln -s "$MANCHA/simulador_completo" simulador_completo
```

### Como compilar e executar a versão principal

A partir da raiz deste repositório:

```sh
cd t3
make SUBST=0 QUADROS=14
make run
```

- `SUBST=0` seleciona FIFO; `SUBST=1` seleciona LRU por envelhecimento. O padrão é FIFO (`0`).
- `QUADROS=N` define o limite de quadros físicos disponíveis aos processos de usuário; `QUADROS=0` usa o máximo configurado de 64.
- `make run` inicia o simulador interativo com o kernel e a imagem de disco gerados em `build/`.

Cada mudança nos parâmetros deve ser recompilada antes da execução, pois eles são incorporados ao kernel durante o build. Para remover os arquivos gerados, use `make clean` dentro de `t3/`.

### Como reproduzir a variante da Parte I

A variante em `t3/parte1/` usa carga completa (`CARGA_TOTAL=1`) e tem build separado. A partir da raiz:

```sh
cd t3/parte1
make
make run
```

A saída esperada está em `SAIDA_ESPERADA.txt`. Os artefatos podem ser removidos com `make clean` dentro de `t3/parte1/`.

### Coleta de métricas sem interface

Para executar o cenário padrão sem `ncurses` e obter as métricas do sistema, compile primeiro o kernel e a imagem de disco. Ainda dentro de `t3/`, compile o executor headless e rode-o:

```sh
make SUBST=0 QUADROS=14

gcc -std=gnu11 -Wall -Wextra -g -I../simulador_completo/src -o build/run_headless \
    run_headless.c ../simulador_completo/src/cpu.c ../simulador_completo/src/dispositivos.c \
    ../simulador_completo/src/instrucao.c ../simulador_completo/src/objeto.c \
    ../simulador_completo/src/memoria.c

./build/run_headless build/kernel.mob -D build/disco.img -n 5000000
```

Para comparar as políticas, repita a compilação e a execução com `SUBST=1` para LRU e com os limites de quadros desejados. Os resultados registrados e a análise da comparação estão em `t3/resultados/MATRIZ_FIFO_LRU.txt` e no relatório.
