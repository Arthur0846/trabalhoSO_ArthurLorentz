BIOS     = ../bios_mancha/src/bios.asm
SIM_SRC  = ../simulador_completo/src
COMP_SRC = ../compilador_c/src

SRC   = src
USR   = usuario
BUILD = build
TOOLS = $(BUILD)/tools

MCC      = $(TOOLS)/mcc
MONTADOR = $(TOOLS)/montador
MOB2BIN  = $(TOOLS)/mob2bin
SIM      = $(TOOLS)/simulador
SIM_LARGO = $(BUILD)/simulador_largo
MCC_SRC = $(COMP_SRC)/pre.c $(COMP_SRC)/lexer.c $(COMP_SRC)/tipos.c \
          $(COMP_SRC)/simbolos.c $(COMP_SRC)/parser.c $(COMP_SRC)/main.c
MCC_HDR = $(wildcard $(COMP_SRC)/*.h)

POLITICA  ?= 0
QUANTUM   ?= 4
INTERVALO ?= 4000
SUBST     ?= 0
QUADROS   ?= 0
CARGA_TOTAL ?= 0

PROG0_PAGINAS = 3
PROG1_PAGINAS = 1
PROG2_PAGINAS = 1
PROG3_PAGINAS = 1
PROG4_PAGINAS = 5
PROG0_SETOR = 0
PROG1_SETOR = 3
PROG2_SETOR = 4
PROG3_SETOR = 5
PROG4_SETOR = 6

all: tools $(BUILD)/kernel.mob $(BUILD)/disco.img

$(BUILD) $(TOOLS):
	mkdir -p $@

$(TOOLS)/mcc: $(MCC_SRC) $(MCC_HDR) | $(TOOLS)
	gcc -std=gnu11 -Wall -Wextra -g -D_GNU_SOURCE -o $@ $(MCC_SRC)

$(TOOLS)/montador: $(SIM_SRC)/montador.c $(SIM_SRC)/objeto.c $(SIM_SRC)/memoria.c $(SIM_SRC)/instrucao.c | $(TOOLS)
	gcc -std=gnu11 -Wall -Wextra -g -I$(SIM_SRC) -o $@ $(SIM_SRC)/montador.c $(SIM_SRC)/objeto.c $(SIM_SRC)/memoria.c $(SIM_SRC)/instrucao.c

$(TOOLS)/mob2bin: $(SIM_SRC)/mob2bin.c $(SIM_SRC)/objeto.c $(SIM_SRC)/memoria.c $(SIM_SRC)/instrucao.c | $(TOOLS)
	gcc -std=gnu11 -Wall -Wextra -g -I$(SIM_SRC) -o $@ $(SIM_SRC)/mob2bin.c $(SIM_SRC)/objeto.c $(SIM_SRC)/memoria.c $(SIM_SRC)/instrucao.c

$(TOOLS)/simulador: $(wildcard $(SIM_SRC)/*.c) $(wildcard $(SIM_SRC)/*.h) | $(TOOLS)
	gcc -std=gnu11 -Wall -Wextra -g -I$(SIM_SRC) -o $@ \
		$(SIM_SRC)/main.c $(SIM_SRC)/cpu.c $(SIM_SRC)/dispositivos.c \
		$(SIM_SRC)/instrucao.c $(SIM_SRC)/objeto.c $(SIM_SRC)/memoria.c \
		$(SIM_SRC)/tela.c -lcurses

simulador-largo: $(SIM_LARGO)

$(BUILD)/tela_larga.c: $(SIM_SRC)/tela.c | $(BUILD)
	sed 's/^#define CONSOLE_LINHAS .*/#define CONSOLE_LINHAS 60/' $< > $@

$(SIM_LARGO): $(BUILD)/tela_larga.c $(wildcard $(SIM_SRC)/*.c) $(wildcard $(SIM_SRC)/*.h)
	gcc -std=gnu11 -Wall -Wextra -g -I$(SIM_SRC) -o $@ \
		$(SIM_SRC)/main.c $(SIM_SRC)/cpu.c $(SIM_SRC)/dispositivos.c \
		$(SIM_SRC)/instrucao.c $(SIM_SRC)/objeto.c $(SIM_SRC)/memoria.c \
		$(BUILD)/tela_larga.c -lcurses

tools: $(TOOLS)/mcc $(TOOLS)/montador $(TOOLS)/mob2bin $(TOOLS)/simulador

$(BUILD)/config.h: FORCE $(BUILD)/init.mob $(BUILD)/u1.mob $(BUILD)/u2.mob $(BUILD)/u3.mob $(BUILD)/u4.mob | $(BUILD)
	@printf '#ifndef CONFIG_H\n#define CONFIG_H\n' > $@.tmp
	@printf '#define POLITICA %s\n#define QUANTUM %s\n#define INTERVALO %s\n' \
		'$(POLITICA)' '$(QUANTUM)' '$(INTERVALO)' >> $@.tmp
	@printf '#define SUBST %s\n#define QUADROS %s\n#define CARGA_TOTAL %s\n' '$(SUBST)' '$(QUADROS)' '$(CARGA_TOTAL)' >> $@.tmp
	@printf '#define PROG0_FACE 0\n#define PROG0_TRILHA 0\n#define PROG0_SETOR %s\n#define PROG0_PAGINAS %s\n' '$(PROG0_SETOR)' '$(PROG0_PAGINAS)' >> $@.tmp
	@printf '#define PROG1_FACE 0\n#define PROG1_TRILHA 0\n#define PROG1_SETOR %s\n#define PROG1_PAGINAS %s\n' '$(PROG1_SETOR)' '$(PROG1_PAGINAS)' >> $@.tmp
	@printf '#define PROG2_FACE 0\n#define PROG2_TRILHA 0\n#define PROG2_SETOR %s\n#define PROG2_PAGINAS %s\n' '$(PROG2_SETOR)' '$(PROG2_PAGINAS)' >> $@.tmp
	@printf '#define PROG3_FACE 0\n#define PROG3_TRILHA 0\n#define PROG3_SETOR %s\n#define PROG3_PAGINAS %s\n' '$(PROG3_SETOR)' '$(PROG3_PAGINAS)' >> $@.tmp
	@printf '#define PROG4_FACE 0\n#define PROG4_TRILHA 0\n#define PROG4_SETOR %s\n#define PROG4_PAGINAS %s\n' '$(PROG4_SETOR)' '$(PROG4_PAGINAS)' >> $@.tmp
	@awk -f $(SRC)/gera_dados_config.awk $(BUILD)/init.mob $(BUILD)/u1.mob $(BUILD)/u2.mob $(BUILD)/u3.mob $(BUILD)/u4.mob >> $@.tmp
	@printf '#define PROG2_PAGINA_RO_EXTRA 0\n' >> $@.tmp
	@printf '#endif\n' >> $@.tmp
	@cmp -s $@.tmp $@ && rm -f $@.tmp || mv -f $@.tmp $@

FORCE:

$(BUILD)/kernel.asm: $(SRC)/kernel.c $(BUILD)/config.h $(MCC)
	$(MCC) -I$(BUILD) $< -o $@

$(BUILD)/kernel.mob: $(BIOS) $(SRC)/ponte.asm $(BUILD)/kernel.asm $(MONTADOR)
	$(MONTADOR) $(BIOS) $(SRC)/ponte.asm $(BUILD)/kernel.asm -o $@

$(BUILD)/init.asm: $(USR)/init.c $(MCC)
	$(MCC) $< -o $@
$(BUILD)/u1.asm: $(USR)/u1.c $(MCC)
	$(MCC) $< -o $@
$(BUILD)/u2.asm: $(USR)/u2.c $(MCC)
	$(MCC) $< -o $@
$(BUILD)/u3.asm: $(USR)/u3.c $(MCC)
	$(MCC) $< -o $@
$(BUILD)/u4.asm: $(USR)/u4.c $(MCC)
	$(MCC) $< -o $@

$(BUILD)/init.mob: $(USR)/ponte_usuario.asm $(BUILD)/init.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/init.asm -o $@
$(BUILD)/u1.mob: $(USR)/ponte_usuario.asm $(BUILD)/u1.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/u1.asm -o $@
$(BUILD)/u2.mob: $(USR)/ponte_usuario.asm $(BUILD)/u2.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/u2.asm -o $@
$(BUILD)/u3.mob: $(USR)/ponte_usuario.asm $(BUILD)/u3.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/u3.asm -o $@
$(BUILD)/u4.mob: $(USR)/ponte_usuario.asm $(BUILD)/u4.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/u4.asm -o $@

$(BUILD)/init.bin: $(BUILD)/init.mob $(MOB2BIN)
	$(MOB2BIN) $< 1536 $@
$(BUILD)/u1.bin: $(BUILD)/u1.mob $(MOB2BIN)
	$(MOB2BIN) $< 512 $@
$(BUILD)/u2.bin: $(BUILD)/u2.mob $(MOB2BIN)
	$(MOB2BIN) $< 512 $@
$(BUILD)/u3.bin: $(BUILD)/u3.mob $(MOB2BIN)
	$(MOB2BIN) $< 512 $@
$(BUILD)/u4.bin: $(BUILD)/u4.mob $(MOB2BIN)
	$(MOB2BIN) $< 2560 $@

$(BUILD)/disco.img: $(BUILD)/init.bin $(BUILD)/u1.bin $(BUILD)/u2.bin $(BUILD)/u3.bin $(BUILD)/u4.bin
	cat $(BUILD)/init.bin $(BUILD)/u1.bin $(BUILD)/u2.bin $(BUILD)/u3.bin $(BUILD)/u4.bin > $@

run: $(BUILD)/kernel.mob $(BUILD)/disco.img $(SIM)
	$(SIM) $(BUILD)/kernel.mob -D $(BUILD)/disco.img


run-largo: $(BUILD)/kernel.mob $(BUILD)/disco.img $(SIM_LARGO)
	$(SIM_LARGO) $(BUILD)/kernel.mob -D $(BUILD)/disco.img
clean:
	rm -rf $(BUILD)

.PHONY: all clean tools run run-largo simulador-largo FORCE
