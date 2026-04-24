#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

// definicoes da memória
#define TAM_MEMORIA_PRINCIPAL (64 * 1024)
#define TAM_MEMORIA_VIRTUAL (1024 * 1024)
#define TAM_PAGINA (8 * 1024)
#define NUM_FRAMES (TAM_MEMORIA_PRINCIPAL / TAM_PAGINA)
#define NUM_PAGINAS (TAM_MEMORIA_VIRTUAL / TAM_PAGINA)

// quantidade de processos e de instrucoes por processo
#define NUM_PROCESSOS 2
#define NUM_INST 20

unsigned char memoria_principal[NUM_FRAMES][TAM_PAGINA];

int tabela_paginas[NUM_PROCESSOS][NUM_PAGINAS];

int frame_processo[NUM_FRAMES];
int frame_pagina[NUM_FRAMES];

// fila para substituicao de processos na memoria
int fila[NUM_FRAMES];
int tam_fila = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

int tamanho_processo[NUM_PROCESSOS] = {40 * 1024, 80 * 1024};

//va = endereço virtual
unsigned char le_conteudo_disco(int pid, int va) {
    return (unsigned char)((pid * 100 + va) & 255);
}

void carrega_pagina(int pid, int pagina, int frame) {
    int inicio = pagina * TAM_PAGINA;
    int i;
    for (i = 0; i < TAM_PAGINA; i++) {
        memoria_principal[frame][i] = le_conteudo_disco(pid, inicio + i);
    }
}


int fifo_escolhe_frame(void) {
    int frame_vitima = fila[0];
    int i;
    for (i = 0; i < tam_fila - 1; i++) {
        fila[i] = fila[i + 1];
    }
    tam_fila--;
    return frame_vitima;
}

void fifo_adiciona(int frame) {
    fila[tam_fila] = frame;
    tam_fila++;
}

int procura_frame_livre(void) {
    int i;
    for (i = 0; i < NUM_FRAMES; i++) {
        if (frame_processo[i] == -1) {
            return i;
        }
    }
    return -1;
}

// MMU
void mmu_traduz(int pid, int va) {
    int pagina = va / TAM_PAGINA;
    int offset = va % TAM_PAGINA;
    int frame;
    int pa;
    unsigned char conteudo;

    pthread_mutex_lock(&mutex);

    frame = tabela_paginas[pid][pagina];

    if (frame != -1) {
        // HIT: pagina na memoria principal
        pa = frame * TAM_PAGINA + offset;
        conteudo = memoria_principal[frame][offset];
        printf("[P%d] VA=%d -> Pag=%2d Off=%d | HIT   | Frame=%d PA=%d | Conteudo=%d\n",
               pid, va, pagina, offset, frame, pa, conteudo);
    } else {
        // FALTA DE PAGINA
        printf("[P%d] VA=%d-> Pag=%2d Off=%d | FAULT |",
               pid, va, pagina, offset);

        frame = procura_frame_livre();
        if (frame != -1) {
            // Existe frame livre
            printf(" Frame livre=%d |", frame);
        } else {
            // sem frame livre: substituir
            frame = fifo_escolhe_frame();
            int pid_vitima = frame_processo[frame];
            int pag_vitima = frame_pagina[frame];
            tabela_paginas[pid_vitima][pag_vitima] = -1;
            printf(" Substitui Frame=%d (P%d Pag=%d) |",
                   frame, pid_vitima, pag_vitima);
        }

        // Carrega a pagina no frame escolhido
        carrega_pagina(pid, pagina, frame);
        tabela_paginas[pid][pagina] = frame;
        frame_processo[frame] = pid;
        frame_pagina[frame] = pagina;
        fifo_adiciona(frame);

        pa = frame * TAM_PAGINA + offset;
        conteudo = memoria_principal[frame][offset];
        printf(" PA=%d  Conteudo=%d\n", pa, conteudo);
    }

    pthread_mutex_unlock(&mutex);
}

void *processo(void *arg) {
    int pid = *((int *)arg);
    int tam = tamanho_processo[pid];
    int i, va;

    unsigned int seed = (unsigned int)((uintptr_t)pthread_self() + pid);

    for (i = 0; i < NUM_INST; i++) {
        va = rand_r(&seed) % tam;
        mmu_traduz(pid, va);
        usleep(10000);
    }

    return NULL;
}

void mostra_estado_final(void) {
    int i;
    printf("\n=== ESTADO FINAL DA MEMORIA PRINCIPAL ===\n");
    for (i = 0; i < NUM_FRAMES; i++) {
        if (frame_processo[i] == -1) {
            printf("Frame %d: LIVRE\n", i);
        } else {
            printf("Frame %d: P%d Pagina=%d\n",
                   i, frame_processo[i], frame_pagina[i]);
        }
    }
}

int main(void) {
    pthread_t threads[NUM_PROCESSOS];
    int ids[NUM_PROCESSOS];
    int i, j;

    // -1 na tabela toda
    for (i = 0; i < NUM_PROCESSOS; i++) {
        for (j = 0; j < NUM_PAGINAS; j++) {
            tabela_paginas[i][j] = -1;
        }
    }

    // frames
    for (i = 0; i < NUM_FRAMES; i++) {
        frame_processo[i] = -1;
        frame_pagina[i] = -1;
    }

    printf("=== SIMULADOR DE MEMORIA VIRTUAL ===\n");
    printf("Memoria principal: %d KB (%d frames de %d KB)\n",
           TAM_MEMORIA_PRINCIPAL / 1024, NUM_FRAMES, TAM_PAGINA / 1024);
    printf("Memoria virtual:   %d KB (%d paginas de %d KB)\n",
           TAM_MEMORIA_VIRTUAL / 1024, NUM_PAGINAS, TAM_PAGINA / 1024);
    printf("Algoritmo de substituicao: FIFO\n");
    printf("Processos: P0=%d KB (%d pag), P1=%d KB (%d pag)\n\n",
           tamanho_processo[0] / 1024, tamanho_processo[0] / TAM_PAGINA,
           tamanho_processo[1] / 1024, tamanho_processo[1] / TAM_PAGINA);

    // cria os processos
    for (i = 0; i < NUM_PROCESSOS; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, processo, &ids[i]);
    }

    for (i = 0; i < NUM_PROCESSOS; i++) {
        pthread_join(threads[i], NULL);
    }

    mostra_estado_final();

    return 0;
}
