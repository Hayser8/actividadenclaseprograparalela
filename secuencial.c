// trex.c — Simulador T-Rex Jump secuencial (1x1), C99, con cronómetro
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>   // gettimeofday

typedef struct {
    float x;  // posición X (centro)
    float v;  // velocidad (u/s, negativa hacia la izquierda)
} Obstacle;

typedef struct {
    float x;  // X fija del jugador (centro)
    float y;  // 0 = suelo; JUMP_H = "arriba" (solo ese frame)
} Player;

#define FPS 60
#define DT  (1.0f / FPS)

// -------- utilidades ----------
static inline float randf01(void) { return (float)rand() / (float)RAND_MAX; }

static inline int overlapX(float ax, float bx) {
    // Solape horizontal 1x1 con centros: |ax - bx| <= 1
    float dx = ax - bx;
    if (dx < 0) dx = -dx;
    return (dx <= 1.0f);
}

// Cronómetro wall-clock en milisegundos
static inline double now_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (double)tv.tv_sec * 1000.0 + (double)tv.tv_usec / 1000.0;
}

// 1) Actualiza posiciones de obstáculos
void actualizar_obstaculos(Obstacle* obs, int n, float dt) {
    for (int i = 0; i < n; ++i) {
        obs[i].x += obs[i].v * dt;
    }
}

// 2) Verifica colisiones (cuenta las de ESTE frame; no imprime ni detiene)
int verificar_colisiones(const Obstacle* obs, int n, const Player* p) {
    if (p->y >= 1.0f) return 0;  // si está >=1, pasa por encima
    int c = 0;
    for (int i = 0; i < n; ++i) {
        if (overlapX(p->x, obs[i].x)) c += 1;
    }
    return c;
}

// 3) Renderiza escena (placeholder: no muestra choques)
void renderizar_escena(int frame, const Player* p, const Obstacle* obs, int n) {
    // Muestra algunos datos sin revelar colisiones
    printf("frame=%4d | y=%.2f | obs0_x=% .2f\n",
           frame, p->y, (n > 0 ? obs[0].x : -999.0f));
}

// ----------------- MAIN -----------------
int main(int argc, char** argv) {
    // Uso: ./trex N_FRAMES JUMP_H PROB_SALTO NUM_OBS (x0 v)*NUM_OBS [SEED]
    // Ej.: ./trex 300 1.2 0.25 3 12 -8 20 -7 35 -9
    //      ./trex 300 1.2 0.25 2 12 -8 24 -9 12345

    if (argc < 6) {
        fprintf(stderr,
            "Uso: %s N_FRAMES JUMP_H PROB_SALTO NUM_OBS (x0 v)*NUM_OBS [SEED]\n"
            "Ej.: %s 300 1.2 0.25 3 12 -8 20 -7 35 -9\n", argv[0], argv[0]);
        return 1;
    }

    char* end = NULL;
    int argi = 1;

    int   N_FRAMES   = (int)strtol(argv[argi++], &end, 10);
    float JUMP_H     = strtof(argv[argi++], &end);
    float PROB_SALTO = strtof(argv[argi++], &end);
    int   N_OBS      = (int)strtol(argv[argi++], &end, 10);

    int expected = 1 + 3 + 1 + (2 * N_OBS); // prog + 4 fijos + 2*N_OBS
    int has_seed = (argc == expected + 1);

    if (argc < expected) {
        fprintf(stderr, "Error: faltan pares (x0 v) para %d obstaculos.\n", N_OBS);
        return 1;
    }

    unsigned seed;
    if (has_seed) {
        seed = (unsigned)strtoul(argv[expected], &end, 10);
    } else {
        seed = (unsigned)time(NULL);
    }
    srand(seed);

    if (N_FRAMES <= 0 || N_OBS < 0 || PROB_SALTO < 0.0f || PROB_SALTO > 1.0f) {
        fprintf(stderr, "Error: parámetros inválidos.\n");
        return 1;
    }

    Obstacle* obs = (Obstacle*)malloc(sizeof(Obstacle) * (size_t)N_OBS);
    if (!obs && N_OBS > 0) {
        fprintf(stderr, "Error: sin memoria para obstaculos.\n");
        return 1;
    }

    for (int i = 0; i < N_OBS; ++i) {
        float x0 = strtof(argv[argi++], &end);
        float v  = strtof(argv[argi++], &end);
        obs[i].x = x0;
        obs[i].v = v;
    }

    Player p = { .x = 5.0f, .y = 0.0f };
    int colisiones_totales = 0;

    double t0 = now_ms();

    for (int frame = 0; frame < N_FRAMES; ++frame) {
        // Salto aleatorio instantáneo por frame
        p.y = (randf01() < PROB_SALTO) ? JUMP_H : 0.0f;

        // 1) Actualizar obstáculos
        actualizar_obstaculos(obs, N_OBS, DT);

        // 2) Verificar colisiones (solo contar)
        colisiones_totales += verificar_colisiones(obs, N_OBS, &p);

        // 3) Renderizar (sin mostrar choques)
        renderizar_escena(frame, &p, obs, N_OBS);
    }

    double t1 = now_ms();
    double elapsed_ms = t1 - t0;

    // Resultado final según regla
    printf("\nColisiones totales: %d\n", colisiones_totales);
    if (colisiones_totales < 5) {
        printf("RESULTADO: SOBREVIVE\n");
    } else if (colisiones_totales > 5) {
        printf("RESULTADO: MUERE\n");
    } else {
        printf("RESULTADO: LIMITE (exactamente 5)\n");
    }

    printf("Tiempo total simulacion: %.3f ms (%.3f s)\n", elapsed_ms, elapsed_ms / 1000.0);

    free(obs);
    return 0;
}
