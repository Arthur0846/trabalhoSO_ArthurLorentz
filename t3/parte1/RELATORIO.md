# T3 — Parte I: carregamento completo e isolamento por paginação

Esta versão separada compila o mesmo kernel com `CARGA_TOTAL=1`.

## Comportamento

- Todas as páginas de código são carregadas na criação do processo.
- As entradas `0..n_cod-1` são somente leitura.
- Os dados `.data`/`.rodata` e as duas páginas fixas de dados/pilha são carregados na criação.
- O mesmo binário pode gerar várias instâncias com espaços virtuais independentes.
- Ausência de páginas ou escrita em código gera exceção e termina o processo.
- O gerenciador de quadros continua ativo para permitir reutilização após `SO_MATA_PROC`.

## Resultado da validação

Com o runner headless e o conjunto de testes existente, a execução terminou com:

```text
T3I
A1 A1 p1=2 p2=3
W
EXCECAO v1 pid=4 ip=106
F
EXCECAO v5 pid=5 ip=122
U8
FIM
```

A sequência `A1 A1` confirma que cada instância iniciou com seu próprio contador em zero; `p1=2` e `p2=3` são os PIDs retornados por `SO_CRIA_PROC`.

O relatório do SO registrou `faltas_atendidas=0` e `substituicoes=0`: toda página legítima de código estava presente antes da execução. Os únicos eventos `v5` foram a leitura ilegal do teste `u3`; a escrita em código também foi detectada pelo vetor `v1`.

## Compilação

```sh
cd t3/parte1
make clean
make
make run
```

Para execução automatizada, compile o headless runner do diretório `t3/` e use os artefatos desta versão:

```sh
cd ../
gcc -std=gnu11 -Wall -Wextra -g -I../simulador_completo/src -o parte1/run_headless \
    run_headless.c ../simulador_completo/src/cpu.c \
    ../simulador_completo/src/dispositivos.c \
    ../simulador_completo/src/instrucao.c ../simulador_completo/src/objeto.c \
    ../simulador_completo/src/memoria.c
./parte1/run_headless parte1/build/kernel.mob -D parte1/build/disco.img -n 5000000
```
