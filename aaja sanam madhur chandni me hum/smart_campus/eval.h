// =============================================================================
//  eval.h - the evaluation tables (Section 8 of the project document)
//  Every number comes from counters inside the real algorithms, not from timing.
// =============================================================================
#pragma once
#include "common.h"
#include "m1_records.h"
#include "m2_desk.h"
#include "m3_lookup.h"
#include "m4_catalog.h"
#include "m5_map.h"
#include "m6_huffman.h"

// ---- M1: array vs singly vs doubly linked list ------------------------------
inline void buildStorageTable(Table& t, const RecordList& l) {
    StoreCost a, s, d;
    measureStorage(l, a, s, d);
    t.init("M1 Storing the records: steps for 40 records, working on the middle element", 5,
           "Structure", "Insert at front", "Delete by ID", "Delete (node known)", "Memory bytes");
    const char* nm[3] = {"Array", "Singly linked list", "Doubly linked list"};
    const StoreCost* sc[3] = {&a, &s, &d};
    for (int i = 0; i < 3; i++) {
        int r = t.addRow();
        t.set(r, 0, "%s", nm[i]);
        t.set(r, 1, "%ld", sc[i]->insertFront);
        t.set(r, 2, "%ld", sc[i]->deleteById);
        t.set(r, 3, "%ld", sc[i]->deleteKnownNode);
        t.set(r, 4, "%ld", sc[i]->bytes);
    }
}

// ---- M1: the seven sorts on four input cases and three sizes ----------------
inline void buildSortTables(Table& tc, Table& ts) {
    tc.init("M1 Sorting: number of COMPARISONS", 9, "Input", "n", "Bubble", "Insertion", "Selection", "Shell", "Merge", "Quick", "Heap");
    ts.init("M1 Sorting: number of SWAPS / MOVES", 9, "Input", "n", "Bubble", "Insertion", "Selection", "Shell", "Merge", "Quick", "Heap");
    const int sizes[3] = {50, 500, 5000};
    for (int cs = 0; cs < NUM_CASES; cs++) {
        for (int si = 0; si < 3; si++) {
            int n = sizes[si];
            int* base = new int[n]; int* work = new int[n];
            Rng r(100 + cs * 10 + si);
            makeInts(base, n, cs, r);
            int rc = tc.addRow(), rs = ts.addRow();
            tc.set(rc, 0, "%s", CASE_NAME[cs]); tc.set(rc, 1, "%d", n);
            ts.set(rs, 0, "%s", CASE_NAME[cs]); ts.set(rs, 1, "%d", n);
            for (int algo = 0; algo < NUM_ALGOS; algo++) {
                for (int i = 0; i < n; i++) work[i] = base[i];
                Counters c; zero(c);
                runSort(algo, work, n, IntLess(), c);
                if (!isSorted(work, n, IntLess())) { tc.set(rc, 2 + algo, "BUG"); ts.set(rs, 2 + algo, "BUG"); continue; }
                tc.set(rc, 2 + algo, "%ld", c.comparisons);
                ts.set(rs, 2 + algo, "%ld", c.swaps);
            }
            delete[] base; delete[] work;
        }
    }
}

// ---- M3: searching ----------------------------------------------------------
struct SearchStat { long best, worst, sum; int count; void add(long v) { if (count == 0 || v < best) best = v; if (count == 0 || v > worst) worst = v; sum += v; count++; } };

inline void buildSearchTable(Table& t, const RecordList& l) {
    int n = l.size();
    int* ids = new int[n]; int* sorted = new int[n];
    int k = 0;
    for (SNode* p = l.first(); p; p = p->next) { ids[k] = p->s.id; sorted[k] = p->s.id; k++; }
    { Counters c; zero(c); heapSort(sorted, n, IntLess(), c); }
    int missing[5], nm = 0;                                       // five IDs that are certainly NOT in the data
    for (int cand = 1234; nm < 5; cand += 1777) {
        bool present = false;
        for (int i = 0; i < n; i++) if (ids[i] == cand) present = true;
        if (!present) missing[nm++] = cand;
    }
    BST bst; ChainTable chain(101); OpenTable dbl(101, true, 97);
    { Counters c; zero(c); for (int i = 0; i < n; i++) { bst.insert(ids[i], "", c); chain.insert(ids[i], c); dbl.insert(ids[i], c); } }

    t.init("M3 Searching for a student by ID: comparisons / probes (40 records)", 6, "Method", "Best", "Worst", "Average", "Not found", "Note");
    for (int m = 0; m < 6; m++) {
        SearchStat hit = {0, 0, 0, 0}, miss = {0, 0, 0, 0};
        for (int i = 0; i < n + 5; i++) {
            bool present = i < n;
            int key = present ? ids[i] : missing[i - n];
            Counters c; zero(c); int depth = 0;
            if (m == 0) linearSearch(ids, n, key, c);
            else if (m == 1) binarySearchIter(sorted, n, key, c);
            else if (m == 2) binarySearchRec(sorted, 0, n - 1, key, c, 0, depth);
            else if (m == 3) bst.search(key, c);
            else if (m == 4) chain.find(key, c);
            else dbl.find(key, c);
            long v = (m >= 4) ? c.probes : c.comparisons;
            if (present) hit.add(v); else miss.add(v);
        }
        const char* name[6] = {"Linear search", "Binary search (iterative)", "Binary search (recursive)", "BST", "Hash: chaining (m=101)", "Hash: double hashing (m=101)"};
        int r = t.addRow();
        t.set(r, 0, "%s", name[m]);
        t.set(r, 1, "%ld", hit.best); t.set(r, 2, "%ld", hit.worst);
        t.set(r, 3, "%.2f", (double)hit.sum / hit.count);
        t.set(r, 4, "%.2f", (double)miss.sum / miss.count);
        if (m == 0) t.set(r, 5, "works on any order");
        else if (m == 1 || m == 2) t.set(r, 5, "data MUST be sorted first");
        else if (m == 3) t.set(r, 5, "tree height %d", bst.height());
        else t.set(r, 5, "load %.2f", (double)n / 101);
    }
    delete[] ids; delete[] sorted;
}

// ---- M3: hashing ------------------------------------------------------------
template <class TBL> void runHash(TBL& tb, const int* ids, int n, Counters& ci, Counters& cs, long& worst) {
    zero(ci); zero(cs); worst = 0;
    for (int i = 0; i < n; i++) tb.insert(ids[i], ci);
    for (int i = 0; i < n; i++) {
        Counters one; zero(one);
        tb.find(ids[i], one);
        cs.probes += one.probes;
        if (one.probes > worst) worst = one.probes;
    }
}
inline void buildHashTable(Table& t, const RecordList& l) {
    int n = l.size();
    int* ids = new int[n];
    int k = 0;
    for (SNode* p = l.first(); p; p = p->next) ids[k++] = p->s.id;
    t.init("M3 Hashing the same 40 IDs at two table sizes", 8, "Size m", "Method", "Load", "Insert collisions", "Insert probes", "Search probes (all)", "Avg per search", "Worst search");
    const int sizes[2] = {47, 101}, primes[2] = {43, 97};
    const char* name[3] = {"Separate chaining", "Linear probing", "Double hashing"};
    for (int si = 0; si < 2; si++) {
        for (int m = 0; m < 3; m++) {
            Counters ci, cs; long worst;
            if (m == 0) { ChainTable tb(sizes[si]); runHash(tb, ids, n, ci, cs, worst); }
            else { OpenTable tb(sizes[si], m == 2, primes[si]); runHash(tb, ids, n, ci, cs, worst); }
            int r = t.addRow();
            t.set(r, 0, "%d", sizes[si]); t.set(r, 1, "%s", name[m]); t.set(r, 2, "%.2f", (double)n / sizes[si]);
            t.set(r, 3, "%ld", ci.collisions); t.set(r, 4, "%ld", ci.probes);
            t.set(r, 5, "%ld", cs.probes); t.set(r, 6, "%.2f", (double)cs.probes / n); t.set(r, 7, "%ld", worst);
        }
    }
    delete[] ids;
}

// ---- M5: graph results ------------------------------------------------------
inline void buildGraphTable(Table& t, int from, int to) {
    m5::build(false);
    Trace tc(300);
    m5::PathResult b = m5::bfs(from, to, tc);
    m5::PathResult d = m5::dijkstra(from, to, tc);
    m5::MstResult p = m5::prim(tc), kr = m5::kruskal(tc);
    t.init("M5 Graph results", 2, "Item", "Value");
    char route[200];
    auto routeStr = [&](const m5::PathResult& r) {
        route[0] = 0; int k = 0;
        for (int i = 0; i < r.len; i++) k += snprintf(route + k, sizeof route - k, "%s%s", i ? " -> " : "", m5::NAME[r.path[i]]);
    };
    int r;
    r = t.addRow(); t.set(r, 0, "Pair"); t.set(r, 1, "%s to %s", m5::NAME[from], m5::NAME[to]);
    routeStr(b);
    r = t.addRow(); t.set(r, 0, "BFS route (fewest walkways)"); t.set(r, 1, "%s", route);
    r = t.addRow(); t.set(r, 0, "BFS walkways / metres"); t.set(r, 1, "%d / %d m", b.hops, b.dist);
    routeStr(d);
    r = t.addRow(); t.set(r, 0, "Dijkstra route (shortest)"); t.set(r, 1, "%s", route);
    r = t.addRow(); t.set(r, 0, "Dijkstra walkways / metres"); t.set(r, 1, "%d / %d m", d.hops, d.dist);
    r = t.addRow(); t.set(r, 0, "Prim total"); t.set(r, 1, "%d m (%d walkways)", p.total, p.count);
    r = t.addRow(); t.set(r, 0, "Kruskal total"); t.set(r, 1, "%d m (%d walkways)", kr.total, kr.count);
    r = t.addRow(); t.set(r, 0, "Total of all walkways"); t.set(r, 1, "%d m (%d walkways)", m5::totalWalkways(), m5::activeCount);
    r = t.addRow(); t.set(r, 0, "Saved by the spanning tree"); t.set(r, 1, "%d m", m5::totalWalkways() - p.total);
    m5::MemoryInfo mi = m5::memoryInfo();
    r = t.addRow(); t.set(r, 0, "Memory: list / matrix"); t.set(r, 1, "%d / %d bytes (%d of %d cells used)", mi.listBytes, mi.matBytes, mi.usedCells, m5::N * m5::N);
}

// ---- M6: compression --------------------------------------------------------
struct HuffStats { long chars, distinct, origBits, compBits; double ratio, savedPct; bool ok; };
inline HuffStats huffmanStats(Huffman& h, const char* text, Trace* t = nullptr) {
    HuffStats s;
    h.build(text, t);
    s.chars = lenStr(text); s.distinct = h.distinctChars();
    s.origBits = 8 * s.chars;
    long bits = 0;
    char* enc = h.encode(text, bits);
    char* dec = h.decode(enc);
    s.compBits = bits;
    s.ok = eqStr(dec, text);
    s.ratio = s.origBits ? (double)s.compBits / s.origBits : 0;
    s.savedPct = s.origBits ? 100.0 * (1.0 - s.ratio) : 0;
    delete[] enc; delete[] dec;
    return s;
}
inline void buildCompressionTable(Table& t, const char* text) {
    Huffman h;
    HuffStats s = huffmanStats(h, text);
    t.init("M6 Notice compression (Huffman coding)", 2, "Item", "Value");
    int r;
    r = t.addRow(); t.set(r, 0, "Characters in the notice"); t.set(r, 1, "%ld", s.chars);
    r = t.addRow(); t.set(r, 0, "Different characters"); t.set(r, 1, "%ld", s.distinct);
    r = t.addRow(); t.set(r, 0, "Original size (8 bits each)"); t.set(r, 1, "%ld bits", s.origBits);
    r = t.addRow(); t.set(r, 0, "Compressed size"); t.set(r, 1, "%ld bits (about %ld bytes)", s.compBits, (s.compBits + 7) / 8);
    r = t.addRow(); t.set(r, 0, "Compression ratio"); t.set(r, 1, "%.3f (compressed / original)", s.ratio);
    r = t.addRow(); t.set(r, 0, "Space saved"); t.set(r, 1, "%.1f %%", s.savedPct);
    r = t.addRow(); t.set(r, 0, "Decoded text equals the original"); t.set(r, 1, "%s", s.ok ? "YES (lossless)" : "NO - BUG");
    r = t.addRow(); t.set(r, 0, "Not counted"); t.set(r, 1, "the code table needed to decode");
}
