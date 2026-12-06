// =============================================================================
//  m5_map.h - Module M5: Campus Map (weighted undirected graph)
//
//  Stored as an ARRAY OF LINKED LISTS (adjacency list). Each walkway is stored twice,
//  once under each building. A 15x15 matrix is also kept, ONLY to compare memory.
//
//    operation          what it does                       time         extra memory
//    addEdge(a,b,w)     add a walkway (both directions)    O(1)         -
//    bfs(s,t)           fewest walkways                    O(V+E)       O(V)
//    dfs(s)             which buildings are reachable      O(V+E)       O(V) call stack
//    dijkstra(s,t)      shortest distance (array scan)     O(V^2)       O(V)
//    prim()             cheapest connecting network        O(V^2)       O(V)
//    kruskal()          same result: sort + union-find     O(E^2) sort  O(E)
//
//  List vs matrix: memory O(V+E) vs O(V^2), BFS/DFS O(V+E) vs O(V^2). At only 15
//  buildings the byte counts are almost equal (each list node carries a pointer).
// =============================================================================
#pragma once
#include "common.h"

namespace m5 {

const int N = 15;            // buildings
const int NUM_EDGES = 25;    // walkways in the data below
const int INF = 1000000000;

static const char* NAME[N] = {
    "Main Gate", "Admin Block", "Cafeteria", "Mosque", "Bus Stop", "CS Dept", "Library",
    "Auditorium", "Physics Lab", "Workshop", "Hostel A", "Hostel B", "Sports Complex",
    "Medical Center", "Parking"};
// Where each building is drawn in the viewer (x, y on a 0-100 grid). Replace with your campus.
static const int POS[N][2] = {
    {50, 92}, {28, 76}, {62, 74}, {10, 62}, {82, 88}, {55, 54}, {32, 50}, {14, 32},
    {60, 36}, {82, 24}, {90, 66}, {90, 42}, {60, 10}, {22, 10}, {66, 94}};
// {building, building, metres}. Replace with the walkways from your own sketch.
static const int EDGES[NUM_EDGES][3] = {
    {0, 1, 120},  {0, 2, 90},   {0, 4, 70},   {0, 14, 60},  {1, 6, 150},
    {1, 3, 100},  {2, 5, 60},   {2, 3, 110},  {5, 6, 80},   {5, 8, 70},
    {6, 7, 90},   {6, 8, 120},  {7, 12, 200}, {7, 13, 130}, {8, 9, 80},
    {9, 12, 150}, {10, 11, 50}, {10, 2, 150}, {11, 12, 140}, {12, 13, 110},
    {13, 6, 140}, {4, 14, 50},  {4, 10, 220}, {1, 2, 80},   {9, 11, 170}};

struct Node { int to, w; Node* next; };   // one walkway as seen from one building
struct WEdge { int a, b, w; };

static Node* adj[N];                      // adj[i] = list of walkways leaving building i
static int MAT[N][N];                     // adjacency matrix, only for the memory comparison
static int listNodes = 0;
static WEdge active[NUM_EDGES];           // walkways that exist (used by Kruskal and totals)
static int activeCount = 0;

static void reset() {
    for (int i = 0; i < N; i++) {
        while (adj[i]) { Node* x = adj[i]; adj[i] = x->next; delete x; }
        for (int j = 0; j < N; j++) MAT[i][j] = 0;
    }
    listNodes = 0; activeCount = 0;
}
static void addEdge(int a, int b, int w) {
    adj[a] = new Node{b, w, adj[a]};      // a -> b
    adj[b] = new Node{a, w, adj[b]};      // b -> a
    MAT[a][b] = MAT[b][a] = w;
    listNodes += 2;
    active[activeCount++] = WEdge{a, b, w};
}
// disconnected = true leaves Hostel B (building 11) without any walkway, to test reachability
static void build(bool disconnected) {
    reset();
    for (int i = 0; i < NUM_EDGES; i++) {
        if (disconnected && (EDGES[i][0] == 11 || EDGES[i][1] == 11)) continue;
        addEdge(EDGES[i][0], EDGES[i][1], EDGES[i][2]);
    }
}
static int totalWalkways() { int s = 0; for (int i = 0; i < activeCount; i++) s += active[i].w; return s; }

struct PathResult { bool found; int path[N]; int len; int hops; int dist; Counters c; };
struct MstResult { int ea[N], eb[N], ew[N]; int count; int total; bool connected; Counters c; };
struct DfsResult { int start; int order[N]; int count; bool reached[N]; Counters c; };

static void tr(Trace& t, const char* kind, int node, int a, int b, const char* fmt, ...) {
    char buf[110];
    va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    t.add(kind, node, a, b, "", "%s", buf);
}
static void buildPath(PathResult& r, const int* parent, int t) {
    int tmp[N], n = 0;
    for (int v = t; v != -1 && n < N; v = parent[v]) tmp[n++] = v;
    r.len = n;
    for (int i = 0; i < n; i++) r.path[i] = tmp[n - 1 - i];
    r.hops = n - 1; r.dist = 0;
    for (int i = 0; i < n - 1; i++) r.dist += MAT[r.path[i]][r.path[i + 1]];
}

// BFS: queue = plain array. Spreads out one walkway at a time, so the first time it
// reaches the target is the route with the fewest walkways.
static PathResult bfs(int s, int t, Trace& tc) {
    PathResult r{}; tc.clear(); zero(r.c);
    int parent[N], q[N], head = 0, tail = 0; bool seen[N];
    for (int i = 0; i < N; i++) { parent[i] = -1; seen[i] = false; }
    q[tail++] = s; seen[s] = true;
    while (head < tail) {
        int u = q[head++]; r.c.nodesVisited++;
        tr(tc, "visit", u, -1, -1, "Take %s from the front of the queue", NAME[u]);
        if (u == t) { tr(tc, "done", u, -1, -1, "Reached %s, stop", NAME[t]); break; }
        for (Node* p = adj[u]; p; p = p->next) {
            r.c.edgesChecked++;
            if (!seen[p->to]) {
                seen[p->to] = true; parent[p->to] = u; q[tail++] = p->to;
                tr(tc, "add", p->to, u, p->to, "%s -> %s: new building, put it in the queue", NAME[u], NAME[p->to]);
            } else {
                tr(tc, "skip", p->to, u, p->to, "%s -> %s: already seen, skip", NAME[u], NAME[p->to]);
            }
        }
    }
    r.found = seen[t];
    if (r.found) buildPath(r, parent, t);
    return r;
}

static void dfsRec(int u, int from, DfsResult& r, Trace& tc) {
    r.reached[u] = true; r.order[r.count++] = u; r.c.nodesVisited++;
    if (from >= 0) tr(tc, "visit", u, from, u, "Walk %s -> %s (go deeper)", NAME[from], NAME[u]);
    else tr(tc, "visit", u, -1, -1, "Start at %s", NAME[u]);
    for (Node* p = adj[u]; p; p = p->next) {
        r.c.edgesChecked++;
        if (!r.reached[p->to]) dfsRec(p->to, u, r, tc);
        else tr(tc, "skip", p->to, u, p->to, "%s -> %s: already visited, skip", NAME[u], NAME[p->to]);
    }
    if (from >= 0) tr(tc, "back", from, -1, -1, "Nothing new at %s, back to %s", NAME[u], NAME[from]);
}
static DfsResult dfs(int s, Trace& tc) {
    DfsResult r{}; tc.clear(); zero(r.c); r.start = s;
    dfsRec(s, -1, r, tc);
    return r;
}

// Dijkstra: like BFS but always finishes the CLOSEST unfinished building first.
// "Relaxing" = checking whether going through u gives a neighbour a shorter distance.
static PathResult dijkstra(int s, int t, Trace& tc) {
    PathResult r{}; tc.clear(); zero(r.c);
    int dist[N], parent[N]; bool done[N];
    for (int i = 0; i < N; i++) { dist[i] = INF; parent[i] = -1; done[i] = false; }
    dist[s] = 0;
    for (int k = 0; k < N; k++) {
        int u = -1;
        for (int i = 0; i < N; i++) if (!done[i]) { r.c.comparisons++; if (u < 0 || dist[i] < dist[u]) u = i; }
        if (u < 0 || dist[u] == INF) break;
        done[u] = true; r.c.nodesVisited++;
        tr(tc, "visit", u, -1, -1, "Closest unfinished building: %s (%d m from start)", NAME[u], dist[u]);
        if (u == t) { tr(tc, "done", u, -1, -1, "Reached %s, stop", NAME[t]); break; }
        for (Node* p = adj[u]; p; p = p->next) {
            r.c.edgesChecked++;
            if (!done[p->to] && dist[u] + p->w < dist[p->to]) {
                dist[p->to] = dist[u] + p->w; parent[p->to] = u;
                tr(tc, "relax", p->to, u, p->to, "%s via %s is now %d m (shorter)", NAME[p->to], NAME[u], dist[p->to]);
            } else {
                tr(tc, "skip", p->to, u, p->to, "%s -> %s: no improvement", NAME[u], NAME[p->to]);
            }
        }
    }
    r.found = (dist[t] != INF);
    if (r.found) buildPath(r, parent, t);
    return r;
}

// Prim: grow ONE tree from Main Gate, always adding the cheapest walkway that reaches a new building.
static MstResult prim(Trace& tc) {
    MstResult r{}; tc.clear(); zero(r.c); r.connected = true;
    int key[N], par[N]; bool in[N];
    for (int i = 0; i < N; i++) { key[i] = INF; par[i] = -1; in[i] = false; }
    key[0] = 0;
    for (int k = 0; k < N; k++) {
        int u = -1;
        for (int i = 0; i < N; i++) if (!in[i]) { r.c.comparisons++; if (u < 0 || key[i] < key[u]) u = i; }
        if (u < 0 || key[u] == INF) { r.connected = false; break; }
        in[u] = true; r.c.nodesVisited++;
        if (par[u] >= 0) {
            r.ea[r.count] = par[u]; r.eb[r.count] = u; r.ew[r.count] = key[u]; r.count++;
            r.total += key[u];
            tr(tc, "visit", u, par[u], u, "Cheapest walkway out of the tree: %s - %s (%d m)", NAME[par[u]], NAME[u], key[u]);
        } else {
            tr(tc, "visit", u, -1, -1, "Start the tree at %s", NAME[u]);
        }
        for (Node* p = adj[u]; p; p = p->next) {
            r.c.edgesChecked++;
            if (!in[p->to] && p->w < key[p->to]) {
                key[p->to] = p->w; par[p->to] = u;
                tr(tc, "relax", p->to, u, p->to, "%s: cheapest link to the tree is now %d m via %s", NAME[p->to], p->w, NAME[u]);
            }
        }
    }
    if (r.count < N - 1) r.connected = false;
    return r;
}

// Kruskal: sort all walkways shortest first (own insertion sort), take each unless it makes a loop.
// Union-find answers "are these two buildings already connected?" in almost O(1).
static int ufFind(int* uf, int x, Counters& c) {
    while (uf[x] != x) { uf[x] = uf[uf[x]]; x = uf[x]; c.comparisons++; }   // path halving
    return x;
}
static MstResult kruskal(Trace& tc) {
    MstResult r{}; tc.clear(); zero(r.c);
    WEdge es[NUM_EDGES];
    for (int i = 0; i < activeCount; i++) es[i] = active[i];
    for (int i = 1; i < activeCount; i++) {
        WEdge key = es[i]; int j = i - 1;
        while (j >= 0) {
            r.c.comparisons++;
            if (es[j].w > key.w) { es[j + 1] = es[j]; j--; } else break;
        }
        es[j + 1] = key;
    }
    tr(tc, "visit", -1, -1, -1, "Sorted all %d walkways from shortest to longest", activeCount);
    int uf[N]; for (int i = 0; i < N; i++) uf[i] = i;
    for (int i = 0; i < activeCount && r.count < N - 1; i++) {
        r.c.edgesChecked++;
        int ra = ufFind(uf, es[i].a, r.c), rb = ufFind(uf, es[i].b, r.c);
        if (ra != rb) {
            uf[ra] = rb;
            r.ea[r.count] = es[i].a; r.eb[r.count] = es[i].b; r.ew[r.count] = es[i].w; r.count++;
            r.total += es[i].w;
            tr(tc, "add", -1, es[i].a, es[i].b, "Take %s - %s (%d m): joins two separate groups", NAME[es[i].a], NAME[es[i].b], es[i].w);
        } else {
            tr(tc, "reject", -1, es[i].a, es[i].b, "Skip %s - %s (%d m): would make a loop", NAME[es[i].a], NAME[es[i].b], es[i].w);
        }
    }
    r.connected = (r.count == N - 1);
    return r;
}

// ---- printing helpers used by the menu ----
static void printCounters(const Counters& c) {
    printf("  Work done: %ld buildings visited, %ld walkways checked, %ld comparisons\n",
           c.nodesVisited, c.edgesChecked, c.comparisons);
}
static void printRoute(const char* label, const PathResult& r, int s, int t) {
    printf("\n[%s]\n", label);
    if (!r.found) { printf("  No route: %s cannot be reached from %s.\n", NAME[t], NAME[s]); return; }
    printf("  ");
    for (int i = 0; i < r.len; i++) printf("%s%s", NAME[r.path[i]], i < r.len - 1 ? " -> " : "\n");
    printf("  Walkways: %d    Distance: %d m\n", r.hops, r.dist);
    printCounters(r.c);
}
static void printMst(const char* label, const MstResult& r) {
    printf("\n[%s] Cheapest walkway network\n", label);
    for (int i = 0; i < r.count; i++) printf("  %-15s -- %-15s %4d m\n", NAME[r.ea[i]], NAME[r.eb[i]], r.ew[i]);
    printf("  Edges used: %d (a tree over %d buildings needs %d)\n", r.count, N, N - 1);
    if (!r.connected) printf("  WARNING: the campus is not fully connected, so this covers only what Main Gate can reach.\n");
    printf("  MST total: %d m    Total of all %d walkways: %d m    Saved: %d m\n",
           r.total, activeCount, totalWalkways(), totalWalkways() - r.total);
    printCounters(r.c);
}
static void listBuildings() {
    printf("\nBuildings\n");
    for (int i = 0; i < N; i++) printf("  %2d  %s\n", i, NAME[i]);
}
static void showMap() {
    printf("\nMap (adjacency list: each building and the walkways leaving it)\n");
    for (int i = 0; i < N; i++) {
        printf("  %2d %-15s", i, NAME[i]);
        for (Node* p = adj[i]; p; p = p->next) printf(" -> %s (%d m)", NAME[p->to], p->w);
        printf("\n");
    }
}
struct MemoryInfo { int listBytes, matBytes, usedCells; };
static MemoryInfo memoryInfo() {
    MemoryInfo m;
    m.listBytes = listNodes * (int)sizeof(Node) + N * (int)sizeof(Node*);
    m.matBytes = N * N * (int)sizeof(int);
    m.usedCells = 0;
    for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) if (MAT[i][j]) m.usedCells++;
    return m;
}
static void memoryCompare() {
    MemoryInfo m = memoryInfo();
    printf("\nAdjacency list vs adjacency matrix for this map\n");
    printf("  List  : %d nodes x %d bytes + %d head pointers = %d bytes\n", listNodes, (int)sizeof(Node), N, m.listBytes);
    printf("  Matrix: %d x %d cells x %d bytes = %d bytes (%d of %d cells used)\n", N, N, (int)sizeof(int), m.matBytes, m.usedCells, N * N);
    printf("  At this size the two are about the same in bytes. They differ as the map grows:\n");
    printf("    memory     : list O(V+E)   matrix O(V^2)\n");
    printf("    BFS / DFS  : list O(V+E)   matrix O(V^2)   (a matrix must scan a whole row to find neighbours)\n");
    printf("    'is there a walkway A-B?': matrix O(1)   list O(degree of A)\n");
}

}  // namespace m5
