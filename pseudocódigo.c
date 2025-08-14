// ===============================
// PSEUDOCÓDIGO C SECUENCIAL (1x1)
// ===============================

typedef struct {
    float x;  // centro del obstáculo en X
    float v;  // velocidad (negativa hacia la izquierda)
} Obstacle;

typedef struct {
    float x;  // X fija del jugador (centro)
    float y;  // altura actual del jugador (0 = suelo)
} Player;

#define FPS 60
#define DT  (1.0f / FPS)

// 1x1 => solape horizontal si |ax - bx| <= 1.0
static inline int overlapX(float ax, float bx) {
    float dx = ax - bx;
    if (dx < 0) dx = -dx;
    return (dx <= 1.0f);
}

// ===============================================
// 1) Actualiza posiciones de obstáculos (secuencial)
// ===============================================
void actualizar_obstaculos(Obstacle* obs, int n, float dt) {
    for (int i = 0; i < n; ++i) {
        obs[i].x += obs[i].v * dt;
    }
}

// ===================================================
// 2) Verifica colisiones (cuenta, no muestra ni detiene)
//    Regresa cuántas colisiones ocurren en ESTE frame
// ===================================================
int verificar_colisiones(const Obstacle* obs, int n, const Player* p) {
    // Vertical: obstáculo ocupa [0,1]; jugador ocupa [y, y+1].
    // Hay colisión vertical si p->y < 1.0
    if (p->y >= 1.0f) return 0;

    int c = 0;
    for (int i = 0; i < n; ++i) {
        if (overlapX(p->x, obs[i].x)) {
            c += 1;
        }
    }
    return c;
}

// ===============================================
// 3) Renderiza escena (placeholder, sin mostrar choques)
// ===============================================
void renderizar_escena(int frame, const Player* p, const Obstacle* obs, int n) {
    printf("frame=%d  player.y=%.2f  obs0.x=% .2f\n",
           frame, p->y, (n > 0 ? obs[0].x : -999.0f));
}

// ===============================================
// Utilidad: random [0,1)
// ===============================================
static inline float randf01(void) { return (float)rand() / (float)RAND_MAX; }

// ===============================================
// Simulación principal (todo secuencial, sin paralelismo)
//  - obs: lista (x0, v)
//  - N_FRAMES: frames a ejecutar
//  - JUMP_H: altura de “salto” por frame cuando toca
//  - PROB_SALTO: probabilidad de estar “saltando” en ese frame
//     (salto instantáneo: ese frame y=JUMP_H, si no y=0)
// ===============================================
void simular(Obstacle* obs, int nObs,
             int N_FRAMES,
             float JUMP_H,
             float PROB_SALTO) {
    Player p = { .x = 5.0f, .y = 0.0f };
    int colisiones_totales = 0;

    // Semilla (si quieres variabilidad):
    srand((unsigned)time(NULL));

    for (int frame = 0; frame < N_FRAMES; ++frame) {
        // --- Salto aleatorio instantáneo por frame (sin duración) ---
        if (randf01() < PROB_SALTO) {
            p.y = JUMP_H;   // está “arriba” este frame
        } else {
            p.y = 0.0f;     // en el suelo este frame
        }

        // 1) Actualizar obstáculos
        actualizar_obstaculos(obs, nObs, DT);

        // 2) Verificar colisiones (solo contar)
        colisiones_totales += verificar_colisiones(obs, nObs, &p);

        // 3) Renderizar (sin mostrar choques)
        renderizar_escena(frame, &p, obs, nObs);
    }

    // Resultado final
    printf("Colisiones totales: %d\n", colisiones_totales);
    if (colisiones_totales < 5) {
        printf("RESULTADO: SOBREVIVE\n");
    } else if (colisiones_totales > 5) {
        printf("RESULTADO: MUERE\n");
    } else { // exactamente 5
        printf("RESULTADO: LIMITE (5 colisiones)\n");
    }
}
