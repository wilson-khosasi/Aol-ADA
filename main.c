/*
 * main.c - Integrasi Ordinary Dijkstra dan Bidirectional Dijkstra
 * AoL Algorithm Design & Analysis - Route Planning (grid, bahasa C)
 *
 * Kompilasi (semua file di satu folder):
 *   gcc -Wall -Wextra -std=c11 main.c graph.c priorityQueue.c \
 *       ordinary_dijkstra.c bidirectional_dijkstra.c -o route_planner
 *
 * Catatan desain:
 *  - Algoritma tidak ditulis ulang; main.c hanya memanggil modul yang ada.
 *  - Grid dibuat di sini (buildGrid) supaya ukuran bisa dipilih saat runtime.
 *    graph.c memakai GRID_SIZE tetap (5). Urutan rand() sama dengan generateGrid,
 *    jadi seed 1 + grid 5x5 menghasilkan graph yang sama dengan generateGrid.
 *  - Graph, source, dan destination yang sama dipakai untuk kedua algoritma.
 *  - Waktu eksekusi mencakup: menjalankan algoritma + membangun path + free hasil.
 *    Pembuatan graph TIDAK ikut dihitung.
 */

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "graph.h"
#include "ordinary_dijkstra.h"
#include "bidirectional_dijkstra.h"

#define MAX_LINE 128

/* ------------------------------------------------------------------ */
/* Input helper                                                       */
/* ------------------------------------------------------------------ */

/* Mengembalikan 1 jika berhasil, 0 jika input habis (EOF). */
static int readInt(const char *prompt, int lo, int hi, int *out) {
    char buf[MAX_LINE];

    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(buf, sizeof buf, stdin) == NULL) {
            return 0;
        }

        char *end;
        long v = strtol(buf, &end, 10);
        if (end == buf) {
            printf("  Input harus berupa angka.\n");
            continue;
        }
        while (isspace((unsigned char)*end)) {
            end++;
        }
        if (*end != '\0') {
            printf("  Input harus berupa angka.\n");
            continue;
        }
        if (v < lo || v > hi) {
            printf("  Masukkan angka antara %d dan %d.\n", lo, hi);
            continue;
        }
        *out = (int)v;
        return 1;
    }
}

/* ------------------------------------------------------------------ */
/* Pembuatan graph grid                                               */
/* ------------------------------------------------------------------ */

/* uniformWeight > 0: semua edge berbobot itu (untuk tes banyak jalur sama).
 * uniformWeight == 0: bobot acak 1..10 seperti generateGrid. */
static Graph *buildGrid(int size, unsigned int seed, int uniformWeight) {
    if (size <= 0) {
        return NULL;
    }

    srand(seed);
    Graph *g = createGraph(size * size);
    if (g == NULL) {
        return NULL;
    }

    for (int i = 0; i < size * size; i++) {
        int row = i / size;
        int col = i % size;

        if (col < size - 1) {
            addEdge(g, i, i + 1, uniformWeight > 0 ? uniformWeight : rand() % 10 + 1);
        }
        if (row < size - 1) {
            addEdge(g, i, i + size, uniformWeight > 0 ? uniformWeight : rand() % 10 + 1);
        }
    }
    return g;
}

/* Bobot edge u-v, atau -1 jika tidak ada edge. */
static int edgeWeight(const Graph *g, int u, int v) {
    int best = -1;
    for (const Node *e = g->vertices[u].head; e != NULL; e = e->next) {
        if (e->dest == v && (best < 0 || e->weight < best)) {
            best = e->weight;
        }
    }
    return best;
}

static void printGrid(const Graph *g, int size) {
    printf("\nGrid %dx%d (%d vertex). Angka di antara vertex = waktu tempuh.\n\n",
           size, size, g->numVertices);

    if (size > 10) {
        printf("Grid terlalu besar untuk digambar. Total vertex: %d\n", g->numVertices);
        return;
    }

    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            int v = r * size + c;
            printf("%3d", v);
            if (c < size - 1) {
                printf(" -%2d- ", edgeWeight(g, v, v + 1));
            }
        }
        printf("\n");

        if (r < size - 1) {
            for (int c = 0; c < size; c++) {
                int v = r * size + c;
                printf(" %2d       ", edgeWeight(g, v, v + size));
            }
            printf("\n");
        }
    }
    printf("\n(Angka pada baris di bawah vertex = bobot edge ke vertex di bawahnya.)\n");
}

/* ------------------------------------------------------------------ */
/* Pembungkus hasil kedua algoritma                                   */
/* ------------------------------------------------------------------ */

typedef struct {
    int found;      /* 1 jika ada rute */
    int cost;       /* total waktu tempuh */
    int *path;      /* urutan vertex */
    int pathLen;
    int visitedA;   /* Ordinary: visited. Bidirectional: forward */
    int visitedB;   /* Bidirectional: backward (Ordinary: 0) */
    double usec;    /* rata-rata mikrodetik per query */
} Run;

static void freeRun(Run *r) {
    free(r->path);
    r->path = NULL;
}

static double nowSec(void) {
    return (double)clock() / (double)CLOCKS_PER_SEC;
}

/* reps = 0: tanpa pengukuran waktu. Mengembalikan 1 jika input valid dan tidak ada error. */
static int runOrdinary(const Graph *g, int s, int d, int reps, Run *out) {
    const int n = g->numVertices;
    memset(out, 0, sizeof *out);

    OrdinaryDijkstraResult *res = ordinaryDijkstra(g, s);
    if (res == NULL) {
        return 0;
    }

    out->path = malloc((size_t)n * sizeof(int));
    if (out->path == NULL) {
        freeOrdinaryDijkstraResult(res);
        return 0;
    }

    out->visitedA = res->visitedVertices;
    if (res->dist[d] != ORDINARY_DIJKSTRA_INF) {
        int len = reconstructOrdinaryDijkstraPath(res, d, out->path, n);
        if (len <= 0) {
            freeOrdinaryDijkstraResult(res);
            freeRun(out);
            return 0;
        }
        out->found = 1;
        out->cost = res->dist[d];
        out->pathLen = len;
    }
    freeOrdinaryDijkstraResult(res);

    if (reps > 0) {
        int *buf = malloc((size_t)n * sizeof(int));
        if (buf == NULL) {
            freeRun(out);
            return 0;
        }
        double t0 = nowSec();
        for (int i = 0; i < reps; i++) {
            OrdinaryDijkstraResult *r = ordinaryDijkstra(g, s);
            if (r == NULL) {
                break;
            }
            reconstructOrdinaryDijkstraPath(r, d, buf, n);
            freeOrdinaryDijkstraResult(r);
        }
        out->usec = (nowSec() - t0) * 1e6 / reps;
        free(buf);
    }
    return 1;
}

static int runBidirectional(const Graph *g, int s, int d, int reps, Run *out) {
    memset(out, 0, sizeof *out);

    BidirectionalDijkstraResult res = bidirectionalDijkstra(g, s, d);
    if (res.status != BD_DIJKSTRA_OK && res.status != BD_DIJKSTRA_NO_PATH) {
        freeBidirectionalDijkstraResult(&res);
        return 0;
    }

    out->visitedA = res.visitedForward;
    out->visitedB = res.visitedBackward;
    if (res.status == BD_DIJKSTRA_OK) {
        out->path = malloc((size_t)res.pathLength * sizeof(int));
        if (out->path == NULL) {
            freeBidirectionalDijkstraResult(&res);
            return 0;
        }
        memcpy(out->path, res.path, (size_t)res.pathLength * sizeof(int));
        out->found = 1;
        out->cost = res.totalTime;
        out->pathLen = res.pathLength;
    }
    freeBidirectionalDijkstraResult(&res);

    if (reps > 0) {
        double t0 = nowSec();
        for (int i = 0; i < reps; i++) {
            BidirectionalDijkstraResult r = bidirectionalDijkstra(g, s, d);
            freeBidirectionalDijkstraResult(&r);
        }
        out->usec = (nowSec() - t0) * 1e6 / reps;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Validasi path secara independen                                    */
/* ------------------------------------------------------------------ */

/* Mengembalikan 1 jika path valid; selain itu 0 dan 'why' berisi alasan. */
static int validatePath(const Graph *g, const Run *r, int s, int d,
                        char *why, size_t whySize) {
    if (!r->found) {
        snprintf(why, whySize, "tidak ada path");
        return 1;
    }
    if (r->pathLen <= 0 || r->path[0] != s) {
        snprintf(why, whySize, "vertex pertama bukan source");
        return 0;
    }
    if (r->path[r->pathLen - 1] != d) {
        snprintf(why, whySize, "vertex terakhir bukan destination");
        return 0;
    }

    long long sum = 0;
    for (int i = 0; i + 1 < r->pathLen; i++) {
        int w = edgeWeight(g, r->path[i], r->path[i + 1]);
        if (w < 0) {
            snprintf(why, whySize, "tidak ada edge %d-%d", r->path[i], r->path[i + 1]);
            return 0;
        }
        sum += w;
    }
    if (sum != r->cost) {
        snprintf(why, whySize, "jumlah bobot edge = %lld, tapi cost = %d", sum, r->cost);
        return 0;
    }
    snprintf(why, whySize, "valid");
    return 1;
}

static void printPath(const Run *r) {
    if (!r->found) {
        printf("Tidak ada rute\n");
        return;
    }
    for (int i = 0; i < r->pathLen; i++) {
        printf("%d%s", r->path[i], (i + 1 < r->pathLen) ? " -> " : "\n");
    }
}

/* ------------------------------------------------------------------ */
/* Menu: query dan perbandingan                                       */
/* ------------------------------------------------------------------ */

static int askQuery(const Graph *g, int *s, int *d) {
    int max = g->numVertices - 1;
    if (!readInt("Source      : ", 0, max, s)) return 0;
    if (!readInt("Destination : ", 0, max, d)) return 0;
    return 1;
}

static void showOrdinary(const Graph *g, int s, int d) {
    Run r;
    char why[96];

    if (!runOrdinary(g, s, d, 500, &r)) {
        printf("Ordinary Dijkstra gagal dijalankan (input tidak valid atau error memori).\n");
        return;
    }
    printf("\nOrdinary Dijkstra\n");
    printf("Path             : ");
    printPath(&r);
    if (r.found) {
        printf("Total cost       : %d\n", r.cost);
    }
    printf("Visited vertices : %d\n", r.visitedA);
    printf("Execution time   : %.3f us (rata-rata 500x)\n", r.usec);
    validatePath(g, &r, s, d, why, sizeof why);
    printf("Path check       : %s\n", why);
    freeRun(&r);
}

static void showBidirectional(const Graph *g, int s, int d) {
    Run r;
    char why[96];

    if (!runBidirectional(g, s, d, 500, &r)) {
        printf("Bidirectional Dijkstra gagal dijalankan (input tidak valid atau error memori).\n");
        return;
    }
    printf("\nBidirectional Dijkstra\n");
    printf("Path             : ");
    printPath(&r);
    if (r.found) {
        printf("Total cost       : %d\n", r.cost);
    }
    printf("Visited forward  : %d\n", r.visitedA);
    printf("Visited backward : %d\n", r.visitedB);
    printf("Total visited    : %d (jumlah, vertex bisa terhitung dua kali)\n",
           r.visitedA + r.visitedB);
    printf("Execution time   : %.3f us (rata-rata 500x)\n", r.usec);
    validatePath(g, &r, s, d, why, sizeof why);
    printf("Path check       : %s\n", why);
    freeRun(&r);
}

static void compareBoth(const Graph *g, int s, int d) {
    Run a, b;
    char whyA[96], whyB[96];

    if (!runOrdinary(g, s, d, 500, &a)) {
        printf("Ordinary Dijkstra gagal dijalankan.\n");
        return;
    }
    if (!runBidirectional(g, s, d, 500, &b)) {
        printf("Bidirectional Dijkstra gagal dijalankan.\n");
        freeRun(&a);
        return;
    }

    printf("\n================================\n");
    printf("       ROUTE COMPARISON\n");
    printf("================================\n\n");
    printf("Source: %d\nDestination: %d\n\n", s, d);

    printf("Ordinary Dijkstra\n");
    printf("Path: ");
    printPath(&a);
    if (a.found) printf("Total cost: %d\n", a.cost);
    printf("Visited vertices: %d\n", a.visitedA);
    printf("Execution time: %.3f us\n", a.usec);
    validatePath(g, &a, s, d, whyA, sizeof whyA);
    printf("Path check: %s\n\n", whyA);

    printf("Bidirectional Dijkstra\n");
    printf("Path: ");
    printPath(&b);
    if (b.found) printf("Total cost: %d\n", b.cost);
    printf("Visited forward: %d\n", b.visitedA);
    printf("Visited backward: %d\n", b.visitedB);
    printf("Total visited (sum): %d\n", b.visitedA + b.visitedB);
    printf("Execution time: %.3f us\n", b.usec);
    validatePath(g, &b, s, d, whyB, sizeof whyB);
    printf("Path check: %s\n\n", whyB);

    int match = (a.found == b.found) && (!a.found || a.cost == b.cost);
    printf("Cost comparison: %s\n", match ? "MATCH" : "MISMATCH");
    if (a.found && b.found && match && a.pathLen > 0 && b.pathLen > 0) {
        int same = (a.pathLen == b.pathLen) &&
                   memcmp(a.path, b.path, (size_t)a.pathLen * sizeof(int)) == 0;
        if (!same) {
            printf("Catatan: path berbeda tetapi cost sama (ada beberapa rute terpendek).\n");
        }
    }
    printf("\nCatatan: Ordinary Dijkstra menghitung semua vertex yang terjangkau "
           "(tidak berhenti di destination),\nsedangkan Bidirectional berhenti begitu "
           "rute terbaik terbukti. Bandingkan visited dengan hati-hati.\n");

    freeRun(&a);
    freeRun(&b);
}

/* ------------------------------------------------------------------ */
/* Benchmark                                                          */
/* ------------------------------------------------------------------ */

static void runBenchmark(unsigned int seed) {
    const int sizes[] = {5, 8, 10, 20, 30, 50};
    const int numSizes = (int)(sizeof sizes / sizeof sizes[0]);
    const int numPairs = 20;

    printf("\nBenchmark (seed %u, %d pasang source-destination per ukuran grid).\n", seed, numPairs);
    printf("Pasangan pertama selalu sudut ke sudut (0 -> n-1), sisanya acak.\n");
    printf("Nilai adalah rata-rata. Waktu dalam mikrodetik per query.\n\n");
    printf("%-7s %6s %6s | %9s %7s %7s %7s | %11s %11s\n",
           "Grid", "Vertex", "Match", "Ord.vis", "Bi.fwd", "Bi.bwd", "Bi.sum",
           "Ord.time", "Bi.time");
    printf("---------------------------------------------------------------------------------------\n");

    for (int si = 0; si < numSizes; si++) {
        int size = sizes[si];
        Graph *g = buildGrid(size, seed + (unsigned int)size, 0);
        if (g == NULL) {
            printf("Gagal membuat grid %dx%d\n", size, size);
            continue;
        }

        const int n = g->numVertices;
        int reps = 20000 / n;
        if (reps < 20) reps = 20;

        double sumOrdVis = 0, sumFwd = 0, sumBwd = 0, sumOrdT = 0, sumBiT = 0;
        int matches = 0, valid = 0;

        for (int p = 0; p < numPairs; p++) {
            int s, d;
            if (p == 0) {
                s = 0;
                d = n - 1;
            } else {
                s = rand() % n;
                do {
                    d = rand() % n;
                } while (d == s);
            }

            Run a, b;
            if (!runOrdinary(g, s, d, reps, &a)) {
                continue;
            }
            if (!runBidirectional(g, s, d, reps, &b)) {
                freeRun(&a);
                continue;
            }

            if (a.found == b.found && (!a.found || a.cost == b.cost)) {
                matches++;
            }
            valid++;
            sumOrdVis += a.visitedA;
            sumFwd += b.visitedA;
            sumBwd += b.visitedB;
            sumOrdT += a.usec;
            sumBiT += b.usec;
            freeRun(&a);
            freeRun(&b);
        }

        if (valid > 0) {
            char label[16], matchStr[16];
            snprintf(label, sizeof label, "%dx%d", size, size);
            snprintf(matchStr, sizeof matchStr, "%d/%d", matches, valid);
            printf("%-7s %6d %6s | %9.1f %7.1f %7.1f %7.1f | %11.3f %11.3f\n",
                   label, n, matchStr,
                   sumOrdVis / valid, sumFwd / valid, sumBwd / valid,
                   (sumFwd + sumBwd) / valid, sumOrdT / valid, sumBiT / valid);
        }
        freeGraph(g);
    }

    printf("\nMatch = jumlah query dengan cost sama / jumlah query yang dijalankan.\n");
    printf("Ord.vis = semua vertex terjangkau (Ordinary tidak berhenti di destination).\n");
    printf("Bi.sum = Bi.fwd + Bi.bwd (vertex bisa terhitung di kedua arah).\n");
}

/* ------------------------------------------------------------------ */
/* Self-test: korektness dan kasus tepi                               */
/* ------------------------------------------------------------------ */

static int g_testsRun = 0;
static int g_testsFailed = 0;

static void check(int condition, const char *name) {
    g_testsRun++;
    if (!condition) {
        g_testsFailed++;
        printf("  [FAIL] %s\n", name);
    }
}

/* Bandingkan kedua algoritma pada banyak pasangan di satu graph. */
static void compareRandomPairs(const Graph *g, int pairs, int *runs, int *bad) {
    const int n = g->numVertices;
    char why[96];

    for (int p = 0; p < pairs; p++) {
        int s = rand() % n;
        int d = rand() % n;
        Run a, b;

        if (!runOrdinary(g, s, d, 0, &a)) {
            (*bad)++;
            (*runs)++;
            continue;
        }
        if (!runBidirectional(g, s, d, 0, &b)) {
            freeRun(&a);
            (*bad)++;
            (*runs)++;
            continue;
        }

        (*runs)++;
        int ok = (a.found == b.found) && (!a.found || a.cost == b.cost) &&
                 validatePath(g, &a, s, d, why, sizeof why) &&
                 validatePath(g, &b, s, d, why, sizeof why);
        if (!ok) {
            (*bad)++;
            printf("  [FAIL] s=%d d=%d ordinary=%d bidirectional=%d\n",
                   s, d, a.found ? a.cost : -1, b.found ? b.cost : -1);
        }
        freeRun(&a);
        freeRun(&b);
    }
}

static void runSelfTest(void) {
    g_testsRun = 0;
    g_testsFailed = 0;
    printf("\n--- Self-test ---\n");

    /* 1. Graph acak, berbagai ukuran dan seed */
    {
        const int sizes[] = {5, 8, 10, 15};
        int runs = 0, bad = 0;
        for (int i = 0; i < 4; i++) {
            for (unsigned int seed = 1; seed <= 5; seed++) {
                Graph *g = buildGrid(sizes[i], seed, 0);
                check(g != NULL, "buat grid acak");
                if (g == NULL) continue;
                compareRandomPairs(g, 50, &runs, &bad);
                freeGraph(g);
            }
        }
        printf("1. Grid acak          : %d query, %d tidak cocok\n", runs, bad);
        check(bad == 0, "grid acak: cost dan path harus cocok");
    }

    /* 2. Semua bobot sama (banyak rute terpendek bernilai sama) */
    {
        int runs = 0, bad = 0;
        Graph *g = buildGrid(8, 1, 1);
        check(g != NULL, "buat grid bobot seragam");
        if (g != NULL) {
            compareRandomPairs(g, 200, &runs, &bad);
            freeGraph(g);
        }
        printf("2. Bobot seragam      : %d query, %d tidak cocok\n", runs, bad);
        check(bad == 0, "bobot seragam: cost harus cocok");
    }

    /* 3. Source sama dengan destination */
    {
        Graph *g = buildGrid(5, 1, 0);
        Run a, b;
        int okA = g && runOrdinary(g, 7, 7, 0, &a);
        int okB = g && runBidirectional(g, 7, 7, 0, &b);
        check(okA && okB, "source==destination: kedua algoritma jalan");
        if (okA && okB) {
            check(a.found && a.cost == 0 && a.pathLen == 1 && a.path[0] == 7,
                  "source==destination: ordinary cost 0, path 1 vertex");
            check(b.found && b.cost == 0 && b.pathLen == 1 && b.path[0] == 7,
                  "source==destination: bidirectional cost 0, path 1 vertex");
        }
        if (okA) freeRun(&a);
        if (okB) freeRun(&b);
        freeGraph(g);
        printf("3. Source == dest     : selesai\n");
    }

    /* 4. Input tidak valid harus ditolak dengan aman */
    {
        Graph *g = buildGrid(5, 1, 0);
        if (g != NULL) {
            int n = g->numVertices;
            check(ordinaryDijkstra(g, -1) == NULL, "ordinary: source -1 ditolak");
            check(ordinaryDijkstra(g, n) == NULL, "ordinary: source n ditolak");

            BidirectionalDijkstraResult r1 = bidirectionalDijkstra(g, -1, 3);
            BidirectionalDijkstraResult r2 = bidirectionalDijkstra(g, 0, n);
            BidirectionalDijkstraResult r3 = bidirectionalDijkstra(g, n, 0);
            check(r1.status == BD_DIJKSTRA_INVALID_INPUT, "bidirectional: source -1 ditolak");
            check(r2.status == BD_DIJKSTRA_INVALID_INPUT, "bidirectional: destination n ditolak");
            check(r3.status == BD_DIJKSTRA_INVALID_INPUT, "bidirectional: source n ditolak");
            freeBidirectionalDijkstraResult(&r1);
            freeBidirectionalDijkstraResult(&r2);
            freeBidirectionalDijkstraResult(&r3);

            /* Catatan: untuk destination tidak valid, ordinaryDijkstra sendiri tidak
             * punya parameter destination. Pemeriksaan ada di main (readInt) dan di
             * reconstructOrdinaryDijkstraPath yang mengembalikan -1. */
            OrdinaryDijkstraResult *res = ordinaryDijkstra(g, 0);
            int buf[NUM_VERTICES];
            check(res != NULL, "ordinary: source valid");
            if (res != NULL) {
                check(reconstructOrdinaryDijkstraPath(res, -1, buf, NUM_VERTICES) == -1,
                      "ordinary: destination -1 ditolak");
                check(reconstructOrdinaryDijkstraPath(res, n, buf, NUM_VERTICES) == -1,
                      "ordinary: destination n ditolak");
                freeOrdinaryDijkstraResult(res);
            }
            freeGraph(g);
        }
        printf("4. Input tidak valid  : selesai\n");
    }

    /* 5. Graph tidak terhubung */
    {
        Graph *g = createGraph(6);
        if (g != NULL) {
            addEdge(g, 0, 1, 3);
            addEdge(g, 1, 2, 4);
            addEdge(g, 3, 4, 5);
            addEdge(g, 4, 5, 6);

            Run a, b;
            int okA = runOrdinary(g, 0, 5, 0, &a);
            int okB = runBidirectional(g, 0, 5, 0, &b);
            check(okA && okB, "tidak terhubung: kedua algoritma jalan");
            if (okA && okB) {
                check(!a.found, "tidak terhubung: ordinary melapor tidak ada rute");
                check(!b.found, "tidak terhubung: bidirectional melapor tidak ada rute");
            }
            if (okA) freeRun(&a);
            if (okB) freeRun(&b);

            okA = runOrdinary(g, 0, 2, 0, &a);
            okB = runBidirectional(g, 0, 2, 0, &b);
            if (okA && okB) {
                check(a.found && b.found && a.cost == 7 && b.cost == 7,
                      "komponen yang sama: cost 7");
            }
            if (okA) freeRun(&a);
            if (okB) freeRun(&b);
            freeGraph(g);
        }
        printf("5. Tidak terhubung    : selesai\n");
    }

    printf("\nHasil: %d pemeriksaan, %d gagal.\n", g_testsRun, g_testsFailed);
    printf(g_testsFailed == 0 ? "SEMUA TES LULUS\n" : "ADA TES YANG GAGAL\n");
    printf("(Edge berbobot 0 tidak bisa diuji: addEdge menolak weight <= 0.)\n");
}

/* ------------------------------------------------------------------ */
/* Main                                                               */
/* ------------------------------------------------------------------ */

static void printMenu(int size, unsigned int seed) {
    printf("\n================================\n");
    printf("       ROUTE PLANNING SYSTEM\n");
    printf("================================\n");
    printf("Grid saat ini: %dx%d, seed %u\n\n", size, size, seed);
    printf("1. Display graph\n");
    printf("2. Find route using Ordinary Dijkstra\n");
    printf("3. Find route using Bidirectional Dijkstra\n");
    printf("4. Compare both algorithms\n");
    printf("5. Benchmark (beberapa ukuran grid)\n");
    printf("6. Self-test (korektness dan kasus tepi)\n");
    printf("7. Change grid size / seed\n");
    printf("0. Exit\n\n");
}

int main(void) {
    int size = GRID_SIZE;
    unsigned int seed = 1;
    Graph *g = buildGrid(size, seed, 0);

    if (g == NULL) {
        printf("Gagal membuat graph.\n");
        return 1;
    }

    for (;;) {
        int choice;
        printMenu(size, seed);
        if (!readInt("Choice: ", 0, 7, &choice)) {
            break;
        }

        if (choice == 0) {
            break;
        }

        int s, d;
        switch (choice) {
        case 1:
            printGrid(g, size);
            break;
        case 2:
            if (askQuery(g, &s, &d)) showOrdinary(g, s, d);
            break;
        case 3:
            if (askQuery(g, &s, &d)) showBidirectional(g, s, d);
            break;
        case 4:
            if (askQuery(g, &s, &d)) compareBoth(g, s, d);
            break;
        case 5:
            runBenchmark(seed);
            break;
        case 6:
            runSelfTest();
            break;
        case 7: {
            int newSize, newSeed;
            if (!readInt("Ukuran grid (2-100): ", 2, 100, &newSize)) break;
            if (!readInt("Seed (angka, mis. 1): ", 0, INT_MAX, &newSeed)) break;

            Graph *ng = buildGrid(newSize, (unsigned int)newSeed, 0);
            if (ng == NULL) {
                printf("Gagal membuat grid baru. Grid lama dipertahankan.\n");
            } else {
                freeGraph(g);
                g = ng;
                size = newSize;
                seed = (unsigned int)newSeed;
                printf("Grid diganti menjadi %dx%d.\n", size, size);
            }
            break;
        }
        }
    }

    freeGraph(g);
    printf("Selesai.\n");
    return 0;
}
