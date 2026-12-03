# T2 -- Sistema Operacional de Processos sobre o Mancha

Relatório de execuções. Todo o código do trabalho está em `t2/`; nenhum
fonte original do Mancha (`bios_mancha/`, `compilador_c/`,
`simulador_completo/`) foi alterado, e os três binários originais foram
restaurados byte a byte com o modo `666` do zip. Para trabalhar nesta máquina,
o `Makefile` cria ferramentas locais descartáveis em
`build/tools/`: o `mcc` é recompilado dos fontes originais e o `montador` e o
`simulador` são copiados dos binários originais, recebendo permissão de
execução apenas nas cópias. O `mcc` do pacote exige `GLIBC_2.38` e esta
máquina tem `GLIBC_2.35`; por isso ele é recompilado localmente. Nada em
`compilador_c/bin/` ou `simulador_completo/bin/` é escrito. Instruções exatas
na seção 6.

**Organização de `t2/`.** O kernel é único e incremental (as partes I--III
constroem o mesmo `kernel.c`), então as fontes do SO existem uma única vez, em
`src/`; o que muda por parte é o programa de usuário (em `usuario/`) e os
binários e evidências, que ficam em `parte1/`, `parte2/` e `parte3/`:

```
t2/
  Makefile            tudo se faz daqui (make, make run-*, make clean, make distclean)
  RELATORIO.md        este arquivo
  src/                o SO: kernel.c (C) e ponte.asm (assembly)
  usuario/            programas de usuario: cargas e testes de cada parte
  parte1/ parte2/ parte3/
    *.mob             binario gerado por `make` (nao versionado)
    SAIDA_ESPERADA.txt  o que o binario deve imprimir
    resultados/       evidencias (saidas das execucoes)
  build/              GERADO e descartavel (config.h, .asm, experimentos, tools/); nao entregue
  historico/parte2/   fontes ao final da parte II; nao participam do build
```

| Parte                             | Programa de usuário                                                                                                     | Binário                                                        | Evidência                                                                   |
| --------------------------------- | ------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------------------- | ---------------------------------------------------------------------------- |
| I -- processos/multiprogramação | `usuario/teste_parte1.c`                                                                                               | `parte1/t2p1.mob`                                             | `parte1/resultados/t2p1.txt`                                               |
| II -- bloqueio e E/S              | `usuario/teste_parte2.c`                                                                                               | `parte2/t2p2.mob`                                             | `parte2/resultados/t2p2.txt`                                               |
| III -- escalonadores/exceções   | `usuario/usuario.c`, `usuario/usuario_excecoes.c`, `usuario/usuario_init_excecao.c` e rotinas em `usuario/*.asm` | `parte3/t2.mob`, `parte3/t2ex.mob`, `parte3/t2initex.mob` | `parte3/resultados/t2.txt`, `t2ex.txt`, `t2initex.txt` e `out-*.txt` |

Em cada `parteN/` há um `SAIDA_ESPERADA.txt` com as saídas determinísticas
e os pontos variáveis de cada binário, para conferir as execuções.

Os binários de experimento da parte III (`out-*.mob`) **não são entregues**:
são regeneráveis com `make run-*` e ficam em `build/exp/` (o `make clean`
apaga `build/` inteiro). O que se guarda como evidência é a saída `.txt` de
cada execução, em `parte3/resultados/`.

`historico/parte2/` guarda as fontes (kernel, ponte, usuário e Makefile) como
estavam ao final da parte II, para comparação. Esse diretório não participa do
build nem da entrega; a versão final é `src/` + `usuario/`.

## 1. Descrição do projeto

Foi implementado um mini SO para o processador Mancha, dividido nas tres
partes do trabalho:

- **Parte I -- processos e multiprogramação:** tipo `struct Processo`, tabela
  `processos[N_PROCESSOS]`, variável `processo_atual` (com suporte a nenhum
  processo, valor `-1`), `salva_quadro`/`restaura_quadro` (quadro de 16
  palavras), `so_escalona`, criação (`SO_CRIA_PROC`) e morte
  (`SO_MATA_PROC`) de processos. O `pid` é um número de série monótono
  (`proximo_pid`); a entrada na tabela pode ser reaproveitada por outro
  processo, o `pid` não.
- **Parte II -- bloqueio e E/S sem espera ocupada:** `SO_LE` bloqueia o
  processo se a console não tem entrada; `so_trata_pendencias` (chamada a
  cada interrupção do relógio) desbloqueia e entrega o caractere em
  `r0`. `SO_ESPERA_PROC` bloqueia o chamador ate o processo alvo morrer,
  retornando erro (`-1`) para pid inexistente ou para o próprio pid.
- **Parte III -- escalonadores preemptivos:** circular (fila FIFO, quantum
  em interrupcoes do relógio, processo preemptado vai ao fim da fila) e por
  prioridade (`prio = (prio + t_exec/t_quantum)/2` em ponto fixo, prioridade
  inicial recebida como parâmetro por `so_cria_proc`; `SO_CRIA_PROC` e o
  init passam o default 0,5, menor valor = maior prioridade). Métricas no fim
  da execução.

A ponte `ponte.asm` cuida do que o C do `mcc` não expõe: acesso a porta
(`outb` para programar o relógio e o controlador de interrupções, `in` para ler o contador 0x20), a
instalação dos vetores de exceção e de console, os trampolins
exceção/console/relógio e o primeiro `rete`. O restante (tabela de
processos, escalonador, chamadas de sistema, relatório) é C.

**Medição de tempo:** os tempos são contados em ticks do relógio e convertidos
para instruções multiplicando pelo intervalo configurado (`kernel_tempo`). A
resolução efetiva é, portanto, o intervalo do relógio (1000, 2000 ou 4000
instruções). A ponte expõe a leitura do contador da porta 0x20
(`_f_le_contador_relogio`) e o kernel contém o auxiliar `tempo_instrucoes()`
para uma resolução de 1 instrução, mas esse auxiliar não está integrado aos
acumuladores de métricas, que usam `int` de 16 bits; o relatório usa a medição
por ticks.

Não há `ei` na ponte, e não é preciso: o quadro de cada processo é montado
zerado, de modo que o `sr` do usuário nasce com `S=0`, `I=0` e `D=0` — as
interrupções externas já estão habilitadas quando o processo entra em
execução, e é por isso que um `outb` feito pelo processo gera a exceção 2
(instrução privilegiada) em vez de escrever na porta. Dentro do kernel o
bit `D` fica em 1 (a CPU o liga sozinha a cada interrupção) e é restaurado
pelo `rete` a partir do quadro do processo, então o SO nunca precisa
religar interrupções à mão.

### Métricas coletadas

O relatório registra os processos criados; tempo total e ocioso; interrupções
por tipo; preempções totais; e, para cada processo, tempo de retorno,
preempções, entradas em cada estado, tempo total em execução/pronto/bloqueado
e resposta média. Todos os tempos são medidos em instruções, com resolução
de um tick do relógio. Esses campos são registrados no relatório do SO; as
saídas completas por execução e PID estão preservadas nos arquivos `.txt` de
`parte1/resultados/`, `parte2/resultados/` e `parte3/resultados/`. As tabelas
deste relatório comparam configurações selecionadas e os logs guardam os
registros completos.

### Decisões de projeto

- **Cinco chamadas de sistema implementadas** (`SO_LE`, `SO_ESCREVE`, `SO_CRIA_PROC`, `SO_MATA_PROC`, `SO_ESPERA_PROC`). A política de escalonamento, o quantum e o intervalo do relógio são fixados em tempo de compilação em `build/config.h`. O `Makefile` gera o `config.h` e recompila `src/kernel.c` e `usuario/usuario.c`, de modo que **uma execução = uma configuração**.
- **Intervalo do relógio como fonte única:** o kernel programa o relógio com
  `programa_relogio(INTERVALO)` dentro de `inicializa()`, usando o mesmo
  `INTERVALO` que o relatório declara. Não há valor duplicado no `.asm`.
- **Unidade de tempo:** as métricas são expressas em instruções medidas pelo
  relógio". O SO conta ticks de interrupção e converte para instruções
  multiplicando pelo intervalo configurado; a resolução publicada é o próprio
  intervalo (1000, 2000 ou 4000 instruções), não 1 instrução. O auxiliar
  `tempo_instrucoes()` (leitura do contador da porta 0x20) existe no kernel,
  mas não é usado pelas métricas por processo.
- **SO_ESCREVE nunca bloqueia:** a console do Mancha está sempre pronta para
  saída (bit0 do registrador de estado, porta `0x02`, é sempre 1 e a escrita
  nunca falha). Somente `SO_LE` bloqueia.
- **Pilha do kernel × `pilha_sistema`:** todo quadro do vetor da BIOS tem
  `sp` fixo (`pilha_sistema`, 0xF000) e a CPU reescreve `sp` para lá a cada
  interrupção ou `trap` — nada que precise sobreviver a um `rete` pode morar
  nessa área. Por isso o kernel roda em `pilha_nucleo` (0xE000), onde o
  `_start` da BIOS já o deixa antes de qualquer `call`, e o contexto de cada
  processo fica na tabela (`processos[slot].quadro`), nunca na pilha. Durante
  um atendimento, o trampolim usa só a região entre `pilha_nucleo` e
  `pilha_sistema`; o `rete` final lê o quadro do processo escolhido de volta
  no endereço fixo, escrito por `restaura_quadro`. As pilhas dos processos
  são um vetor global (`pilhas[]`), uma por entrada da tabela, então
  processos diferentes nunca compartilham memória de pilha.
- **Quadro do processo = 16 palavras zeradas, menos `sp` e `ip`:** o `sr`
  do usuário fica `0` (`S=0`, `I=0`, `D=0`), garantindo o modo usuário, e o
  `sp`/`ip` apontam para a pilha e o ponto de entrada do processo. O
  endereço de retorno deixado na pilha é `0`: um programa de usuário que
  retornasse saltaria para o vetor de interrupções (que não é código
  executável) e morreria por exceção; os programas entregues terminam em
  laço infinito, como nos exemplos da BIOS, então esse endereço nunca é
  usado.
- **Contagem de preempções:** `pre` conta cada quantum expirado, conforme a
  regra operacional adotada (o processo volta ao fim da fila),
  mesmo quando ele é o único processo pronto e acaba selecionado de novo.
  `E` conta quantas vezes o processo entrou em execução; as duas métricas
  não são intercambiáveis.
- **Biblioteca C do mcc não adaptada:** a integração não foi feita por três
  motivos. (1) O `runtime.asm` instala o quadro 0 e chama `main`, o que conflita
  com o boot do SO, que cria o init. (2) As primitivas `mancha_out`,
  `mancha_in` e `mancha_halt` usam `out`/`in`/`halt` diretamente; a CPU recusa
  `in`/`out` com `I=0`, que é o modo usado pelos processos. (3) Seria necessária
  uma variante do runtime com entrada `_start` própria e essas primitivas
  roteadas para o `trap 7`. Os programas entregues já chamam o SO pela ponte
  `so_chama`, de modo que todas as saídas de console passam pelas chamadas de
  sistema.


## 2. Configurações avaliadas

Cada linha é um binario `out-P<politica>-Q<quantum>-I<intervalo>-C<carga>.mob`.

| Parametro | Valores                                                                                                                                                                     |
| --------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| política | 0 = circular, 1 = prioridade                                                                                                                                                |
| quantum   | 1, 2, 4, 8, 16 (em interrupcoes do relógio)                                                                                                                                |
| intervalo | 1000, 2000, 4000 (instruções por tick)                                                                                                                                    |
| carga     | 0 = 1 CPU-bound, 1 = 1 bloqueante, 2 = 1 misto, 3 = 1 leitor de console, 4 = 4 CPU-bound iguais, 5 = 4 CPU-bound de cargas dif., 6 = puro + bloqueante + misto concorrentes |

Alvos do `Makefile` (exemplos): `make run-rr-q4`, `make run-prio-q4`,
`make run-rr-q1`, `make run-rr-q16`, `make run-i1000`,
`make run-conc-rr-q4`, `make run-conc-prio-q4`, `make run-hetr-rr-q4`,
`make run-hetr-prio-q4`, `make run-mix-rr-i1000`, `make run-mix-prio-i1000`,
`make run-cpu-i1000`, `make run-cpu-i2000`, `make run-cpu-i4000`.
Saídas completas em `parte3/resultados/`.

> `make clean && make` gera o `parte3/t2.mob` com a configuração padrão do
> `Makefile`: **POLITICA 0, QUANTUM 4, CARGA 2, INTERVALO 4000** -- a
> mesma do `build/exp/out-P0-Q4-I4000-C2.mob` usado como referencia neste
> relatório (regeneravel com `make run-rr-q4`).

## 3. Resultados

Os números abaixo foram medidos com o build atual deste repositório. Como o
tempo é contado em ticks, diferenças de ±1 tick (1000/2000/4000 instruções)
podem aparecer com outra versão de `mcc`/montador; as conclusões comparativas
não dependem dessas flutuações.

### 3.1 Efeito do quantum (circular, carga mista C2, intervalo 4000)

| Q | SO t (instr) | ocioso | preempções | IRQ relógio | syscalls | console/exceções | entradas de p2 | passos do simulador |
|--:|-------------:|-------:|-----------:|------------:|---------:|-----------------:|---------------:|-------------------:|
| 1 | 396000 | 0 | 99 | 99 | 36 | 0/0 | 97 | 499513 |
| 2 | 260000 | 0 | 29 | 65 | 36 | 0/0 | 34 | 361393 |
| 4 | 228000 | 0 | 11 | 57 | 36 | 0/0 | 18 | 329252 |
| 8 | 208000 | 0 | 5 | 52 | 36 | 0/0 | 10 | 311801 |
| 16 | 204000 | 0 | 0 | 51 | 36 | 0/0 | 7 | 305529 |

Os vetores foram v7 (syscall) e v10 (relógio); não houve console ou exceções.
Quantum menor aumenta expirações e entradas em execução. Entradas em execução
não são a mesma métrica que preempções.

### 3.2 Efeito do intervalo do relógio (circular, Q=4, carga C2)

| Intervalo | SO t | ocioso | preempções | IRQ relógio | syscalls | PID 4: execução/pronto | passos do simulador |
|----------:|------:|-------:|-----------:|------------:|---------:|-----------------------:|-------------------:|
| 1000 | 414000 | 0 | 97 | 414 | 36 | 2000/2000 | 637344 |
| 2000 | 290000 | 0 | 29 | 145 | 36 | 4000/0 | 402251 |
| 4000 | 228000 | 0 | 11 | 57 | 36 | 0/4000 | 329252 |

A contagem por vetor foi v7=36 e v10 igual às IRQ indicadas; console e
exceções foram zero. A resolução dos tempos por processo é o intervalo. O
tratamento do relógio também consome instruções, então reduzir o intervalo
aumenta o número de interrupções e pode aumentar o tempo total.

### 3.3 Comparação entre políticas

**Carga C4: quatro processos CPU-bound iguais, Q=4 e I=4000.** Cada filho
executou 100000 instruções e sofreu seis preempções nas duas políticas. P0
(circular) terminou em 412000 (103 IRQ); P1 (prioridade), em 424000 (106 IRQ).
Ambas registraram cinco processos, 24 preempções globais, 21 syscalls, zero
ociosidade, console e exceções.

**Carga C4 com Q=1:** P0 registrou 784000 instruções, 196 preempções, 196 IRQ,
21 syscalls e 865472 passos; P1, 868000, 217, 217, 21 e 949051,
respectivamente.

**Carga C5 heterogênea, Q=4 e I=4000.** Resumo global: P0 terminou em
384000 instruções, com 22 preempções, 96 IRQ e 21 syscalls; P1 terminou em
388000, com 22 preempções, 97 IRQ e 21 syscalls. Cada execução teve cinco
processos, nenhuma ociosidade, interrupção de console ou exceção. Os vetores
foram v7=21 e v10 igual às IRQ.

Métricas por processo (vida, execução, pronto, bloqueado, preempções,
resposta média e entradas em Exec/Pronto/Bloq; tempos em instruções):

- P0, PID 2: vida=72000, exec=16000, pronto=56000, bloq=0, pre=1, resposta=—, estados=2/2/0.
- P0, PID 3: vida=176000, exec=56000, pronto=120000, bloq=0, pre=3, resposta=—, estados=4/4/0.
- P0, PID 4: vida=276000, exec=104000, pronto=172000, bloq=0, pre=6, resposta=—, estados=7/7/0.
- P0, PID 5: vida=376000, exec=196000, pronto=180000, bloq=0, pre=12, resposta=—, estados=13/13/0.
- P0, init: vida=384000, exec=12000, pronto=96000, bloq=276000, pre=0, resposta=24000, estados=5/5/4.
- P1, PID 2: vida=72000, exec=16000, pronto=56000, bloq=0, pre=1, resposta=—, estados=2/2/0.
- P1, PID 3: vida=176000, exec=52000, pronto=124000, bloq=0, pre=3, resposta=—, estados=4/4/0.
- P1, PID 4: vida=276000, exec=100000, pronto=176000, bloq=0, pre=6, resposta=—, estados=7/7/0.
- P1, PID 5: vida=380000, exec=196000, pronto=184000, bloq=0, pre=12, resposta=—, estados=13/13/0.
- P1, init: vida=388000, exec=24000, pronto=0, bloq=364000, pre=0, resposta=0, estados=5/5/4.

**Carga C6 mista, Q=4.** Os campos dos PIDs 3 (bloqueante) e 4 (misto) são
vida/execução/pronto/bloqueado/resposta média, em instruções:

| I | Política | SO t | Processos | Preempções | IRQ relógio | Syscalls | Passos |
|--:|:--:|-----:|----------:|-----------:|------------:|---------:|------:|
| 1000 | P0 | 1160000 | 20 | 279 | 1160 | 82 | 1742154 |
| 1000 | P1 | 1203000 | 20 | 281 | 1203 | 82 | 1792800 |
| 4000 | P0 | 640000 | 20 | 33 | 160 | 82 | 870836 |
| 4000 | P1 | 628000 | 20 | 33 | 157 | 82 | 850452 |

Não houve ociosidade, console ou exceções; os vetores foram v7=82 e v10
igual às IRQ. Métricas por processo (vida/execução/pronto/bloqueado/resposta
média, em instruções):

- I=1000, P0: PID 3 = 158000/17000/69000/72000/7000; PID 4 = 1127000/542000/577000/8000/6000.
- I=1000, P1: PID 3 = 55000/27000/18000/10000/0; PID 4 = 1004000/558000/430000/16000/0.
- I=4000, P0: PID 3 = 464000/0/228000/236000/24000; PID 4 = 632000/316000/212000/104000/8000.
- I=4000, P1: PID 3 = 108000/40000/20000/48000/0; PID 4 = 576000/256000/312000/8000/12000.

A espera média em pronto dos filhos PIDs 5–20 foi 7187,5 (P0) e 1437,5
(P1) com I=1000; com I=4000, foi 20500 e 4500. A prioridade favoreceu
processos curtos/bloqueantes nesses casos; o efeito sobre o CPU-bound e o
tempo total depende da configuração.

### 3.4 Cargas

Configuração padrão: P0, Q=4, I=4000; C3 é interativa.

| Carga | Descrição | SO t | Ocioso | Processos | Preempções |
|---:|---|---:|---:|---:|---:|
| 0 | 1 CPU-bound | 104000 | 0 | 2 | 6 |
| 1 | 1 bloqueante | 44000 | 0 | 7 | 0 |
| 2 | 1 misto | 228000 | 0 | 8 | 11 |
| 3* | 1 leitor de console | 204000 | 196000 | 2 | 0 |
| 4 | 4 CPU-bound iguais | 412000 | 0 | 5 | 24 |
| 5 | 4 CPU-bound heterogêneos | 384000 | 0 | 5 | 22 |
| 6 | puro + bloqueante + misto | 640000 | 0 | 20 | 33 |

| Carga | IRQ relógio | Syscalls | Console | Exceções | Passos do simulador |
|---:|---:|---:|---:|---:|---:|
| 0 | 26 | 12 | 0 | 0 | 147934 |
| 1 | 11 | 32 | 0 | 0 | 136778 |
| 2 | 57 | 36 | 0 | 0 | 329252 |
| 3* | 51 | 15 | 1 | 0 | 250018 |
| 4 | 103 | 21 | 0 | 0 | 489843 |
| 5 | 96 | 21 | 0 | 0 | 462666 |
| 6 | 160 | 82 | 0 | 0 | 870836 |

* C3 depende do atraso até a entrada e não é determinística. Nesta execução,
vetores v7=15, v8=1 e v10=51. Nas demais linhas, v7 e v10 coincidem com
syscalls e IRQ; não houve interrupção de console nem exceções. Os outros
parâmetros e as saídas integrais por processo estão em
`parte3/resultados/out-*.txt`; os testes cobrem configurações selecionadas,
não o produto cartesiano completo.

### 3.5 Parte I e Parte II (testes dedicados)

**Parte I** (gerar com `make run-p1` e executar o binário conforme
`parte1/SAIDA_ESPERADA.txt`):

```
A pids: 2 3 4          <- pids monotonos (numero de serie)
B tabela: cheio(-1) n=7 <- 7 processos cabem; o 8o retorna -1
C erros: inexist=-1, auto=-1  <- espera de pid inexistente e do proprio pid
```

Relatório (tempos em múltiplos do intervalo de 4000; execução desta máquina):
```
ini p1
A pids: 2 3 4
B tabela: cheio(-1) n=7
C erros: inexist=-1, auto=-1
fim
=== RELATORIO DO SO ===
Intervalo do relogio: 4000 instrucoes/tick

Processos (tempos em instrucoes):
PID 2 | vida=4000 | exec=4000 | pronto=0 | bloq=0 | preempcoes=0 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/1/0
PID 3 | vida=4000 | exec=0 | pronto=4000 | bloq=0 | preempcoes=0 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/1/0
PID 4 | vida=4000 | exec=0 | pronto=4000 | bloq=0 | preempcoes=0 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/1/0
PID 5 | vida=96000 | exec=16000 | pronto=80000 | bloq=0 | preempcoes=1 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/2/0
PID 6 | vida=96000 | exec=16000 | pronto=80000 | bloq=0 | preempcoes=1 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/2/0
PID 7 | vida=100000 | exec=16000 | pronto=84000 | bloq=0 | preempcoes=1 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/2/0
PID 8 | vida=96000 | exec=16000 | pronto=80000 | bloq=0 | preempcoes=1 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/2/0
PID 9 | vida=96000 | exec=16000 | pronto=80000 | bloq=0 | preempcoes=1 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/2/0
PID 10 | vida=48000 | exec=16000 | pronto=32000 | bloq=0 | preempcoes=1 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/2/0
PID 11 | vida=44000 | exec=16000 | pronto=28000 | bloq=0 | preempcoes=1 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/2/0
PID 1 | vida=300000 | exec=184000 | pronto=112000 | bloq=4000 | preempcoes=10 | resp_media=0 | vezes(Exec/Pronto/Bloq)=14/14/3
```

*Nota: `SO t` é o tempo até o relatório; o total do simulador inclui boot e
impressão (437.707 instruções nesta execução). Os valores exatos podem variar
em ±1 tick conforme a versão do `mcc`/montador usada no build.*

**Parte II** (gerar com `make run-p2` e executar o binário conforme
`parte2/SAIDA_ESPERADA.txt`): dois processos leem a console e ficam
bloqueados; o SO roda o processo ocioso enquanto isso; a chegada de entrada
desbloqueia os dois (cada um imprime o caractere lido).
Depois de D0 e C, digitar `Eab` e Enter para enfileirar dois caracteres
imprimíveis e destravar os dois leitores. O comando `E` acrescenta uma
quebra de linha ao texto; `Ea` seguido de `Eb` faria o segundo leitor receber
a quebra de linha em vez de `b`.

```
espera vivo=0
le:le: [a]
 [b]
- Tempo total: 208000 instrucoes | Ocioso: 172000 instrucoes
- Interrupcoes: relogio=52, syscalls=53, console=1, excecoes=0
- Por vetor: v7(syscall)=53 v8(console)=1 v10(relogio)=52
```

`Ocioso: 172000 instrucoes` (~83% do tempo) mostra que o SO não faz espera ocupada: com
os dois leitores bloqueados e o init esperando, o único processo pronto é o
ocioso, e o SO o roda. `v8=1` confirma que a entrada chegou por interrupção
da console e desbloqueou os leitores.

**Ressalva:** esse tempo ocioso é atraso de digitação (quanto tempo o
teste ficou parado antes da entrada `Eab`), não uma propriedade do SO
-- por isso o percentual varia de execução para execução. O que ele prova é
apenas isto: **nenhum processo de usuário fica girando em espera ocupada**
enquanto bloqueado. O próprio processo ocioso gira num `for(;;)`, o que é
esperado (é o que se quer que rode quando não há mais nada para fazer).

### 3.6 Exceções em processos filhos (gerar com `make run-excecoes` e executar conforme

`parte3/SAIDA_ESPERADA.txt`)

Processos que executam instrução privilegiada/divisão por zero são mortos
individualmente (não derrubam o sistema):

```
EXCECAO v2 pid=2 ip=26406
EXCECAO v3 pid=3 ip=26420
ok
- Interrupcoes: ..., excecoes=2
- Por vetor: v2(inst_priv)=1 v3(div_zero)=1 v7(syscall)=24 v10(relogio)=22
```

Um processo normal (`proc_ok`) imprime `ok` depois das exceções; o init
termina com `fim`. Os vetores `v2` e `v3` registram exatamente uma exceção
cada.

### 3.7 Exceção no init (gerar com `make run-init-excecao`)

Este teste separado faz o próprio init executar `outb` em modo usuário. A
exceção v2 deve matar o init e imprimir o relatório antes de parar o SO:

```
I
EXCECAO v2 pid=1 ip=25912
...
PID 1 | vida=0 | exec=0 | pronto=0 | bloq=0 | preempcoes=0 | resp_media=- | vezes(Exec/Pronto/Bloq)=1/1/0
- Tempo total: 0 instrucoes | Ocioso: 0 instrucoes
- Interrupcoes: relogio=0, syscalls=1, console=0, excecoes=1
- Por vetor: v2(inst_priv)=1 v7(syscall)=1
```

O marcador `X`, escrito pela instrução seguinte à chamada assembly que falha,
não aparece. `SO t=0` é coerente com a resolução de um tick: a exceção ocorre
antes da primeira interrupção do relógio. Esse caso confirma por execução
que o relatório é impresso quando o init morre por exceção, não apenas quando
ele chama `SO_MATA_PROC`.

## 4. Análise

- O escalonador circular preserva a ordem FIFO e reparte igualmente a CPU
  entre cargas CPU-bound concorrentes. Reduzir o quantum aumenta as
  expirações e as entradas em execução, conforme a seção 3.1.
- A política por prioridade não muda o quantum: ela muda qual processo pronto
  é escolhido quando ocorre um escalonamento. Por isso, as cargas homogêneas
  se comportam de forma semelhante, enquanto na carga 6 os processos
  interativos e curtos esperam menos. O tempo total não mostra vantagem
  consistente de uma política sobre a outra (seção 3.3).
- Na carga 3, o leitor bloqueado deixa a CPU disponível para o processo
  ocioso. O tempo medido depende de quando a entrada é fornecida; o resultado
  demonstra o bloqueio, não um tempo ocioso fixo.
- As exceções de usuário encerram apenas o processo culpado. Os testes dos
  filhos e do próprio init confirmam que o relatório é impresso nos dois
  caminhos.

## 5. Limitações

- **Resolução de tempo = 1 tick do relógio.** As métricas usam
  `ticks * intervalo`; portanto a resolução visível é o intervalo configurado
  (1000, 2000 ou 4000 instruções). O auxiliar de leitura do contador da porta
  0x20 existe, mas não alimenta os acumuladores de 16 bits do relatório.
- **`SO t` mede o tempo até o relatório, não o total do simulador.** O total
  inclui o boot anterior à programação do relógio e a impressão do relatório.
  Em `t2p1`, por exemplo, `SO t=300.000` e o simulador para após 437.707
  instruções. Em `t2.mob`, `SO t=228.000` e o total é 329.252. Os tempos por
  processo são múltiplos do intervalo do relógio.
- **E e pre medem eventos diferentes.** `E` conta entradas em execução;
  `pre` conta toda expiração do quantum, inclusive quando o mesmo processo
  volta imediatamente a executar por ser o único pronto. Bloqueios e mortes
  não contam como preempção.
- **`SO_ESCREVE` não bloqueia nesta console.** O simulador devolve sempre 1
  no bit 0 da porta 0x02 (`simulador_completo/src/dispositivos.c`, leitura de
  `PORTA_CONSOLE_ESTADO`: "bit0: sempre pronta para enviar"), então a escrita
  é imediata e um bloqueio em escrita nunca é acionado; só `SO_LE` bloqueia
  de fato. Para oferecer saída bloqueante em um dispositivo que possa ficar
  indisponível, seria necessário consultar seu estado, guardar o caractere
  pendente e desbloquear o processo quando a escrita pudesse prosseguir.
- **`N_REGISTROS`=256.** O relatório guarda métricas por processo, uma entrada
  por processo encerrado. A tabela foi ampliada de 64 para 256 para que a
  contagem de processos criados ao longo de uma execução (é o que limita, e
  não o número de processos vivos) não aperte a tabela: as cargas deste
  relatório criam no máximo 20 processos, mas uma carga mais longa não ficaria
  limitada pela métrica. Se ainda assim a tabela encher, os excedentes são
  descartados e o relatório emite um aviso de descarte (não silencioso).
- Na console, a BIOS gera **uma** interrupção mesmo que várias teclas cheguem
  juntas; por isso `c` pode ser menor que o número de caracteres digitados.
- Não há detecção de espera circular (deadlock) entre `SO_ESPERA_PROC`.
- Exceções ocorridas no próprio kernel (frame com S=1) geram pânico e param o
  simulador; elas não são atribuídas ao processo que estava interrompido. O
  tratamento e a remoção individual cobrem exceções em modo usuário.
- **Processos vivos entram no relatório.** Quando o init morre, `arquiva_vivos`
  fecha o tempo do estado atual de cada filho ainda vivo e o arquiva com a
  marca `(vivo)`. Testado em `parte3/t2vivos.mob` (`make run-vivos`): init
  cria um filho em laço e outro bloqueado em `SO_LE` e morre; ambos aparecem.
- **Processo ocioso em modo supervisor** (`sr=0xA000`). É de propósito
  seguro: se ele rodasse com S=0 e falhasse, `so_excecao` usaria
  `processo_atual = -1` como índice (`processos[-1]`); em S=1 a falha cai no
  ramo "PANICO". O laço `for(;;){}` não executa nada que possa falhar.
- **Pilhas de 64 palavras por processo, sem verificação de estouro.** Os programas entregues usam
  poucas palavras de pilha.

## 6. Como reproduzir

### Pré-requisitos
- WSL2 com Ubuntu (ou Linux nativo)
- Diretório do projeto com as 4 pastas: `t2/`, `bios_mancha/`, `compilador_c/`, `simulador_completo/`

---

### 1. Build completo (do zero)

```bash
cd t2
make clean && make
```

**O que acontece:**
- Recompila `mcc` localmente (precisa GLIBC 2.38, o sistema tem 2.35)
- Copia `montador` e `simulador` dos binários originais
- Compila `kernel.c` e todos os programas de usuário
- Monta os **6 binários finais** em `parte1/`, `parte2/`, `parte3/`

**Verificação:**
```bash
ls -la parte1/ parte2/ parte3/
# Deve mostrar 6 arquivos .mob:
# parte1/t2p1.mob
# parte2/t2p2.mob
# parte3/t2.mob, t2ex.mob, t2initex.mob, t2vivos.mob
```

---

### 2. Simulador largo (para ler relatório completo)

```bash
make simulador-largo
```
Gera `build/simulador_largo` (console 60 linhas vs 6 padrão).

---

### 3. Executar os 6 testes (ordem recomendada)

> **Formato padrão:** `TERM=xterm-256color COLUMNS=120 LINES=50 build/simulador_largo <arquivo.mob>`
> No simulador: **`D0`** (velocidade máxima) → **`C`** (continua)

---

#### TESTE 1 — Parte 1 (Processos Básicos)
```bash
TERM=xterm-256color COLUMNS=120 LINES=50 build/simulador_largo parte1/t2p1.mob
# No simulador: D0 + C
```
**Saída esperada (`parte1/SAIDA_ESPERADA.txt`):**
```
A pids: 2 3 4
B tabela: cheio(-1) n=7
C erros: inexist=-1, auto=-1
fim
SO t=300000 ... (resolução = intervalo de 4000)
```

---

#### TESTE 2 — Parte 2 (Bloqueio e E/S) — **INTERATIVO**
```bash
TERM=xterm-256color COLUMNS=120 LINES=50 build/simulador_largo parte2/t2p2.mob
# No simulador: D0 + C
# Aguarda aparecer "le:" (leitores bloqueados)
# Digite: Eab + Enter
```
**Saída esperada:**
```
espera vivo=0
le:le: [a]
 [b]
fim
SO t=... ocioso=... v8=1 ...
```

---

#### TESTE 3 — Parte 3A: Circular Padrão
```bash
TERM=xterm-256color COLUMNS=120 LINES=50 build/simulador_largo parte3/t2.mob
# D0 + C
```
**Saída:**
```
ini
......fim
SO t=228000 ... p2 pre=11 ... p1 b=224000
```

---

#### TESTE 4 — Parte 3B: Exceções em Filhos
```bash
TERM=xterm-256color COLUMNS=120 LINES=50 build/simulador_largo parte3/t2ex.mob
# D0 + C
```
**Saída:**
```
excecoes
EXCECAO v2 pid=2 ip=28278
EXCECAO v3 pid=3 ip=28292
ok
fim
```

---

#### TESTE 5 — Parte 3C: Exceção no Init
```bash
TERM=xterm-256color COLUMNS=120 LINES=50 build/simulador_largo parte3/t2initex.mob
# D0 + C
```
**Saída:**
```
I
EXCECAO v2 pid=1 ip=27784
...
SO t=0 ... (marcador X NÃO aparece)
```

---

#### TESTE 6 — Parte 3D: Processos Vivos no Relatório
```bash
TERM=xterm-256color COLUMNS=120 LINES=50 build/simulador_largo parte3/t2vivos.mob
# D0 + C
```
**Saída:**
```
f
...
p2 ... (vivo)
p3 ... (vivo)
```

---

### 4. Comparar com saídas esperadas

```bash
cat parte1/SAIDA_ESPERADA.txt
cat parte2/SAIDA_ESPERADA.txt
cat parte3/SAIDA_ESPERADA.txt
```

---

### 5. Experimentos (Parte III - 27 configurações)

```bash
# Exemplos:
make run-rr-q4      # Circular, quantum 4, intervalo 4000, carga 2
make run-prio-q4    # Prioridade, quantum 4, intervalo 4000, carga 2
make run-rr-q1      # Quantum 1
make run-rr-q16     # Quantum 16
make run-i1000      # Intervalo 1000
make run-cpu        # Carga 0 (1 CPU-bound)
make run-bloq       # Carga 1 (bloqueante)
make run-mista      # Carga 2 (misto)
make run-conc-rr-q4 # Carga 4 (4 CPU-bound)
make run-hetr-rr-q4 # Carga 5 (heterogênea)
make run-mix-rr-i1000 # Carga 6 (mista) + intervalo 1000
```
Cada `make run-*` gera `build/exp/out-P*-Q*-I*-C*.mob` — execute com `build/simulador_largo`.

---

### Limpeza

```bash
make clean      # Remove apenas build/ (preserva os .mob ja gerados)
make distclean  # Remove tudo, incluindo os 6 .mob gerados
```

---

### Notas Importantes

| Item | Detalhe |
|------|---------|
| **Simulador** | `build/tools/simulador` (console 6 linhas) — use `make simulador-largo` para versão estendida (60 linhas) apenas para leitura |
| **Variáveis de ambiente** | `TERM=xterm-256color COLUMNS=120 LINES=50` necessárias no WSL/Linux para ncurses |
| **Comandos no simulador** | `D0` = velocidade máxima, `C` = continua, `E<texto>` = entrada console |
| **Parte 2 (interativa)** | Após `C`, digite `Eab` + Enter para fornecer entrada aos leitores |
| **Métricas** | Resolução = **1 tick do relógio** (tempo = ticks × intervalo; 1000, 2000 ou 4000 instruções) |
| **Determinismo** | 27 configs não interativas = reprodutíveis; Parte 2 e carga 3 = variam com tempo de digitação |

---

### Estrutura de Entrega

```
t2/
├── Makefile
├── RELATORIO.md
├── src/              # kernel.c, ponte.asm (fonte única)
├── usuario/          # programas de usuário
├── parte1/           # t2p1.mob + SAIDA_ESPERADA.txt + resultados/
├── parte2/           # t2p2.mob + SAIDA_ESPERADA.txt + resultados/
├── parte3/           # t2.mob, t2ex.mob, t2initex.mob, t2vivos.mob + SAIDA_ESPERADA.txt + resultados/
├── build/            # GERADO (não entregue)
├── historico/        # fontes ao final da Parte II (não participa do build)
└── *.mob (6 arquivos em parte1/, parte2/, parte3/)  # gerados por make
```

---

### Reprodutibilidade

> **Recompilar com estas fontes e executar reproduz os mesmos resultados** para a mesma versão de `mcc`/montador. Os `.mob` são gerados pelo `make` e não estão versionados; pequenas variações de ±1 tick podem ocorrer com outra toolchain.

```bash
make clean && make
# Todos os 6 .mob sao gerados por este comando
```

Execuções interativas (Parte II e carga 3) variam no tempo ocioso conforme o atraso na digitação da entrada (`Eab`).

## 7. Matriz de rastreabilidade: requisito, implementação e evidência

| Requisito                           | Onde                                                    | Evidência                                                                                                      |
| ----------------------------------- | ------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------- |
| struct/tabela de processos          | `src/kernel.c` `struct Processo`, `processos[]`   | `parte1/resultados/t2p1.txt`                                                                                  |
| processo atual com "nenhum"         | `processo_atual = -1`                                 | `parte1/resultados/t2p1.txt`                                                                                  |
| salvar/restaurar quadro 16 palavras | `salva_quadro`/`restaura_quadro`                    | resultados das três partes                                                                                     |
| pid != slot                         | `proximo_pid`                                         | `parte1/resultados/t2p1.txt`                                                                                  |
| SO_LE bloqueia / pendencia          | `so_le`, `so_trata_pendencias`                      | `parte2/resultados/t2p2.txt`                                                                                  |
| SO_ESCREVE imediato                 | `so_escreve`                                          | resultados das três partes                                                                                     |
| SO_CRIA_PROC/SO_MATA_PROC           | `so_cria_proc`/`so_mata_proc`                       | `parte1/resultados/t2p1.txt`                                                                                  |
| SO_ESPERA_PROC + erros              | `so_espera_proc`                                      | `parte1/resultados/t2p1.txt`                                                                                  |
| circular com quantum                | `so_escalona`/`so_relogio`                          | `parte3/resultados/out-*.txt`                                                                                 |
| prioridade                          | `so_escalona`                                         | `parte3/resultados/out-*.txt`                                                                                 |
| métricas do sistema                | `so_relatorio`                                        | resultados das três partes                                                                                     |
| métricas por processo              | `struct Registro`                                     | resultados das três partes                                                                                     |
| tempo em instruções (resolução = intervalo) | `tempo`, `ticks`, `INTERVALO`; auxiliar `tempo_instrucoes`/`_f_le_contador_relogio` existe mas não é usado | `parte1/resultados/t2p1.txt` (SO t=300000, intervalo 4000; simulador: 437707 passos)                                                      |
| relatório quando o init morrer     | ramo de `pid_init` em `so_mata_proc`/`so_excecao` | `parte3/resultados/t2initex.txt` testa a morte do init por exceção; `t2ex.txt` testa exceções em filhos |
| processos vivos no relatório        | `arquiva_vivos` em `so_relatorio`                      | `parte3/resultados/t2vivos.txt`                                                                                |
| contagem por vetor de interrupção | `int_tipo[16]`                                        | resultados das três partes                                                                                     |
| exceções matam só o culpado      | `so_excecao`                                          | `parte3/resultados/t2ex.txt`                                                                                  |