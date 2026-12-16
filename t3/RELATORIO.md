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
  segfault/
    Makefile           build separado do cenário de falhas de proteção
  resultados/
    TESTES_FUNCIONAIS.txt saída do cenário padrão, incluindo o resumo do SO
    MATRIZ_FIFO_LRU.txt   matriz instrumentada FIFO/LRU de Q=7..20 e comparação do setor 0
    TESTE_SEGMENTACAO.txt saída do cenário separado de falha de segmentação
    TESTE_GLOBAIS.txt     saída do teste de variáveis globais (GLOB1 GLOB1)
    TESTE_PILHA.txt       saída do teste de endereço e escrita na pilha
  src/
    kernel.c           gerenciador de quadros, tabelas de páginas, carga sob demanda, FIFO/LRU e escalonador
    ponte.asm          inicialização, trampolins de syscall/relógio/exceções e janela de acesso físico
  usuario/
    ponte_usuario.asm  ponto de entrada (jmp _f_main) e stub de syscall (trap 7)
    init.c             processo inicial (3 páginas): cria u1 (2x), u2, u3 e u4
    u1.c               teste de isolamento com duas instâncias do mesmo binário (imprime A1)
    u2.c               teste de proteção: escrita na área de código (gera exceção v1)
    u3.c               teste de proteção: leitura em página ausente 0x7E00 (gera exceção v5)
    u4.c               carga multi-página (5 páginas) com localidade temporal (quente1/quente2 vs fria1..fria4)
    u5.c               teste de estouro recursivo de pilha, usado no cenário separado
    seg_init.c         init isolado do cenário de falhas de proteção
    seg_fora.c         escrita em página de dados não atribuída (gera exceção v5)
    teste_globais.c    teste manual de variáveis globais graváveis (imprime GLOB1)
    teste_pilha.c      teste manual do endereço virtual e da escrita na pilha
  build/               artefatos gerados (não versionado)
```

## 1. Decisões de projeto

### Parte I — Paginação e isolamento (modo separado)
- A carga completa está disponível em `t3/parte1/`, compilada com `CARGA_TOTAL=1`.
- A versão principal de `t3/` usa carregamento sob demanda da Parte II.
- **Espaço virtual próprio a partir de `0`:** todos os programas de usuário são compilados com `mcc` e montados isoladamente sem `.org`, iniciando em `ip = 0` via `ponte_usuario.asm` (`jmp _f_main`) com `SR = 0x4000` (`S=0`, `P=1`, `I=0`, `D=0`) e `s4` apontando para `processos[slot].pt`.
- **Mapeamento e proteção:** as entradas `0..n_cod-1` mapeiam páginas de código como somente leitura (`PT_RO`, tipo `1`), sob demanda na versão principal. Na metade de dados, são carregadas na criação apenas as páginas que contêm registros `D` no `.mob`, como cópias privadas e graváveis (tipo `3`); a tabela de configuração é gerada a partir dos binários e valida que essas páginas sejam contíguas. O `u2` também recebe um alias somente leitura da página `0` para que sua escrita de teste gere `v1`. A página gravável fica na VPN `n_cod`. A pilha tem um quadro físico próprio por processo e ocupa a última página virtual de dados: `ULTIMA_PAGINA_DADOS` vale `127`, que é mapeada na entrada `255`. O `sp` inicial usa `SP_INICIAL_PILHA`, definido como `0`, o topo exclusivo `0x10000` representado no registrador de 16 bits. Como o `push` decrementa o `sp` em 2 antes de gravar, a primeira escrita ocorre em `0xFFFE`, no fim da página `0xFE00..0xFFFF`. A VPN `126` permanece ausente, então o estouro gera `v5`.

#### Verificação da proteção e teste de falha de segmentação

O cenário `segfault/` usa o mesmo kernel de paginação, com configuração e imagem de disco próprias, sem acrescentar processos à carga usada nas métricas FIFO/LRU. O `u2` tenta escrever em uma página somente leitura e termina pela exceção `v1`. `seg_fora` tenta escrever em `0x4000`, uma página de dados não atribuída, e termina pela exceção `v5`. O `u5` faz chamadas recursivas suficientes para ultrapassar a página de pilha de 512 bytes; o acesso seguinte cai na VPN `126`, ausente, e termina com `v5`. Por fim, `u1` imprime `A1` e o processo inicial chega a `FIM`, mostrando que a máquina continua após as exceções.

O cenário isolado foi executado com o kernel instrumentado; a saída bruta e o relatório atualizado do SO estão em `t3/resultados/TESTE_SEGMENTACAO.txt`.

Para reproduzir, execute `make` em `t3/segfault/` e, a partir de `t3/`, rode `build/run_headless segfault/build/kernel.mob -D segfault/build/disco.img -n 5000000`. A saída real completa está em `t3/resultados/TESTE_SEGMENTACAO.txt`.

Saída funcional do cenário isolado: `SEG`, `W`, exceção `v1`, `E`, exceção `v5`, `S`, exceção `v5`, `A1` e `FIM`. Os contadores do SO estão na saída registrada em `resultados/TESTE_SEGMENTACAO.txt`.

O cenário principal mantém a carga original usada na matriz: `init`, `u1`, `u2`, `u3` e `u4`. O teste de estouro da pilha (`u5`) roda somente em `segfault/`, com imagem de disco e configuração próprias, sem alterar a carga usada nas medições.

- **Páginas acessíveis como dados:** a MMU não informa o endereço que causou uma falta de dados, então essas páginas não podem ser recuperadas por demanda. A versão anterior carregava e fixava uma cópia de todas as páginas do programa nessa metade. A correção usa os registros `D` do `.mob` para mapear somente as páginas que contêm dados: no `init` principal, a página `2`; nos outros programas, nenhuma, exceto o alias explícito da página `0` do `u2`, necessário ao teste `v1`. As cópias das páginas `D` são privadas de cada processo e graváveis (`PT_RW_DIRTY`, tipo `3`), como pede o enunciado, de modo que variáveis globais podem ser escritas; o alias do `u2` é a única cópia somente leitura (tipo `1`). Todas essas cópias, as páginas graváveis e a pilha ficam fixas. As demais entradas da metade de dados permanecem ausentes. Assim, páginas de código sem uso por acessos de dados não consomem quadros fixos extras.
- **Acesso a quadros acima de 64 KB:** como os quadros de usuário ficam a partir do quadro `128` (endereço físico `0x10000`), o kernel utiliza `kernel_pt` com mapeamento identidade nos primeiros 64 KB e uma janela temporária no endereço virtual `0xFE00` (`janela_liga`/`janela_desliga` em `src/ponte.asm`), alternando `s4` e `SR.P` atomicamente via `rete` para zerar quadros físicos.
- **Vetor de interrupção 5:** `_kernel_inicio` instala `_exc_pagina` no endereço físico `40` (campo `ip` da entrada 5 do vetor) antes de entrar no primeiro processo de usuário.

#### Validação da carga completa

A variante `t3/parte1/` foi compilada com `CARGA_TOTAL=1` e executada com o mesmo conjunto de programas. Duas instâncias simultâneas de `u1` imprimiram `A1 A1`, evidenciando contadores privados (cada processo iniciou em zero); `p1=2` e `p2=3` são os PIDs retornados por `SO_CRIA_PROC`. A tentativa de escrita em página somente leitura terminou com `v1`, e o acesso a página ausente terminou com `v5`. A execução chegou a `FIM`, registrando `faltas_atendidas=0` e `substituicoes=0` para as páginas legítimas de código, pois todas foram carregadas na criação. O relatório detalhado e a saída esperada dessa variante ficam em `t3/parte1/`.

### Parte II — Carregamento por demanda (somente código)
- **Limitação do hardware Mancha:** o processador não preserva o endereço virtual causador de uma falta de dados (em acessos a dados, `ip` já avançou para a instrução seguinte). Por isso, apenas páginas de código são carregadas sob demanda.
- **Criação do processo:** `cria_processo_do_programa` deixa as entradas de código `0..n_cod-1` ausentes na versão sob demanda. Carrega as páginas da metade de dados indicadas pelos registros `D` do `.mob`, o alias somente leitura exigido pelo teste do `u2`, uma página gravável logo após o programa e uma página de pilha no topo do espaço virtual. Dados e pilha permanecem residentes desde a criação, como exige a Parte II.
- **Tratamento em `so_falta_pagina`:** verifica `pag = (quadro[7] >> 9) & 0x7F`. Se `pag >= n_cod` (fora do código ou na área de dados) ou se `pt[pag]` já estiver mapeada (caso em que a busca da instrução teve sucesso e a falta veio do operando de dados), o acesso é ilegítimo e o processo é encerrado por `mata_processo_atual_excecao(quadro, 5)`. Caso contrário, aloca um quadro, lê o setor correspondente do disco (`disco_le_lba`), preenche `pt[pag]` com `PT_RO`, incrementa `faltas` e retoma no mesmo `ip` via `rete`.

### Parte III — Substituição de páginas (FIFO e LRU) e limite de quadros
- **Elegibilidade:** como páginas de dados não podem ser recarregadas sob demanda após remoção, apenas quadros de código (`fixo == 0`) são elegíveis para substituição; quadros de dados permanecem fixos (`fixo == 1`) enquanto o processo existir.
- **FIFO (`SUBST=0`) e LRU (`SUBST=1`):** cada quadro gerenciado em `qinfo[MAX_QUADROS_GERENCIADOS]` mantém `ordem` (sequência de alocação para FIFO) e `idade` (contador de 15 bits para LRU). Em `so_relogio`, `lru_envelhece()` desloca `idade` 1 bit à direita, soma `0x4000` se o bit de acesso (`0x2000`) estiver ativo na tabela de páginas do dono e zera esse bit na entrada.
- **Write-back (`tipo == 3`):** ao escolher uma vítima em `substitui_quadro()`, se a entrada for `PT_RW_DIRTY` (`3`) e tiver `lba >= 0`, o quadro é gravado no setor correspondente e `total_writebacks` é incrementado. Páginas anônimas de dados e pilha têm `lba = -1`; as cópias das páginas `D` têm `lba` do programa, mas todas são fixas e nunca candidatas a vítima (um write-back delas sobrescreveria o binário no disco, pois não há área de swap). Assim, o caminho de write-back existe no código mas não é exercitado: `writebacks = 0` em todas as execuções. Tipos `1` (`PT_RO`) e `2` (`PT_RW`) podem ser descartados diretamente quando não há conteúdo modificado a preservar.
- **Limite artificial (`QUADROS`):** `quadros_inicializa()` restringe a alocação de quadros de usuário a `QUADROS` quadros (a partir do quadro físico `128`). O bitmap físico (`quadros_bitmap[128]`) cobre todos os 2048 quadros (1 MB), mas a tabela de metadados `qinfo` usa o teto de `MAX_QUADROS_GERENCIADOS = 64` quadros como escolha de tamanho de tabela (valores de `QUADROS` maiores que `64` ou `<= 0` são limitados a `64` sem aviso), mantendo a tabela compacta e a varredura do LRU compatível com o intervalo do relógio.

## 2. Instrumentação e experimentos FIFO/LRU

O kernel registra vítimas de páginas de código, vítimas de cópias na metade de dados, o máximo simultâneo de quadros com `fixo=1` e writebacks. Após a correção da alocação, apenas as páginas de dados necessárias são fixas. Dados graváveis e pilha continuam residentes; os quadros elegíveis a FIFO/LRU são as páginas de código carregadas por demanda.

Foram executadas FIFO (`SUBST=0`) e LRU (`SUBST=1`) com `Q=7..20`, `INTERVALO=4000`, `QUANTUM=4` e escalonamento round-robin. Os bits de acesso das entradas de página iniciam desligados, conforme a documentação do Mancha; a CPU os ativa no acesso e o LRU os coleta e limpa no envelhecimento periódico. A matriz detalhada e as saídas atuais estão em `t3/resultados/MATRIZ_FIFO_LRU.txt` e `t3/resultados/quadros_corrigidos/`. PID 6 corresponde a `u4` quando esse processo é criado e executa.

| Q | FIFO: pico fixos | Faltas totais | Faltas u4 | Vitimas codigo | Vitimas copia dados | Tempo | LRU: pico fixos | Faltas totais | Faltas u4 | Vitimas codigo | Vitimas copia dados | Tempo |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 7 | 7 | 172 | 155 | 165 | 0 | 588000 | 7 | 127 | 111 | 120 | 0 | 572000 |
| 8 | 7 | 41 | 29 | 32 | 0 | 304000 | 7 | 59 | 47 | 50 | 0 | 432000 |
| 9 | 7 | 16 | 6 | 6 | 0 | 240000 | 7 | 19 | 9 | 9 | 0 | 336000 |
| 10 | 7 | 14 | 5 | 3 | 0 | 244000 | 7 | 14 | 5 | 3 | 0 | 324000 |
| 11 | 7 | 13 | 5 | 2 | 0 | 244000 | 7 | 13 | 5 | 2 | 0 | 352000 |
| 12 | 7 | 13 | 5 | 1 | 0 | 240000 | 7 | 13 | 5 | 1 | 0 | 364000 |
| 13 | 7 | 12 | 5 | 0 | 0 | 236000 | 7 | 12 | 5 | 0 | 0 | 372000 |
| 14 | 7 | 12 | 5 | 0 | 0 | 236000 | 7 | 12 | 5 | 0 | 0 | 388000 |
| 15 | 7 | 12 | 5 | 0 | 0 | 236000 | 7 | 12 | 5 | 0 | 0 | 380000 |
| 16 | 7 | 12 | 5 | 0 | 0 | 236000 | 7 | 12 | 5 | 0 | 0 | 384000 |
| 17 | 7 | 12 | 5 | 0 | 0 | 236000 | 7 | 12 | 5 | 0 | 0 | 388000 |
| 18 | 7 | 12 | 5 | 0 | 0 | 236000 | 7 | 12 | 5 | 0 | 0 | 400000 |
| 19 | 7 | 12 | 5 | 0 | 0 | 236000 | 7 | 12 | 5 | 0 | 0 | 408000 |
| 20 | 7 | 12 | 5 | 0 | 0 | 236000 | 7 | 12 | 5 | 0 | 0 | 408000 |

Em todas as 28 execuções, substituições totais são iguais à soma das duas classes de vítimas e writebacks foram zero. Q=7 não completa os testes: o primeiro `u1` falha com `EXCECAO v5 pid=2 ip=0`, embora o processo inicial ainda imprima `FIM`. Q=8 é o menor limite medido que completa a carga principal; a partir daí aparecem as duas saídas `A1` (às vezes intercaladas), os resultados esperados de `u2`/`u3`, `U8` e `FIM`.

O pico de quadros fixos é atualizado no instante de cada alocação. Portanto, inclui alocações parciais de uma criação de processo que depois falha e sofre rollback. O máximo observado foi 7 em todas as 28 execuções.

Os tempos são da versão instrumentada. As instruções adicionais dos contadores podem alterar o tempo total e deslocar o alinhamento de ticks do LRU; por isso não devem ser comparados diretamente com as medições anteriores sem instrumentação.

### Integridade do setor 0

Em cada execução FIFO e LRU de Q=7..20, foram comparados os primeiros 512 bytes da imagem do disco antes e depois. Todos os 28 pares foram idênticos, com SHA-256 `017ee751a3611c09f9c012695fc7453089a2e4fcca6a8a56f032c0a811e97b8b`. Os detalhes estão em `t3/resultados/quadros_corrigidos/setor0.csv`. Q=14 com intervalo 16000 também preservou o setor 0.

### Leitura dos resultados

A correcao reduz o pico de quadros fixos de 12 para 7: o `init` fixa sua pagina de literais, a pagina gravavel e a pilha; os filhos fixam apenas suas areas de dados e pilhas, alem da pagina RO explicitamente necessaria ao `u2`. O contador confirma que todas as vitimas seguem sendo paginas de codigo; nenhuma copia na metade de dados foi substituida. A carga completa passa a funcionar a partir de Q=8.

Em Q=14 com INTERVALO=16000, FIFO e LRU tiveram 12 faltas, 5 delas em `u4`, e nenhuma substituição; os tempos foram 320000 e 352000 instruções, respectivamente. Esses valores são de uma execução adicional e não substituem a linha Q=14 da matriz com INTERVALO=4000. O envelhecimento periodico do LRU acrescenta trabalho no atendimento do relogio. Os tempos tambem dependem do alinhamento entre ticks e acessos; os resultados nao indicam uma vantagem universal do LRU.
### Teste de variáveis globais

Para validar que as páginas `D` são graváveis, foi usado `usuario/teste_globais.c` (variável global `int contador` e ponteiro global inicializado `char *msg`), executado no lugar do `u1`: cada instância imprime `GLOB1`, indicando que a escrita na global é aceita e que cada processo tem sua própria cópia. A saída bruta está em `resultados/TESTE_GLOBAIS.txt`. Nesta execução manual o máximo simultâneo de quadros fixos foi 9, pois a carga incluiu duas instâncias desse programa; o pico 7 da matriz refere-se à carga padrão. Antes da correção (páginas `D` em tipo `1`) o mesmo programa terminava com `EXCECAO v1`.

### Teste do endereço da pilha

`usuario/teste_pilha.c` foi compilado no lugar de `u1` em uma cópia de build isolada. Cada instância imprime o endereço de uma variável local, grava `0x04D2` por esse endereço e imprime o valor lido. As duas instâncias produziram `FFFC 04D2`, confirmando que a variável local fica na última página de dados e que a escrita e leitura funcionam. A saída completa, incluindo o restante do cenário principal, está em `resultados/TESTE_PILHA.txt`.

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

Para testar LRU ou outros limites, altere `SUBST=1` e varie `QUADROS` de `7` a `20`. Para verificar o setor 0, use os limites de `7` a `12` e compare-o antes e depois da execução.
