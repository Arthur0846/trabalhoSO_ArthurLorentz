#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../simulador_completo/src/memoria.h"
#include "../simulador_completo/src/dispositivos.h"
#include "../simulador_completo/src/cpu.h"
#include "../simulador_completo/src/objeto.h"
#include "../simulador_completo/src/instrucao.h"

int main(int argc, char *argv[])
{
    const char *arquivo = NULL;
    const char *disco = NULL;
    long max = 20000000;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-D") == 0 && i + 1 < argc) {
            disco = argv[++i];
        } else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            max = atol(argv[++i]);
        } else if (arquivo == NULL) {
            arquivo = argv[i];
        }
    }
    if (arquivo == NULL) {
        fprintf(stderr, "uso: %s prog.mob [-D disco.img] [-n max]\n", argv[0]);
        return 1;
    }

    mem_t *mem = mem_cria();
    disp_t *disp = disp_cria(mem);
    cpu_t *cpu = cpu_cria(mem, disp);
    simbolo_t *simbs = NULL;
    char err[256];

    if (!obj_carrega(arquivo, mem, &simbs, err, sizeof(err))) {
        fprintf(stderr, "erro: %s\n", err);
        return 1;
    }
    if (disco != NULL) {
        if (!disp_monta_disco(disp, 0, disco, err, sizeof(err))) {
            fprintf(stderr, "erro disco: %s\n", err);
            return 1;
        }
    }

    cpu_liga(cpu);
    for (i = 0; i < max && !cpu_parada(cpu); i++) {
        cpu_executa_1(cpu);
    }

    {
        int t;
        const char *s = console_saida(disp, &t);
        fwrite(s, 1, t, stdout);
        fflush(stdout);
    }

    fprintf(stderr, "\n[parada=%d passos=%d ip=%u r0=%u r1=%u sp=%u sr=%u]\n",
            cpu_parada(cpu), i,
            (unsigned)cpu_r(cpu, 7), (unsigned)cpu_r(cpu, 0),
            (unsigned)cpu_r(cpu, 1), (unsigned)cpu_r(cpu, 6),
            (unsigned)cpu_sr(cpu));
    fprintf(stderr, "[evento=%s]\n", cpu_ultimo_evento(cpu));

    obj_libera_simbolos(simbs);
    cpu_destroi(cpu);
    disp_destroi(disp);
    mem_destroi(mem);
    return 0;
}
