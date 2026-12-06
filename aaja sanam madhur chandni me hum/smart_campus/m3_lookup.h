// =============================================================================
//  m3_lookup.h - Module M3: Fast Lookup (searching and hashing)
//
//  Searching a student by ID (what counts as a comparison: one look at one element)
//    linearSearch        any order            best O(1)   worst O(n)
//    binarySearchIter    MUST be sorted       best O(1)   worst O(log n)   O(1) memory
//    binarySearchRec     MUST be sorted       best O(1)   worst O(log n)   O(log n) call stack
//
//  Hash tables keyed by student ID. Hash function (division method): h(k) = k mod m,
//  with m PRIME so the probe sequences can reach every slot.
//    ChainTable   separate chaining: each slot holds a linked list.
//                 average O(1 + load), worst O(n). Never "full".
//    OpenTable(linear)   open addressing: try slot h, h+1, h+2, ...
//                 clustering: runs of full slots grow and slow everything down near full.
//    OpenTable(double)   step = q - (k mod q) with q a prime below m, so keys that collide at
//                 the first slot still follow different paths. Fewer clusters at high load.
//    Open addressing fails (returns false) when the table is completely full.
//
//  Counters: probes = slots or nodes examined, collisions = times an insert met an occupied slot.
// =============================================================================
#pragma once
#include "common.h"

inline int linearSearch(const int* a, int n, int key, Counters& c, Trace* t = nullptr) {
    for (int i = 0; i < n; i++) {
        c.comparisons++;
        TR(t, "check", -1, i, -1, "", "Check position %d: %d", i, a[i]);
        if (a[i] == key) { TR(t, "found", -1, i, -1, "", "Found %d at position %d", key, i); return i; }
    }
    TR(t, "miss", -1, -1, -1, "", "%d is not in the list", key);
    return -1;
}

inline int binarySearchIter(const int* a, int n, int key, Counters& c, Trace* t = nullptr) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        TR(t, "range", -1, lo, hi, "", "Search positions %d to %d", lo, hi);
        int mid = lo + (hi - lo) / 2;
        c.comparisons++;
        TR(t, "mid", -1, mid, -1, "", "Middle is position %d: %d", mid, a[mid]);
        if (a[mid] == key) { TR(t, "found", -1, mid, -1, "", "Found %d at position %d", key, mid); return mid; }
        if (a[mid] < key) lo = mid + 1; else hi = mid - 1;
    }
    TR(t, "miss", -1, -1, -1, "", "%d is not in the list", key);
    return -1;
}

inline int binarySearchRec(const int* a, int lo, int hi, int key, Counters& c, int depth, int& maxDepth, Trace* t = nullptr) {
    if (depth > maxDepth) maxDepth = depth;
    if (lo > hi) { TR(t, "miss", -1, -1, -1, "", "%d is not in the list", key); return -1; }
    TR(t, "range", -1, lo, hi, "", "Call %d searches positions %d to %d", depth + 1, lo, hi);
    int mid = lo + (hi - lo) / 2;
    c.comparisons++;
    TR(t, "mid", -1, mid, -1, "", "Middle is position %d: %d", mid, a[mid]);
    if (a[mid] == key) { TR(t, "found", -1, mid, -1, "", "Found %d at position %d", key, mid); return mid; }
    if (a[mid] < key) return binarySearchRec(a, mid + 1, hi, key, c, depth + 1, maxDepth, t);
    return binarySearchRec(a, lo, mid - 1, key, c, depth + 1, maxDepth, t);
}

// ------------------------------------------------------------ hashing
class ChainTable {
    struct N { int key; N* next; };
    N** b; int m, count;
public:
    explicit ChainTable(int size) : b(new N*[size]), m(size), count(0) { for (int i = 0; i < m; i++) b[i] = nullptr; }
    ~ChainTable() {
        for (int i = 0; i < m; i++) while (b[i]) { N* x = b[i]; b[i] = x->next; delete x; }
        delete[] b;
    }
    ChainTable(const ChainTable&) = delete;
    ChainTable& operator=(const ChainTable&) = delete;
    int slots() const { return m; }
    int size() const { return count; }
    bool insert(int key, Counters& c, Trace* t = nullptr) {
        int i = key % m;
        c.probes++;
        if (b[i]) { c.collisions++; TR(t, "probe", -1, i, 1, "", "Bucket %d already holds keys: collision", i); }
        b[i] = new N{key, b[i]};                              // add at the front: O(1)
        count++;
        TR(t, "place", -1, i, key, "", "Key %d goes into bucket %d", key, i);
        return true;
    }
    bool find(int key, Counters& c, Trace* t = nullptr) const {
        int i = key % m, examined = 0;
        for (N* p = b[i]; p; p = p->next) {
            examined++; c.probes++;
            TR(t, "probe", -1, i, 0, "", "Look at a key in bucket %d", i);
            if (p->key == key) { TR(t, "found", -1, i, key, "", "Found %d in bucket %d", key, i); return true; }
        }
        if (examined == 0) c.probes++;                        // even an empty bucket costs one look
        TR(t, "miss", -1, i, key, "", "%d is not in bucket %d", key, i);
        return false;
    }
    int bucketLength(int i) const { int k = 0; for (N* p = b[i]; p; p = p->next) k++; return k; }
};

class OpenTable {
    int* s; int m, q, count; bool dbl;
    int stepFor(int key) const { return dbl ? q - (key % q) : 1; }
public:
    OpenTable(int size, bool doubleHashing, int prime) : s(new int[size]), m(size), q(prime), count(0), dbl(doubleHashing) {
        for (int i = 0; i < m; i++) s[i] = -1;               // -1 means empty
    }
    ~OpenTable() { delete[] s; }
    OpenTable(const OpenTable&) = delete;
    OpenTable& operator=(const OpenTable&) = delete;
    int slots() const { return m; }
    int size() const { return count; }
    int keyAt(int i) const { return s[i]; }
    bool insert(int key, Counters& c, Trace* t = nullptr) {
        int idx = key % m, step = stepFor(key);
        for (int k = 0; k < m; k++) {
            c.probes++;
            if (s[idx] == -1) {
                s[idx] = key; count++;
                TR(t, "place", -1, idx, key, "", "Key %d placed in slot %d", key, idx);
                return true;
            }
            c.collisions++;
            TR(t, "probe", -1, idx, 1, "", "Slot %d is taken: collision, step %d", idx, step);
            idx = (idx + step) % m;
        }
        TR(t, "full", -1, -1, key, "", "Table is full: cannot insert %d", key);
        return false;                                         // visited every slot, none free
    }
    bool find(int key, Counters& c, Trace* t = nullptr) const {
        int idx = key % m, step = stepFor(key);
        for (int k = 0; k < m; k++) {
            c.probes++;
            if (s[idx] == key) { TR(t, "found", -1, idx, key, "", "Found %d in slot %d", key, idx); return true; }
            if (s[idx] == -1) break;                          // an empty slot ends the search
            TR(t, "probe", -1, idx, 1, "", "Slot %d holds another key, keep going", idx);
            idx = (idx + step) % m;
        }
        TR(t, "miss", -1, -1, key, "", "%d is not in the table", key);
        return false;
    }
};
