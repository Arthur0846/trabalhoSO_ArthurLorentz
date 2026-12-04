# T3 — Paginação e processos de usuário sobre o Mancha

Relatório de implementação e métricas do T3. Todo o código do trabalho está em `t3/`; nenhum fonte original do Mancha (`bios_mancha/`, `compilador_c/`, `simulador_completo/`) foi alterado.

Uma implementação separada da carga completa da Parte I está disponível em `t3/parte1/`. Ela usa o mesmo kernel com `CARGA_TOTAL=1`, enquanto esta versão principal mantém o carregamento sob demanda das páginas de código da Parte II.

```text
t3/
  Makefile             compilação do kernel, programas de usuário, disco.img e ferramentas em build/tools/
  RELATORIO.md         este arquivo
  run_headless.c       executor sem interface ncurses para coleta de métricas
  parte1/
    Makefile           build separado da carga completa da Parte I
    RELATORIO.md       resultados específicos da carga completa
    SAIDA_ESPERADA.txt saída esperada da carga completa
  resultados/
    TESTES_FUNCIONAIS.txt saída do cenário padrão, incluindo o resumo do SO
    MATRIZ_FIFO_LRU.txt   resultados resumidos das 14 configurações experimentais
  src/
    kernel.c           gerenciador de quadros, tabelas de páginas, carga sob demanda, FIFO/LRU e escalonador
    ponte.asm          inicialização, trampolins de syscall/relógio/exceções e janela de acesso físico
  usuario/
    ponte_usuario.asm  ponto de entrada (jmp _f_main) e stub de syscall (trap 7)
    init.c             processo inicial (3 páginas): cria e aguarda u1 (2x), u2, u3 e u4
    u1.c               teste de isolamento com duas instâncias do mesmo binário (imprime A1)
    u2.c               teste de proteção: escrita na área de código (gera exceção v1)
    u3.c               teste de proteção: leitura em página ausente 0x7E00 (gera exceção v5)
    u4.c               carga multi-página (5 páginas) com localidade temporal (quente1/quente2 vs fria1..fria4)
  build/               artefatos gerados (não versionado)
```

## 1. Decisões de projeto

### Parte I — Paginação e isolamento (modo separado)
- A carga completa está disponível em `t3/parte1/`, compilada com `CARGA_TOTAL=1`.
- A versão principal de `t3/` usa carregamento sob demanda da Parte II.
- **Espaço virtual próprio a partir de `0`:** todos os programas de usuário são compilados com `mcc` e montados isoladamente sem `.org`, iniciando em `ip = 0` via `ponte_usuario.asm` (`jmp _f_main`) com `SR = 0x4000` (`S=0`, `P=1`, `I=0`, `D=0`) e `s4` apontando para `processos[slot].pt`.
- **Mapeamento e proteção:** as entradas `0..n_cod-1` mapeiam páginas de código como somente leitura (`PT_RO`, tipo `1`); as entradas `128..128+n_cod-1` mapeiam as páginas de dados/literais do programa como `PT_RO`, e `128+n_cod..128+n_cod+DADOS_PAGINAS-1` (`DADOS_PAGINAS = 2`, 1 KB) mapeiam pilha/dados graváveis como `PT_RW` (tipo `2`). O hardware do Mancha promove automaticamente entradas tipo `2` para tipo `3` (*modificada*) na primeira escrita (`traduz()` em `cpu.c`), mantendo comportamento idêntico ao mapeamento inicial em tipo `3` com semântica limpa. As demais entradas permanecem `0` (`PT_AUSENTE`).
- **Cópia do programa na metade de dados:** como a MMU do Mancha não informa o endereço causador da falta em acessos a dados (que usam entradas `128+página`), tudo o que pode ser lido como dado — incluindo literais e constantes em `.data` — precisa estar mapeado desde a criação. Por isso, cada processo carrega na criação uma cópia somente leitura (`PT_RO`) dessas `n_cod` páginas na metade de dados, enquanto a metade de código (`0..n_cod-1`) fica sob demanda. Isso explica os 12 quadros fixos de dados quando `init` (`3+2`) e `u4` (`5+2`) coexistem e por que o ganho inicial do *demand paging* se restringe às páginas de código.
- **Acesso a quadros acima de 64 KB:** como os quadros de usuário ficam a partir do quadro `128` (endereço físico `0x10000`), o kernel utiliza `kernel_pt` com mapeamento identidade nos primeiros 64 KB e uma janela temporária no endereço virtual `0xFE00` (`janela_liga`/`janela_desliga` em `src/ponte.asm`), alternando `s4` e `SR.P` atomicamente via `rete` para zerar quadros físicos.
- **Vetor de interrupção 5:** `_kernel_inicio` instala `_exc_pagina` no endereço físico `40` (campo `ip` da entrada 5 do vetor) antes de entrar no primeiro processo de usuário.

#### Validação da carga completa

A variante `t3/parte1/` foi compilada com `CARGA_TOTAL=1` e executada com o mesmo conjunto de programas. Duas instâncias simultâneas de `u1` imprimiram `A1 A1`, evidenciando contadores privados (cada processo iniciou em zero); `p1=2` e `p2=3` são os PIDs retornados por `SO_CRIA_PROC`. A tentativa de escrita em página somente leitura terminou com `v1`, e o acesso a página ausente terminou com `v5`. A execução chegou a `FIM`, registrando `faltas_atendidas=0` e `substituicoes=0` para as páginas legítimas de código, pois todas foram carregadas na criação. O relatório detalhado e a saída esperada dessa variante ficam em `t3/parte1/`.

### Parte II — Carregamento por demanda (somente código)
- **Limitação do hardware Mancha:** o processador não preserva o endereço virtual causador de uma falta de dados (em acessos a dados, `ip` já avançou para a instrução seguinte). Por isso, apenas páginas de código são carregadas sob demanda.
- **Criação do processo:** `cria_processo_do_programa` aloca e carrega apenas as páginas de dados (`.data`/`.rodata` + páginas extras de pilha/dados), deixando as entradas de código `0..n_cod-1` com tipo `0` (`PT_AUSENTE`).
- **Tratamento em `so_falta_pagina`:** verifica `pag = (quadro[7] >> 9) & 0x7F`. Se `pag >= n_cod` (fora do código ou na área de dados) ou se `pt[pag]` já estiver mapeada (caso em que a busca da instrução teve sucesso e a falta veio do operando de dados), o acesso é ilegítimo e o processo é encerrado por `mata_processo_atual_excecao(quadro, 5)`. Caso contrário, aloca um quadro, lê o setor correspondente do disco (`disco_le_lba`), preenche `pt[pag]` com `PT_RO`, incrementa `faltas` e retoma no mesmo `ip` via `rete`.

### Parte III — Substituição de páginas (FIFO e LRU) e limite de quadros
- **Elegibilidade:** como páginas de dados não podem ser recarregadas sob demanda após remoção, apenas quadros de código (`fixo == 0`) são elegíveis para substituição; quadros de dados permanecem fixos (`fixo == 1`) enquanto o processo existir.
- **FIFO (`SUBST=0`) e LRU (`SUBST=1`):** cada quadro gerenciado em `qinfo[MAX_QUADROS_GERENCIADOS]` mantém `ordem` (sequência de alocação para FIFO) e `idade` (contador de 15 bits para LRU). Em `so_relogio`, `lru_envelhece()` desloca `idade` 1 bit à direita, soma `0x4000` se o bit de acesso (`0x2000`) estiver ativo na tabela de páginas do dono e zera esse bit na entrada.
- **Write-back (`tipo == 3`):** ao escolher uma vítima em `substitui_quadro()`, se o tipo da entrada na tabela do processo dono for `PT_RW_DIRTY` (`3`), o quadro é gravado de volta no disco via `disco_escreve_lba()` e `total_writebacks` é incrementado; tipos `1` (`PT_RO`) e `2` (`PT_RW`) são descartados diretamente. Como apenas páginas de código (`PT_RO`) são substituíveis nesta arquitetura, `wb` permanece `0` nas execuções normais.
- **Limite artificial (`QUADROS`):** `quadros_inicializa()` restringe a alocação de quadros de usuário a `QUADROS` quadros (a partir do quadro físico `128`). O bitmap físico (`quadros_bitmap[128]`) cobre todos os 2048 quadros (1 MB), mas a tabela de metadados `qinfo` usa o teto de `MAX_QUADROS_GERENCIADOS = 64` quadros como escolha de tamanho de tabela (valores de `QUADROS` maiores que `64` ou `<= 0` são limitados a `64` sem aviso), mantendo a tabela compacta e a varredura do LRU compatível com o intervalo do relógio.

## 2. Experimentos: FIFO vs. LRU e limite mínimo de quadros

Configuração dos testes: `POLITICA=0` (round-robin), `QUANTUM=4`, `INTERVALO=4000` instruções/tick, executados via `./build/run_headless build/kernel.mob -D build/disco.img -n 5000000`.

A saída funcional completa do cenário padrão está em `t3/resultados/TESTES_FUNCIONAIS.txt`. Os registros resumidos de cada configuração desta tabela e do trade-off com `INTERVALO = 16000` estão em `t3/resultados/MATRIZ_FIFO_LRU.txt`; a saída esperada da carga completa da Parte I permanece em `t3/parte1/SAIDA_ESPERADA.txt`.

A carga principal para comparação é o processo `p6` (`u4.c`, 5 páginas de código), que executa 24 iterações chamando `quente1` e `quente2` a cada passo e `fria1`–`fria4` a cada 4 iterações. Enquanto `u4` roda junto de `init`, os dados fixos somam `5` quadros (`init`) + `7` quadros (`u4`) = **12 quadros de dados fixos**.

| `Q` (quadros) | FIFO (`SUBST=0`) faltas totais / `p6` / `subst` / `SO t` | LRU (`SUBST=1`) faltas totais / `p6` / `subst` / `SO t` | Observação |
| --- | --- | --- | --- |
| `20` | `12` / `p6 f=5` / `0` / `240000` | `12` / `p6 f=5` / `0` / `404000` | Sem substituições |
| `16` | `15` / `p6 f=6` / `5` / `248000` | `14` / `p6 f=5` / `4` / `352000` | LRU mantém `p6` em 5 faltas |
| `15` | `38` / `p6 f=29` / `29` / `328000` | `36` / `p6 f=27` / `27` / `452000` | LRU reduz 2 faltas |
| `14` | `164` / `p6 f=154` / `156` / `724000` | `152` / `p6 f=143` / `144` / `920000` | LRU reduz 12 faltas |
| **`13`** | `391` / `p6 f=377` / `384` / `1368000` | `391` / `p6 f=377` / `384` / `1736000` | **Limite mínimo** (12 dados + 1 código) |
| `12` | Falha (`EXCECAO v5 pid=1 ip=30`) | Falha (`EXCECAO v5 pid=1 ip=30`) | Insuficiente (0 quadros livres p/ código) |

### Faltas atendidas por processo em cada configuração

Os vetores abaixo seguem a ordem PID 1, PID 2, PID 3, PID 4, PID 5 e PID 6. Cada vetor soma o total de faltas atendidas da respectiva execução. Nas execuções com 12 quadros, os valores são parciais, registrados até a exceção v5 no PID 1, IP 30; o PID 6 ainda não havia iniciado.

- INTERVALO = 4000, Q = 20: FIFO [3, 1, 1, 1, 1, 5]; LRU [3, 1, 1, 1, 1, 5].
- INTERVALO = 4000, Q = 16: FIFO [5, 1, 1, 1, 1, 6]; LRU [5, 1, 1, 1, 1, 5].
- INTERVALO = 4000, Q = 15: FIFO [5, 1, 1, 1, 1, 29]; LRU [5, 1, 1, 1, 1, 27].
- INTERVALO = 4000, Q = 14: FIFO [6, 1, 1, 1, 1, 154]; LRU [5, 1, 1, 1, 1, 143].
- INTERVALO = 4000, Q = 13: FIFO [10, 1, 1, 1, 1, 377]; LRU [10, 1, 1, 1, 1, 377].
- INTERVALO = 4000, Q = 12 (execuções interrompidas): FIFO [7, 1, 1, 1, 1, 0]; LRU [5, 1, 1, 1, 1, 0].
- INTERVALO = 16000, Q = 14: FIFO [6, 1, 1, 1, 1, 154]; LRU [5, 1, 1, 1, 1, 108].

O registro completo, incluindo resultado, faltas por PID, substituições e tempo total de cada execução, está em t3/resultados/MATRIZ_FIFO_LRU.txt; a mesma matriz também foi incluída como apêndice deste PDF.

## 3. Análise dos resultados

1. **Limite mínimo de quadros (`Q = 13`):** como `init` (`5` quadros de dados) permanece vivo aguardando `u4` (`7` quadros de dados), o mínimo de quadros de dados residentes simultâneos é `12`. Com `Q = 13`, resta exatamente `1` quadro compartilhado para código, causando *thrashing* (`391` faltas e `384` substituições), mas ainda permitindo a conclusão de todos os processos. Com `Q = 12`, ao tentar retomar `init` após criar `u4`, não há nenhum quadro substituível disponível e o sistema encerra `init` por falta de página (`EXCECAO v5 pid=1 ip=30`).
2. **Efeito da redução de `Q`:** de `Q = 20` até `Q = 16`, a maior parte das páginas ativas ainda cabe em memória e há poucas substituições. Entre `Q = 15` e `Q = 13`, a redução de cada quadro disponível provoca crescimento acentuado no número de faltas de página (`38 → 164 → 391` no FIFO; `36 → 152 → 391` no LRU) e no tempo total de execução.
3. **Comparação FIFO vs. LRU:**
   - **Faltas de página:** sob contenção intermediária (`Q = 16, 15, 14`), o **LRU** apresentou menos faltas que o FIFO (ex.: `152` vs. `164` em `Q = 14`), pois preserva as páginas quentes (`quente1`/`quente2`) marcadas pelo bit de acesso da MMU enquanto substitui as páginas frias. Com `Q = 13` (apenas 1 quadro de código), ambos empatam em `391` faltas porque toda troca exige substituir o único quadro existente.
   - **Tempo total (`SO t`):** no simulador do Mancha, `disp_tick` avança também durante o atendimento das interrupções. Como `lru_envelhece()` percorre `qinfo` dentro de `so_relogio` a cada `4000` instruções, o *overhead* do código do próprio SO no atendimento do relógio reduz a fração de instruções úteis de usuário por tick — explicando por que, mesmo sem substituições (`Q = 20`), o LRU registra `404000` instruções totais contra `240000` do FIFO, embora realize menos faltas e menos leituras de disco sob contenção.

### Trade-off com intervalo maior (`Q = 14`, `INTERVALO = 16000`)

Espaçando a interrupção de relógio para `INTERVALO = 16000` (um intervalo 4× maior), o impacto de `lru_envelhece()` no tempo total diminui e o LRU passa a compensar tanto em faltas quanto em tempo total:

| `Q = 14`, `INTERVALO = 16000` | Faltas totais (`p6`) | Substituições | Tempo total (`SO t`) |
| --- | --- | --- | --- |
| FIFO (`SUBST=0`) | `164` (`p6 f=154`) | `156` | `704000` |
| LRU (`SUBST=1`) | `117` (`p6 f=108`) | `109` | `640000` |

Enquanto o FIFO mantém exatamente as mesmas `164` faltas vistas com `INTERVALO = 4000`, o LRU cai para `117` faltas e termina antes (`640000` contra `704000` instruções).

## 4. Como reproduzir

A partir de `t3/` (em Linux/WSL com `gcc`, `make` e `ncurses`):

```sh
make SUBST=0 QUADROS=14
gcc -std=gnu11 -Wall -Wextra -g -I../simulador_completo/src -o build/run_headless \
    run_headless.c ../simulador_completo/src/cpu.c ../simulador_completo/src/dispositivos.c \
    ../simulador_completo/src/instrucao.c ../simulador_completo/src/objeto.c \
    ../simulador_completo/src/memoria.c
./build/run_headless build/kernel.mob -D build/disco.img -n 5000000
```

Para testar LRU ou outros limites, altere `SUBST=1` e `QUADROS=20|16|15|14|13|12`.
