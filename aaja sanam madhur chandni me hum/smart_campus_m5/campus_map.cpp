// =============================================================================
//  campus_map.cpp  -  Module M5: Campus Map   (Smart Campus Assistant, DSA CCP)
//  Author: Afaq Ahmad
//
//  RULES FOLLOWED: no STL containers and no library algorithms in this file.
//  Only plain arrays, structs and pointers are used. <cstdio>, <cstring> and
//  <cstdarg> are used only for input, printing and writing the export file.
//
//  ADT: CampusGraph (undirected, weighted, stored as an array of linked lists)
//
//    operation          what it does                        time         extra memory
//    addEdge(a,b,w)     add a walkway (stored both ways)    O(1)         -
//    bfs(s,t)           fewest walkways                     O(V+E)       O(V)
//    dfs(s)             which buildings are reachable       O(V+E)       O(V) call stack
//    dijkstra(s,t)      shortest distance (array scan)      O(V^2)       O(V)
//    prim()             cheapest connecting network         O(V^2)       O(V)
//    kruskal()          same result: sort + union-find      O(E^2) sort  O(E)
//
//  Why an adjacency LIST and not a matrix: the list grows with O(V+E) memory and
//  BFS/DFS run in O(V+E), the matrix needs O(V^2) memory and O(V^2) traversals.
//  Only 50 of the 225 matrix cells are used here. BUT at just 15 buildings the byte
//  counts are almost equal (each list node carries a pointer), so the list wins on
//  how it scales and on speed, not on bytes for this small map. Option 9 prints it.
//
//  Every algorithm fills a Counters struct and a Trace (one line per step).
//  The trace is what the HTML viewer replays, so the GUI never runs any algorithm.
//
//  Build:  g++ -std=c++11 -Wall -Wextra -o campus_map campus_map.cpp
//  Run:    ./campus_map                 (normal)
//          ./campus_map --disconnected  (leaves Hostel B unconnected, to test reachability)
// =============================================================================
#include <cstdio>
#include <cstring>
#include <cstdarg>

const int N = 15;            // buildings
const int NUM_EDGES = 25;    // walkways in the data below
const int INF = 1000000000;
const int MAXEV = 400;       // max trace lines kept per algorithm

const char* NAME[N] = {
    "Main Gate", "Admin Block", "Cafeteria", "Mosque", "Bus Stop", "CS Dept", "Library",
    "Auditorium", "Physics Lab", "Workshop", "Hostel A", "Hostel B", "Sports Complex",
    "Medical Center", "Parking"};

// Where each building is drawn in the viewer (x, y on a 0-100 grid). Replace with your campus.
const int POS[N][2] = {
    {50, 92}, {28, 76}, {62, 74}, {10, 62}, {82, 88}, {55, 54}, {32, 50}, {14, 32},
    {60, 36}, {82, 24}, {90, 66}, {90, 42}, {60, 10}, {22, 10}, {66, 94}};

// {building, building, metres}. Replace with the walkways from your own sketch.
const int EDGES[NUM_EDGES][3] = {
    {0, 1, 120},  {0, 2, 90},   {0, 4, 70},   {0, 14, 60},  {1, 6, 150},
    {1, 3, 100},  {2, 5, 60},   {2, 3, 110},  {5, 6, 80},   {5, 8, 70},
    {6, 7, 90},   {6, 8, 120},  {7, 12, 200}, {7, 13, 130}, {8, 9, 80},
    {9, 12, 150}, {10, 11, 50}, {10, 2, 150}, {11, 12, 140}, {12, 13, 110},
    {13, 6, 140}, {4, 14, 50},  {4, 10, 220}, {1, 2, 80},   {9, 11, 170}};

// ---------------------------------------------------------------- bookkeeping
struct Counters { int nodesVisited, edgesChecked, comparisons; };

struct Event {            // one step of an algorithm, replayed by the viewer
    char kind[8];         // visit, add, relax, skip, reject, back, done
    int node, a, b;       // node = building in focus, (a,b) = walkway in focus, -1 if none
    char text[100];
};
struct Trace { Event ev[MAXEV]; int n; };

static void tr(Trace& t, const char* kind, int node, int a, int b, const char* fmt, ...) {
    if (t.n >= MAXEV) return;
    Event& e = t.ev[t.n++];
    snprintf(e.kind, sizeof e.kind, "%s", kind);
    e.node = node; e.a = a; e.b = b;
    va_list ap; va_start(ap, fmt); vsnprintf(e.text, sizeof e.text, fmt, ap); va_end(ap);
}

// ---------------------------------------------------------------- the graph
struct Node { int to, w; Node* next; };   // one walkway as seen from one building
Node* adj[N];                             // adj[i] = list of walkways leaving building i
int MAT[N][N];                            // adjacency matrix, ONLY kept to compare memory
int listNodes = 0;                        // how many list nodes exist (2 per walkway)

struct WEdge { int a, b, w; };
WEdge active[NUM_EDGES];                  // walkways that actually exist (for Kruskal, totals)
int activeCount = 0;

static void addEdge(int a, int b, int w) {
    adj[a] = new Node{b, w, adj[a]};      // a -> b
    adj[b] = new Node{a, w, adj[b]};      // b -> a
    MAT[a][b] = MAT[b][a] = w;
    listNodes += 2;
    active[activeCount++] = WEdge{a, b, w};
}

static void buildGraph(bool disconnected) {
    for (int i = 0; i < N; i++) adj[i] = nullptr;
    for (int i = 0; i < NUM_EDGES; i++) {
        if (disconnected && (EDGES[i][0] == 11 || EDGES[i][1] == 11)) continue;  // Hostel B
        addEdge(EDGES[i][0], EDGES[i][1], EDGES[i][2]);
    }
}

static int totalWalkways() { int s = 0; for (int i = 0; i < activeCount; i++) s += active[i].w; return s; }

// ---------------------------------------------------------------- results
struct PathResult { bool found; int path[N]; int len; int hops; int dist; Counters c; };
struct MstResult  { int ea[N], eb[N], ew[N]; int count; int total; bool connected; Counters c; };
struct DfsResult  { int start; int order[N]; int count; bool reached[N]; Counters c; };

static void buildPath(PathResult& r, const int* parent, int t) {
    int tmp[N], n = 0;
    for (int v = t; v != -1 && n < N; v = parent[v]) tmp[n++] = v;
    r.len = n;
    for (int i = 0; i < n; i++) r.path[i] = tmp[n - 1 - i];
    r.hops = n - 1;
    r.dist = 0;
    for (int i = 0; i < n - 1; i++) r.dist += MAT[r.path[i]][r.path[i + 1]];
}

// ---------------------------------------------------------------- BFS
// Queue = plain array. Spreads out one walkway at a time, so the first time it
// reaches the target is the route with the fewest walkways.
static PathResult bfs(int s, int t, Trace& tc) {
    PathResult r{}; tc.n = 0;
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

// ---------------------------------------------------------------- DFS
static void dfsRec(int u, int from, DfsResult& r, Trace& tc) {
    r.reached[u] = true; r.order[r.count++] = u; r.c.nodesVisited++;
    if (from >= 0) tr(tc, "visit", u, from, u, "Walk %s -> %s (go deeper)", NAME[from], NAME[u]);
    else           tr(tc, "visit", u, -1, -1, "Start at %s", NAME[u]);
    for (Node* p = adj[u]; p; p = p->next) {
        r.c.edgesChecked++;
        if (!r.reached[p->to]) dfsRec(p->to, u, r, tc);
        else tr(tc, "skip", p->to, u, p->to, "%s -> %s: already visited, skip", NAME[u], NAME[p->to]);
    }
    if (from >= 0) tr(tc, "back", from, -1, -1, "Nothing new at %s, back to %s", NAME[u], NAME[from]);
}
static DfsResult dfs(int s, Trace& tc) {
    DfsResult r{}; tc.n = 0; r.start = s;
    dfsRec(s, -1, r, tc);
    return r;
}

// ---------------------------------------------------------------- Dijkstra
// Same idea as BFS but always finishes the CLOSEST unfinished building first.
// "Relaxing" = checking whether going through u gives a neighbour a shorter distance.
static PathResult dijkstra(int s, int t, Trace& tc) {
    PathResult r{}; tc.n = 0;
    int dist[N], parent[N]; bool done[N];
    for (int i = 0; i < N; i++) { dist[i] = INF; parent[i] = -1; done[i] = false; }
    dist[s] = 0;
    for (int k = 0; k < N; k++) {
        int u = -1;
        for (int i = 0; i < N; i++) if (!done[i]) { r.c.comparisons++; if (u < 0 || dist[i] < dist[u]) u = i; }
        if (u < 0 || dist[u] == INF) break;          // the rest cannot be reached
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

// ---------------------------------------------------------------- Prim
// Grow ONE tree from Main Gate: always add the cheapest walkway that reaches a new building.
static MstResult prim(Trace& tc) {
    MstResult r{}; tc.n = 0; r.connected = true;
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

// ---------------------------------------------------------------- Kruskal
// Sort all walkways shortest first (own insertion sort), take each one unless it makes a loop.
// Union-find answers "are these two buildings already connected?" in almost O(1).
static int ufFind(int* uf, int x, Counters& c) {
    while (uf[x] != x) { uf[x] = uf[uf[x]]; x = uf[x]; c.comparisons++; }  // path halving
    return x;
}
static MstResult kruskal(Trace& tc) {
    MstResult r{}; tc.n = 0;
    WEdge es[NUM_EDGES];
    for (int i = 0; i < activeCount; i++) es[i] = active[i];
    for (int i = 1; i < activeCount; i++) {                 // insertion sort by length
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

// ---------------------------------------------------------------- printing
static Trace trBfs, trDij, trDfs, trPrim, trKru;
static bool g_verbose = false, g_eof = false;

static void printCounters(const Counters& c) {
    printf("  Work done: %d buildings visited, %d walkways checked, %d comparisons\n",
           c.nodesVisited, c.edgesChecked, c.comparisons);
}
static void printTrace(const Trace& t) {
    if (!g_verbose) return;
    for (int i = 0; i < t.n; i++) printf("    step %2d | %s\n", i + 1, t.ev[i].text);
}
static void printRoute(const char* label, const PathResult& r, int s, int t, const Trace& tc) {
    printf("\n[%s]\n", label);
    if (!r.found) { printf("  No route: %s cannot be reached from %s.\n", NAME[t], NAME[s]); return; }
    printf("  ");
    for (int i = 0; i < r.len; i++) printf("%s%s", NAME[r.path[i]], i < r.len - 1 ? " -> " : "\n");
    printf("  Walkways: %d    Distance: %d m\n", r.hops, r.dist);
    printCounters(r.c);
    printTrace(tc);
}
static void printMst(const char* label, const MstResult& r, const Trace& tc) {
    printf("\n[%s] Cheapest walkway network\n", label);
    for (int i = 0; i < r.count; i++)
        printf("  %-15s -- %-15s %4d m\n", NAME[r.ea[i]], NAME[r.eb[i]], r.ew[i]);
    printf("  Edges used: %d (a tree over %d buildings needs %d)\n", r.count, N, N - 1);
    if (!r.connected) printf("  WARNING: the campus is not fully connected, so this only covers what Main Gate can reach.\n");
    printf("  MST total: %d m    Total of all %d walkways: %d m    Saved: %d m\n",
           r.total, activeCount, totalWalkways(), totalWalkways() - r.total);
    printCounters(r.c);
    printTrace(tc);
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
static void memoryCompare() {
    int listBytes = listNodes * (int)sizeof(Node) + N * (int)sizeof(Node*);
    int matBytes = N * N * (int)sizeof(int);
    int used = 0;
    for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) if (MAT[i][j]) used++;
    printf("\nAdjacency list vs adjacency matrix for this map\n");
    printf("  List  : %d nodes x %d bytes + %d head pointers = %d bytes\n", listNodes, (int)sizeof(Node), N, listBytes);
    printf("  Matrix: %d x %d cells x %d bytes = %d bytes (%d of %d cells used)\n", N, N, (int)sizeof(int), matBytes, used, N * N);
    printf("  At this size the two are about the same in bytes. They differ as the map grows:\n");
    printf("    memory     : list O(V+E)   matrix O(V^2)\n");
    printf("    BFS / DFS  : list O(V+E)   matrix O(V^2)   (a matrix must scan a whole row to find neighbours)\n");
    printf("    'is there a walkway A-B?': matrix O(1)   list O(degree of A)\n");
}

// ---------------------------------------------------------------- input
static int readInt(const char* prompt, int lo, int hi) {
    char line[64];
    for (;;) {
        printf("%s", prompt); fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) { g_eof = true; return -1; }
        int v; char extra;
        if (sscanf(line, "%d %c", &v, &extra) == 1 && v >= lo && v <= hi) return v;
        printf("  Please enter a whole number from %d to %d.\n", lo, hi);
    }
}

// ---------------------------------------------------------------- export for the viewer
static void jCounters(FILE* f, const Counters& c) {
    fprintf(f, "{\"nodes\":%d,\"edges\":%d,\"comparisons\":%d}", c.nodesVisited, c.edgesChecked, c.comparisons);
}
static void jTrace(FILE* f, const Trace& t) {
    fprintf(f, "[");
    for (int i = 0; i < t.n; i++) {
        const Event& e = t.ev[i];
        fprintf(f, "%s{\"kind\":\"%s\",\"node\":%d,\"a\":%d,\"b\":%d,\"text\":\"%s\"}",
                i ? "," : "", e.kind, e.node, e.a, e.b, e.text);
    }
    fprintf(f, "]");
}
static void jInts(FILE* f, const int* a, int n) {
    fprintf(f, "[");
    for (int i = 0; i < n; i++) fprintf(f, "%s%d", i ? "," : "", a[i]);
    fprintf(f, "]");
}
static void jPath(FILE* f, const PathResult& r, const Trace& t) {
    fprintf(f, "{\"found\":%s,\"hops\":%d,\"dist\":%d,\"path\":", r.found ? "true" : "false", r.hops, r.dist);
    jInts(f, r.path, r.found ? r.len : 0);
    fprintf(f, ",\"counters\":"); jCounters(f, r.c);
    fprintf(f, ",\"trace\":"); jTrace(f, t); fprintf(f, "}");
}
static void jMst(FILE* f, const MstResult& r, const Trace& t) {
    fprintf(f, "{\"total\":%d,\"count\":%d,\"connected\":%s,\"edges\":[", r.total, r.count, r.connected ? "true" : "false");
    for (int i = 0; i < r.count; i++)
        fprintf(f, "%s{\"a\":%d,\"b\":%d,\"w\":%d}", i ? "," : "", r.ea[i], r.eb[i], r.ew[i]);
    fprintf(f, "],\"counters\":"); jCounters(f, r.c);
    fprintf(f, ",\"trace\":"); jTrace(f, t); fprintf(f, "}");
}
static bool exportJson(int s, int t, const char* file) {
    PathResult b = bfs(s, t, trBfs), d = dijkstra(s, t, trDij);
    DfsResult g = dfs(s, trDfs);
    MstResult p = prim(trPrim), k = kruskal(trKru);
    FILE* f = fopen(file, "w");
    if (!f) return false;
    fprintf(f, "{\"buildings\":[");
    for (int i = 0; i < N; i++)
        fprintf(f, "%s{\"id\":%d,\"name\":\"%s\",\"x\":%d,\"y\":%d}", i ? "," : "", i, NAME[i], POS[i][0], POS[i][1]);
    fprintf(f, "],\"edges\":[");
    for (int i = 0; i < activeCount; i++)
        fprintf(f, "%s{\"a\":%d,\"b\":%d,\"w\":%d}", i ? "," : "", active[i].a, active[i].b, active[i].w);
    fprintf(f, "],\"totalWalkways\":%d,\"from\":%d,\"to\":%d,\"bfs\":", totalWalkways(), s, t);
    jPath(f, b, trBfs);
    fprintf(f, ",\"dijkstra\":"); jPath(f, d, trDij);
    int unreachable[N], nu = 0;
    for (int i = 0; i < N; i++) if (!g.reached[i]) unreachable[nu++] = i;
    fprintf(f, ",\"dfs\":{\"start\":%d,\"reached\":%d,\"order\":", g.start, g.count);
    jInts(f, g.order, g.count);
    fprintf(f, ",\"unreachable\":"); jInts(f, unreachable, nu);
    fprintf(f, ",\"counters\":"); jCounters(f, g.c);
    fprintf(f, ",\"trace\":"); jTrace(f, trDfs); fprintf(f, "}");
    fprintf(f, ",\"prim\":"); jMst(f, p, trPrim);
    fprintf(f, ",\"kruskal\":"); jMst(f, k, trKru);
    fprintf(f, "}\n");
    fclose(f);
    return true;
}

// ---------------------------------------------------------------- menu
int main(int argc, char** argv) {
    bool disconnected = (argc > 1 && strcmp(argv[1], "--disconnected") == 0);
    buildGraph(disconnected);
    printf("=== CAMPUS MAP (M5) ===  %d buildings, %d walkways%s\n", N, activeCount,
           disconnected ? "  [test mode: Hostel B disconnected]" : "");
    for (;;) {
        printf("\n 1. List buildings\n 2. Show map (adjacency list)\n 3. Fewest walkways route (BFS)\n"
               " 4. Shortest distance route (Dijkstra)\n 5. Compare BFS and Dijkstra\n"
               " 6. Reachability from a building (DFS)\n 7. Cheapest network - Prim\n"
               " 8. Cheapest network - Kruskal\n 9. List vs matrix memory\n"
               "10. Step-by-step trace: %s (toggle)\n11. Export for the GUI viewer\n 0. Exit\n",
               g_verbose ? "ON" : "OFF");
        int c = readInt("Choose: ", 0, 11);
        if (g_eof || c == 0) break;
        int s = 0, t = 0;
        if (c == 3 || c == 4 || c == 5 || c == 11) {
            s = readInt("  From building (0-14, option 1 lists them): ", 0, N - 1); if (g_eof) break;
            t = readInt("  To building   (0-14): ", 0, N - 1);                    if (g_eof) break;
        }
        switch (c) {
            case 1: listBuildings(); break;
            case 2: showMap(); break;
            case 3: { PathResult r = bfs(s, t, trBfs); printRoute("BFS - fewest walkways", r, s, t, trBfs); break; }
            case 4: { PathResult r = dijkstra(s, t, trDij); printRoute("Dijkstra - shortest distance", r, s, t, trDij); break; }
            case 5: {
                PathResult b = bfs(s, t, trBfs), d = dijkstra(s, t, trDij);
                printRoute("BFS - fewest walkways", b, s, t, trBfs);
                printRoute("Dijkstra - shortest distance", d, s, t, trDij);
                if (b.found && d.found) {
                    bool same = (b.len == d.len);
                    for (int i = 0; same && i < b.len; i++) if (b.path[i] != d.path[i]) same = false;
                    printf("\n  %s\n", same ? "Both methods chose the same route for this pair."
                                            : "Different routes: BFS minimises walkways, Dijkstra minimises metres.");
                }
                break;
            }
            case 6: {
                int st = readInt("  Start building (0-14): ", 0, N - 1); if (g_eof) break;
                DfsResult r = dfs(st, trDfs);
                printf("\n[DFS] Reachable from %s: %d of %d buildings\n  Visit order: ", NAME[st], r.count, N);
                for (int i = 0; i < r.count; i++) printf("%s%s", NAME[r.order[i]], i < r.count - 1 ? ", " : "\n");
                if (r.count < N) {
                    printf("  Not reachable: ");
                    bool first = true;
                    for (int i = 0; i < N; i++) if (!r.reached[i]) { printf("%s%s", first ? "" : ", ", NAME[i]); first = false; }
                    printf("\n");
                }
                printCounters(r.c); printTrace(trDfs);
                break;
            }
            case 7: { MstResult r = prim(trPrim); printMst("Prim", r, trPrim); break; }
            case 8: { MstResult r = kruskal(trKru); printMst("Kruskal", r, trKru); break; }
            case 9: memoryCompare(); break;
            case 10: g_verbose = !g_verbose; printf("  Trace is now %s.\n", g_verbose ? "ON" : "OFF"); break;
            case 11:
                if (exportJson(s, t, "campus_export.json"))
                    printf("  Saved campus_export.json. Open viewer.html and load that file.\n");
                else
                    printf("  Could not write campus_export.json (is the folder writable?).\n");
                break;
        }
    }
    printf("Bye.\n");
    return 0;
}
