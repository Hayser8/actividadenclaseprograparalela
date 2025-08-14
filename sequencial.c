#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

#define FPS 60
#define DT  (1.0f / FPS)

typedef struct {
    float x;  // centro del obstáculo en X
    float v;  // velocidad
} Obstacle;

typedef struct {
    float x;
    float y;
} Player;

// ================== VARIABLES GLOBALES ==================
static Obstacle *g_obs;
static int g_nObs;
static Player g_player;
static int g_frame;
static int g_colisiones_frame;
static int g_colisiones_totales;
static int g_running = 1;

// Sincronización
pthread_barrier_t barrier;

// ================= FUNCIONES ORIGINALES =================
static inline int overlapX(float ax, float bx) {
    float dx = ax - bx;
    if (dx < 0) dx = -dx;
    return (dx <= 1.0f);
}

void actualizar_obstaculos(Obstacle* obs, int n, float dt) {
    for (int i = 0; i < n; ++i) {
        obs[i].x += obs[i].v * dt;
    }
}

int verificar_colisiones(const Obstacle* obs, int n, const Player* p) {
    if (p->y >= 1.0f) return 0;
    int c = 0;
    for (int i = 0; i < n; ++i) {
        if (overlapX(p->x, obs[i].x)) {
            c++;
        }
    }
    return c;
}

void renderizar_escena(int frame, const Player* p, const Obstacle* obs, int n) {
    printf("frame=%d  player.y=%.2f  obs0.x=% .2f\n",
           frame, p->y, (n > 0 ? obs[0].x : -999.0f));
}

static inline float randf01(void) { return (float)rand() / (float)RAND_MAX; }

// ================= THREADS =================
void* thread_update(void* arg) {
    while (g_running) {
        pthread_barrier_wait(&barrier); // esperar inicio frame
        actualizar_obstaculos(g_obs, g_nObs, DT);
        pthread_barrier_wait(&barrier); // esperar fin frame
    }
    return NULL;
}

void* thread_collision(void* arg) {
    while (g_running) {
        pthread_barrier_wait(&barrier); // esperar inicio frame
        g_colisiones_frame = verificar_colisiones(g_obs, g_nObs, &g_player);
        pthread_barrier_wait(&barrier); // esperar fin frame
    }
    return NULL;
}

void* thread_render(void* arg) {
    while (g_running) {
        pthread_barrier_wait(&barrier); // esperar inicio frame
        renderizar_escena(g_frame, &g_player, g_obs, g_nObs);
        pthread_barrier_wait(&barrier); // esperar fin frame
    }
    return NULL;
}

// ================= SIMULACIÓN PRINCIPAL =================
void simular_paralelo(Obstacle* obs, int nObs,
                      int N_FRAMES, float JUMP_H, float PROB_SALTO) {
    g_obs = obs;
    g_nObs = nObs;
    g_player.x = 5.0f;
    g_player.y = 0.0f;
    g_colisiones_totales = 0;
    srand((unsigned)time(NULL));

    // barrier con 4 hilos (3 workers + main)
    pthread_barrier_init(&barrier, NULL, 4);

    pthread_t tUpdate, tColl, tRender;
    pthread_create(&tUpdate, NULL, thread_update, NULL);
    pthread_create(&tColl, NULL, thread_collision, NULL);
    pthread_create(&tRender, NULL, thread_render, NULL);

    for (g_frame = 0; g_frame < N_FRAMES; ++g_frame) {
        if (randf01() < PROB_SALTO) g_player.y = JUMP_H;
        else g_player.y = 0.0f;

        pthread_barrier_wait(&barrier); // sincronizar inicio

        pthread_barrier_wait(&barrier); // sincronizar fin

        g_colisiones_totales += g_colisiones_frame;
    }

    g_running = 0;
    // sincronizar para que threads terminen
    pthread_barrier_wait(&barrier);
    pthread_barrier_wait(&barrier);

    pthread_join(tUpdate, NULL);
    pthread_join(tColl, NULL);
    pthread_join(tRender, NULL);
    pthread_barrier_destroy(&barrier);

    printf("Colisiones totales: %d\n", g_colisiones_totales);
    if (g_colisiones_totales < 5) {
        printf("RESULTADO: SOBREVIVE\n");
    } else if (g_colisiones_totales > 5) {
        printf("RESULTADO: MUERE\n");
    } else {
        printf("RESULTADO: LIMITE (5 colisiones)\n");
    }
}
