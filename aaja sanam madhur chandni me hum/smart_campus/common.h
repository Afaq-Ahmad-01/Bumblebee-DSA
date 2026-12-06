// =============================================================================
//  common.h - tools shared by every module of the Smart Campus Assistant
//  NO STL containers or library algorithms anywhere in this project.
//  Only arrays, structs and pointers. <cstdio>/<cstring>/<cstdarg> are used for
//  input, printing and writing the export file for the GUI viewer.
// =============================================================================
#pragma once
#include <cstdio>
#include <cstring>
#include <cstdarg>

// ---- Counters: the numbers reported in the evaluation tables ----------------
struct Counters { long comparisons, swaps, probes, collisions, nodesVisited, edgesChecked; };
inline void zero(Counters& c) { c.comparisons = c.swaps = c.probes = c.collisions = c.nodesVisited = c.edgesChecked = 0; }

// ---- Trace: one record per important algorithm step -------------------------
// The console can print it, and the HTML viewer replays it. The viewer never runs
// an algorithm, it only draws what the C++ code recorded.
struct Event {
    char kind[8];      // cmp, swap, set, push, pop, probe, place, visit, add, ...
    int node, a, b;    // what the step was about (meaning depends on kind)
    char label[28];    // short label for items shown in the viewer
    char text[110];    // human readable sentence
};
struct Trace {
    Event* ev; int n, cap;
    explicit Trace(int c = 600) : ev(new Event[c]), n(0), cap(c) {}
    ~Trace() { delete[] ev; }
    Trace(const Trace&) = delete;
    Trace& operator=(const Trace&) = delete;
    void clear() { n = 0; }
    void add(const char* kind, int node, int a, int b, const char* label, const char* fmt, ...) {
        if (n >= cap) return;
        Event& e = ev[n++];
        snprintf(e.kind, sizeof e.kind, "%s", kind);
        e.node = node; e.a = a; e.b = b;
        snprintf(e.label, sizeof e.label, "%s", label ? label : "");
        va_list ap; va_start(ap, fmt); vsnprintf(e.text, sizeof e.text, fmt, ap); va_end(ap);
    }
};
// Only does the work when a trace is attached (t may be nullptr).
#define TR(t, ...) do { if (t) (t)->add(__VA_ARGS__); } while (0)

// ---- small string helpers (own versions, no <string>) ------------------------
inline int lenStr(const char* s) { int n = 0; while (s[n]) n++; return n; }
inline int cmpStr(const char* a, const char* b) {
    while (*a && *a == *b) { a++; b++; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}
inline bool eqStr(const char* a, const char* b) { return cmpStr(a, b) == 0; }
inline void copyStr(char* d, const char* s, int cap) {
    int i = 0; while (s[i] && i < cap - 1) { d[i] = s[i]; i++; } d[i] = 0;
}

// ---- tiny random number generator (so we do not depend on rand()) -----------
struct Rng {
    unsigned s;
    explicit Rng(unsigned seed = 1) : s(seed) {}
    unsigned next() { s = s * 1664525u + 1013904223u; return s >> 8; }
    int range(int lo, int hi) { return lo + (int)(next() % (unsigned)(hi - lo + 1)); }
};

// ---- console input helpers ---------------------------------------------------
static bool g_eof = false;
inline int readInt(const char* prompt, int lo, int hi) {
    char line[64];
    for (;;) {
        printf("%s", prompt); fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) { g_eof = true; return lo; }
        int v; char extra;
        if (sscanf(line, "%d %c", &v, &extra) == 1 && v >= lo && v <= hi) return v;
        printf("  Please enter a whole number from %d to %d.\n", lo, hi);
    }
}
inline double readDouble(const char* prompt, double lo, double hi) {
    char line[64];
    for (;;) {
        printf("%s", prompt); fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) { g_eof = true; return lo; }
        double v; char extra;
        if (sscanf(line, "%lf %c", &v, &extra) == 1 && v >= lo && v <= hi) return v;
        printf("  Please enter a number from %.1f to %.1f.\n", lo, hi);
    }
}
inline bool readLine(const char* prompt, char* buf, int cap) {
    printf("%s", prompt); fflush(stdout);
    if (!fgets(buf, cap, stdin)) { g_eof = true; buf[0] = 0; return false; }
    int n = lenStr(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
    return true;
}

// ---- Table: one structure for console printing AND the viewer ---------------
const int T_ROWS = 160, T_COLS = 9, T_W = 64;
struct Table {
    char title[100]; int cols, rows;
    char head[T_COLS][T_W];
    char cell[T_ROWS][T_COLS][T_W];
    void init(const char* t, int c, ...) {
        snprintf(title, sizeof title, "%s", t); cols = c; rows = 0;
        va_list ap; va_start(ap, c);
        for (int i = 0; i < c; i++) snprintf(head[i], T_W, "%s", va_arg(ap, const char*));
        va_end(ap);
    }
    int addRow() {
        if (rows >= T_ROWS) return T_ROWS - 1;
        for (int i = 0; i < cols; i++) cell[rows][i][0] = 0;
        return rows++;
    }
    void set(int r, int c, const char* fmt, ...) {
        va_list ap; va_start(ap, fmt); vsnprintf(cell[r][c], T_W, fmt, ap); va_end(ap);
    }
};
inline void printTable(const Table& t) {
    int w[T_COLS];
    for (int c = 0; c < t.cols; c++) {
        w[c] = lenStr(t.head[c]);
        for (int r = 0; r < t.rows; r++) { int l = lenStr(t.cell[r][c]); if (l > w[c]) w[c] = l; }
    }
    printf("\n%s\n", t.title);
    for (int c = 0; c < t.cols; c++) printf("%-*s  ", w[c], t.head[c]);
    printf("\n");
    for (int c = 0; c < t.cols; c++) { for (int i = 0; i < w[c]; i++) putchar('-'); printf("  "); }
    printf("\n");
    for (int r = 0; r < t.rows; r++) {
        for (int c = 0; c < t.cols; c++) printf("%-*s  ", w[c], t.cell[r][c]);
        printf("\n");
    }
}

// ---- JSON writers (hand written, used by the export for the viewer) ---------
inline void jstr(FILE* f, const char* s) {
    fputc('"', f);
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { fputc('\\', f); fputc(c, f); }
        else if (c == '\n') fputs("\\n", f);
        else if (c < 32) fputc(' ', f);
        else fputc(c, f);
    }
    fputc('"', f);
}
inline void jtrace(FILE* f, const Trace& t) {
    fputc('[', f);
    for (int i = 0; i < t.n; i++) {
        const Event& e = t.ev[i];
        fprintf(f, "%s{\"kind\":\"%s\",\"node\":%d,\"a\":%d,\"b\":%d,\"label\":", i ? "," : "", e.kind, e.node, e.a, e.b);
        jstr(f, e.label); fputs(",\"text\":", f); jstr(f, e.text); fputc('}', f);
    }
    fputc(']', f);
}
inline void jcounters(FILE* f, const Counters& c) {
    fprintf(f, "{\"comparisons\":%ld,\"swaps\":%ld,\"probes\":%ld,\"collisions\":%ld,\"nodes\":%ld,\"edges\":%ld}",
            c.comparisons, c.swaps, c.probes, c.collisions, c.nodesVisited, c.edgesChecked);
}
inline void jints(FILE* f, const int* a, int n) {
    fputc('[', f);
    for (int i = 0; i < n; i++) fprintf(f, "%s%d", i ? "," : "", a[i]);
    fputc(']', f);
}
inline void jtable(FILE* f, const Table& t) {
    fputs("{\"title\":", f); jstr(f, t.title); fputs(",\"head\":[", f);
    for (int c = 0; c < t.cols; c++) { if (c) fputc(',', f); jstr(f, t.head[c]); }
    fputs("],\"rows\":[", f);
    for (int r = 0; r < t.rows; r++) {
        if (r) fputc(',', f);
        fputc('[', f);
        for (int c = 0; c < t.cols; c++) { if (c) fputc(',', f); jstr(f, t.cell[r][c]); }
        fputc(']', f);
    }
    fputs("]}", f);
}
