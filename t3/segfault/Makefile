T3 = ..
ROOT = ../..
.DEFAULT_GOAL := all
BIOS = $(ROOT)/bios_mancha/src/bios.asm
SIM_SRC = $(ROOT)/simulador_completo/src
COMP_SRC = $(ROOT)/compilador_c/src

SRC = $(T3)/src
USR = $(T3)/usuario
BUILD = build
TOOLS = $(BUILD)/tools

MCC = $(TOOLS)/mcc
MONTADOR = $(TOOLS)/montador
MOB2BIN = $(TOOLS)/mob2bin
SIM = $(TOOLS)/simulador

MCC_SRC = $(COMP_SRC)/pre.c $(COMP_SRC)/lexer.c $(COMP_SRC)/tipos.c \
          $(COMP_SRC)/simbolos.c $(COMP_SRC)/parser.c $(COMP_SRC)/main.c
MCC_HDR = $(wildcard $(COMP_SRC)/*.h)

POLITICA ?= 0
QUANTUM ?= 4
INTERVALO ?= 4000
SUBST ?= 0
QUADROS ?= 64
CARGA_TOTAL = 0

all: $(BUILD)/kernel.mob $(BUILD)/disco.img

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

tools: $(TOOLS)/mcc $(TOOLS)/montador $(TOOLS)/mob2bin $(TOOLS)/simulador

$(BUILD)/config.h: FORCE $(BUILD)/init.mob $(BUILD)/u1.mob $(BUILD)/u2.mob $(BUILD)/fora.mob $(BUILD)/u5.mob | $(BUILD)
	@printf '#ifndef CONFIG_H\n#define CONFIG_H\n' > $@.tmp
	@printf '#define POLITICA %s\n#define QUANTUM %s\n#define INTERVALO %s\n' '$(POLITICA)' '$(QUANTUM)' '$(INTERVALO)' >> $@.tmp
	@printf '#define SUBST %s\n#define QUADROS %s\n#define CARGA_TOTAL %s\n' '$(SUBST)' '$(QUADROS)' '$(CARGA_TOTAL)' >> $@.tmp
	@printf '#define PROG0_FACE 0\n#define PROG0_TRILHA 0\n#define PROG0_SETOR 0\n#define PROG0_PAGINAS 2\n' >> $@.tmp
	@printf '#define PROG1_FACE 0\n#define PROG1_TRILHA 0\n#define PROG1_SETOR 2\n#define PROG1_PAGINAS 1\n' >> $@.tmp
	@printf '#define PROG2_FACE 0\n#define PROG2_TRILHA 0\n#define PROG2_SETOR 3\n#define PROG2_PAGINAS 1\n' >> $@.tmp
	@printf '#define PROG3_FACE 0\n#define PROG3_TRILHA 0\n#define PROG3_SETOR 4\n#define PROG3_PAGINAS 1\n' >> $@.tmp
	@printf '#define PROG4_FACE 0\n#define PROG4_TRILHA 0\n#define PROG4_SETOR 5\n#define PROG4_PAGINAS 1\n' >> $@.tmp
	@awk -f $(SRC)/gera_dados_config.awk $(BUILD)/init.mob $(BUILD)/u1.mob $(BUILD)/u2.mob $(BUILD)/fora.mob $(BUILD)/u5.mob >> $@.tmp
	@printf '#define PROG2_PAGINA_RO_EXTRA 0\n' >> $@.tmp
	@printf '#endif\n' >> $@.tmp
	@cmp -s $@.tmp $@ && rm -f $@.tmp || mv -f $@.tmp $@

FORCE:

$(BUILD)/kernel.asm: $(SRC)/kernel.c $(BUILD)/config.h $(MCC)
	$(MCC) -I$(BUILD) $< -o $@

$(BUILD)/kernel.mob: $(BIOS) $(SRC)/ponte.asm $(BUILD)/kernel.asm $(MONTADOR)
	$(MONTADOR) $(BIOS) $(SRC)/ponte.asm $(BUILD)/kernel.asm -o $@

$(BUILD)/init.asm: $(USR)/seg_init.c $(MCC)
	$(MCC) $< -o $@
$(BUILD)/u1.asm: $(USR)/u1.c $(MCC)
	$(MCC) $< -o $@
$(BUILD)/u2.asm: $(USR)/u2.c $(MCC)
	$(MCC) $< -o $@
$(BUILD)/fora.asm: $(USR)/seg_fora.c $(MCC)
	$(MCC) $< -o $@
$(BUILD)/u5.asm: $(USR)/u5.c $(MCC)
	$(MCC) $< -o $@

$(BUILD)/init.mob: $(USR)/ponte_usuario.asm $(BUILD)/init.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/init.asm -o $@
$(BUILD)/u1.mob: $(USR)/ponte_usuario.asm $(BUILD)/u1.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/u1.asm -o $@
$(BUILD)/u2.mob: $(USR)/ponte_usuario.asm $(BUILD)/u2.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/u2.asm -o $@
$(BUILD)/fora.mob: $(USR)/ponte_usuario.asm $(BUILD)/fora.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/fora.asm -o $@
$(BUILD)/u5.mob: $(USR)/ponte_usuario.asm $(BUILD)/u5.asm $(MONTADOR)
	$(MONTADOR) $(USR)/ponte_usuario.asm $(BUILD)/u5.asm -o $@

$(BUILD)/init.bin: $(BUILD)/init.mob $(MOB2BIN)
	$(MOB2BIN) $< 1024 $@
$(BUILD)/u1.bin: $(BUILD)/u1.mob $(MOB2BIN)
	$(MOB2BIN) $< 512 $@
$(BUILD)/u2.bin: $(BUILD)/u2.mob $(MOB2BIN)
	$(MOB2BIN) $< 512 $@
$(BUILD)/fora.bin: $(BUILD)/fora.mob $(MOB2BIN)
	$(MOB2BIN) $< 512 $@
$(BUILD)/u5.bin: $(BUILD)/u5.mob $(MOB2BIN)
	$(MOB2BIN) $< 512 $@

$(BUILD)/disco.img: $(BUILD)/init.bin $(BUILD)/u1.bin $(BUILD)/u2.bin $(BUILD)/fora.bin $(BUILD)/u5.bin
	cat $(BUILD)/init.bin $(BUILD)/u1.bin $(BUILD)/u2.bin $(BUILD)/fora.bin $(BUILD)/u5.bin > $@

run: $(BUILD)/kernel.mob $(BUILD)/disco.img $(SIM)
	$(SIM) $(BUILD)/kernel.mob -D $(BUILD)/disco.img

clean:
	rm -rf $(BUILD)

.PHONY: all clean tools run FORCE
