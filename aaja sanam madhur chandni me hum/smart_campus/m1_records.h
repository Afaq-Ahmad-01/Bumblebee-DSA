// =============================================================================
//  m1_records.h - Module M1: Student Records
//
//  ADT RecordList (doubly linked list with head and tail pointers)
//    operation                    expects                returns            time
//    append(s)                    a student              -                  O(1)
//    prepend(s)                   a student              -                  O(1)
//    find(id, c)                  an id                  node or nullptr    O(n)
//    removeById(id, out, c)       an id                  true if removed    O(n) to find + O(1) to unlink
//    updateCgpa(id, v, old, c)    an id, new CGPA        true if found      O(n)
//    size(), first()              -                      count / head       O(1)
//    toArray / fromArray          array + capacity       count              O(n)
//
//  Seven sorting algorithms, written as templates so the same code sorts
//  plain ints (benchmarks, viewer) and Students (the menu).
//    algorithm   best        average     worst       extra memory   stable
//    bubble      O(n)        O(n^2)      O(n^2)      O(1)           yes
//    insertion   O(n)        O(n^2)      O(n^2)      O(1)           yes
//    selection   O(n^2)      O(n^2)      O(n^2)      O(1)           no
//    shell       O(n log n)  ~O(n^1.5)   O(n^2)      O(1)           no     (gaps n/2, n/4, ...)
//    merge       O(n log n)  O(n log n)  O(n log n)  O(n)           yes
//    quick       O(n log n)  O(n log n)  O(n^2)      O(log n)       no     (last element pivot)
//    heap        O(n log n)  O(n log n)  O(n log n)  O(1)           no
//
//  What the counters mean: comparisons = times two elements were compared.
//  swaps = element exchanges (bubble, selection, quick, heap) or element moves
//  (insertion and shell shifts, merge write-backs). Same meaning for every table.
// =============================================================================
#pragma once
#include "common.h"

struct Student { int id; char name[32]; double cgpa; };
enum SortKey { BY_ID = 0, BY_NAME = 1, BY_CGPA = 2 };
static const char* KEY_NAME[3] = {"ID", "name", "CGPA"};

struct StudentLess {
    SortKey key;
    bool operator()(const Student& a, const Student& b) const {
        if (key == BY_ID) return a.id < b.id;
        if (key == BY_NAME) return cmpStr(a.name, b.name) < 0;
        return a.cgpa < b.cgpa;
    }
};
struct IntLess { bool operator()(int a, int b) const { return a < b; } };
inline long tv(int x) { return x; }                 // value shown in a sort trace
inline long tv(const Student& s) { return s.id; }

// ------------------------------------------------------------ the linked list
struct SNode { Student s; SNode* prev; SNode* next; };

class RecordList {
    SNode *head, *tail; int n;
public:
    RecordList() : head(nullptr), tail(nullptr), n(0) {}
    ~RecordList() { clear(); }
    RecordList(const RecordList&) = delete;
    RecordList& operator=(const RecordList&) = delete;

    void clear() { while (head) { SNode* t = head; head = head->next; delete t; } tail = nullptr; n = 0; }
    int size() const { return n; }
    SNode* first() const { return head; }

    void append(const Student& s) {
        SNode* x = new SNode{s, tail, nullptr};
        if (tail) tail->next = x; else head = x;
        tail = x; n++;
    }
    void prepend(const Student& s) {
        SNode* x = new SNode{s, nullptr, head};
        if (head) head->prev = x; else tail = x;
        head = x; n++;
    }
    SNode* find(int id, Counters& c) const {
        for (SNode* p = head; p; p = p->next) { c.comparisons++; if (p->s.id == id) return p; }
        return nullptr;
    }
    void unlink(SNode* p) {                       // O(1) because we have prev AND next
        if (p->prev) p->prev->next = p->next; else head = p->next;
        if (p->next) p->next->prev = p->prev; else tail = p->prev;
        delete p; n--;
    }
    bool removeById(int id, Student* removed, Counters& c) {
        SNode* p = find(id, c);
        if (!p) return false;
        if (removed) *removed = p->s;
        unlink(p);
        return true;
    }
    bool updateCgpa(int id, double v, double* old, Counters& c) {
        SNode* p = find(id, c);
        if (!p) return false;
        if (old) *old = p->s.cgpa;
        p->s.cgpa = v;
        return true;
    }
    int toArray(Student* out, int cap) const {
        int k = 0;
        for (SNode* p = head; p && k < cap; p = p->next) out[k++] = p->s;
        return k;
    }
    void fromArray(const Student* in, int count) { clear(); for (int i = 0; i < count; i++) append(in[i]); }
};

inline void printStudents(const RecordList& l, int limit) {
    printf("  %-6s %-18s %s\n", "ID", "Name", "CGPA");
    int k = 0;
    for (SNode* p = l.first(); p; p = p->next) {
        if (k++ >= limit) { printf("  ... (%d more)\n", l.size() - limit); break; }
        printf("  %-6d %-18s %.2f\n", p->s.id, p->s.name, p->s.cgpa);
    }
    if (l.size() == 0) printf("  (no records)\n");
}

// Sample data: 40 students, unique IDs in no particular order, many repeated CGPAs.
inline void loadSampleStudents(RecordList& l) {
    static const char* names[40] = {
        "Ayesha Khan", "Bilal Ahmed", "Hina Malik", "Usman Tariq", "Sana Iqbal", "Hamza Raza", "Maryam Noor",
        "Zain Abbas", "Fatima Shah", "Omar Farooq", "Laiba Aslam", "Daniyal Sheikh", "Iqra Javed", "Talha Mehmood",
        "Noor Fatima", "Saad Qureshi", "Amna Rauf", "Haris Butt", "Zoya Anwar", "Rehan Siddiqui", "Mahnoor Ali",
        "Faizan Hussain", "Areeba Saeed", "Junaid Akram", "Kiran Zahid", "Shayan Latif", "Rabia Nasir", "Adeel Mirza",
        "Sumbal Rafiq", "Waleed Chaudhry", "Hafsa Imran", "Arslan Gill", "Eman Sohail", "Moiz Baig", "Anam Yousaf",
        "Danish Rana", "Mehwish Kamran", "Yasir Naeem", "Tooba Hashmi", "Kamran Dar"};
    Rng r(2026), ri(77);
    int ids[40], cnt = 0;
    while (cnt < 40) {                                    // 40 different IDs spread over 1000-9999.
        int v = ri.range(1000, 9999);                     // (Consecutive IDs would hash perfectly with k mod m
        bool dup = false;                                 //  and show no collisions at all, which proves nothing.)
        for (int j = 0; j < cnt; j++) if (ids[j] == v) dup = true;
        if (!dup) ids[cnt++] = v;
    }
    l.clear();
    for (int i = 0; i < 40; i++) {
        Student s;
        s.id = ids[i];
        copyStr(s.name, names[i], sizeof s.name);
        s.cgpa = 2.0 + 0.1 * r.range(0, 20);              // 2.0 to 4.0, so duplicates are certain
        l.append(s);
    }
}

// ------------------------------------------------------------ seven sorts
template <class T> inline void swapT(T& x, T& y) { T tmp = x; x = y; y = tmp; }

template <class T, class L> void bubbleSort(T* a, int n, L less, Counters& c, Trace* t = nullptr) {
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; j++) {
            c.comparisons++;
            TR(t, "cmp", -1, j, j + 1, "", "Compare %ld and %ld", tv(a[j]), tv(a[j + 1]));
            if (less(a[j + 1], a[j])) {
                swapT(a[j], a[j + 1]); c.swaps++; swapped = true;
                TR(t, "swap", -1, j, j + 1, "", "Swap positions %d and %d", j, j + 1);
            }
        }
        if (!swapped) break;                       // already sorted: stop early, this is the O(n) best case
    }
}

template <class T, class L> void insertionSort(T* a, int n, L less, Counters& c, Trace* t = nullptr) {
    for (int i = 1; i < n; i++) {
        T key = a[i]; int j = i - 1;
        while (j >= 0) {
            c.comparisons++;
            TR(t, "cmp", -1, j, i, "", "Compare %ld with %ld", tv(key), tv(a[j]));
            if (less(key, a[j])) {
                a[j + 1] = a[j]; c.swaps++;
                TR(t, "set", -1, j + 1, (int)tv(a[j + 1]), "", "Shift %ld right to position %d", tv(a[j + 1]), j + 1);
                j--;
            } else break;
        }
        if (j + 1 != i) {
            a[j + 1] = key; c.swaps++;
            TR(t, "set", -1, j + 1, (int)tv(key), "", "Place %ld at position %d", tv(key), j + 1);
        }
    }
}

template <class T, class L> void selectionSort(T* a, int n, L less, Counters& c, Trace* t = nullptr) {
    for (int i = 0; i < n - 1; i++) {
        int m = i;
        for (int j = i + 1; j < n; j++) {
            c.comparisons++;
            TR(t, "cmp", -1, j, m, "", "Compare %ld with smallest so far %ld", tv(a[j]), tv(a[m]));
            if (less(a[j], a[m])) m = j;
        }
        if (m != i) { swapT(a[i], a[m]); c.swaps++; TR(t, "swap", -1, i, m, "", "Swap positions %d and %d", i, m); }
    }
}

template <class T, class L> void shellSort(T* a, int n, L less, Counters& c, Trace* t = nullptr) {
    for (int gap = n / 2; gap > 0; gap /= 2) {
        for (int i = gap; i < n; i++) {
            T key = a[i]; int j = i;
            while (j >= gap) {
                c.comparisons++;
                TR(t, "cmp", -1, j - gap, i, "", "Gap %d: compare %ld with %ld", gap, tv(key), tv(a[j - gap]));
                if (less(key, a[j - gap])) {
                    a[j] = a[j - gap]; c.swaps++;
                    TR(t, "set", -1, j, (int)tv(a[j]), "", "Shift %ld to position %d", tv(a[j]), j);
                    j -= gap;
                } else break;
            }
            if (j != i) { a[j] = key; c.swaps++; TR(t, "set", -1, j, (int)tv(key), "", "Place %ld at position %d", tv(key), j); }
        }
    }
}

template <class T, class L> void mergeRec(T* a, T* tmp, int lo, int hi, L less, Counters& c, Trace* t) {
    if (lo >= hi) return;
    int mid = (lo + hi) / 2;
    mergeRec(a, tmp, lo, mid, less, c, t);
    mergeRec(a, tmp, mid + 1, hi, less, c, t);
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        c.comparisons++;
        TR(t, "cmp", -1, i, j, "", "Merge: compare %ld and %ld", tv(a[i]), tv(a[j]));
        if (less(a[j], a[i])) tmp[k++] = a[j++]; else tmp[k++] = a[i++];   // take the left one on ties: stable
    }
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi) tmp[k++] = a[j++];
    for (k = lo; k <= hi; k++) {
        a[k] = tmp[k]; c.swaps++;
        TR(t, "set", -1, k, (int)tv(a[k]), "", "Write %ld back to position %d", tv(a[k]), k);
    }
}
template <class T, class L> void mergeSort(T* a, int n, L less, Counters& c, Trace* t = nullptr) {
    if (n < 2) return;
    T* tmp = new T[n];                              // the O(n) extra memory
    mergeRec(a, tmp, 0, n - 1, less, c, t);
    delete[] tmp;
}

template <class T, class L> void quickRec(T* a, int lo, int hi, L less, Counters& c, Trace* t) {
    if (lo >= hi) return;
    T pivot = a[hi];                                // last element as pivot: sorted input is the O(n^2) worst case
    int i = lo - 1;
    for (int j = lo; j < hi; j++) {
        c.comparisons++;
        TR(t, "cmp", -1, j, hi, "", "Compare %ld with pivot %ld", tv(a[j]), tv(pivot));
        if (less(a[j], pivot)) {
            i++;
            if (i != j) { swapT(a[i], a[j]); c.swaps++; TR(t, "swap", -1, i, j, "", "Swap positions %d and %d", i, j); }
        }
    }
    if (i + 1 != hi) { swapT(a[i + 1], a[hi]); c.swaps++; TR(t, "swap", -1, i + 1, hi, "", "Move pivot to position %d", i + 1); }
    quickRec(a, lo, i, less, c, t);
    quickRec(a, i + 2, hi, less, c, t);
}
template <class T, class L> void quickSort(T* a, int n, L less, Counters& c, Trace* t = nullptr) {
    quickRec(a, 0, n - 1, less, c, t);
}

template <class T, class L> void siftDown(T* a, int root, int n, L less, Counters& c, Trace* t) {
    for (;;) {
        int child = 2 * root + 1;
        if (child >= n) break;
        if (child + 1 < n) {
            c.comparisons++;
            TR(t, "cmp", -1, child, child + 1, "", "Heap: compare children %ld and %ld", tv(a[child]), tv(a[child + 1]));
            if (less(a[child], a[child + 1])) child++;
        }
        c.comparisons++;
        TR(t, "cmp", -1, root, child, "", "Heap: compare parent %ld with child %ld", tv(a[root]), tv(a[child]));
        if (less(a[root], a[child])) {
            swapT(a[root], a[child]); c.swaps++;
            TR(t, "swap", -1, root, child, "", "Swap positions %d and %d", root, child);
            root = child;
        } else break;
    }
}
template <class T, class L> void heapSort(T* a, int n, L less, Counters& c, Trace* t = nullptr) {
    for (int start = n / 2 - 1; start >= 0; start--) siftDown(a, start, n, less, c, t);   // build a max-heap
    for (int end = n - 1; end > 0; end--) {
        swapT(a[0], a[end]); c.swaps++;
        TR(t, "swap", -1, 0, end, "", "Move the largest to position %d", end);
        siftDown(a, 0, end, less, c, t);
    }
}

enum SortAlgo { BUBBLE, INSERTION, SELECTION, SHELL, MERGE, QUICK, HEAP, NUM_ALGOS };
static const char* ALGO_NAME[NUM_ALGOS] = {"Bubble", "Insertion", "Selection", "Shell", "Merge", "Quick", "Heap"};

template <class T, class L> void runSort(int algo, T* a, int n, L less, Counters& c, Trace* t = nullptr) {
    switch (algo) {
        case BUBBLE: bubbleSort(a, n, less, c, t); break;
        case INSERTION: insertionSort(a, n, less, c, t); break;
        case SELECTION: selectionSort(a, n, less, c, t); break;
        case SHELL: shellSort(a, n, less, c, t); break;
        case MERGE: mergeSort(a, n, less, c, t); break;
        case QUICK: quickSort(a, n, less, c, t); break;
        default: heapSort(a, n, less, c, t); break;
    }
}

// ------------------------------------------------------------ test inputs for the sorts
enum InputCase { CASE_RANDOM, CASE_SORTED, CASE_REVERSE, CASE_DUPES, NUM_CASES };
static const char* CASE_NAME[NUM_CASES] = {"random", "sorted", "reverse", "duplicates"};

inline void makeInts(int* a, int n, int which, Rng& r) {
    for (int i = 0; i < n; i++) {
        if (which == CASE_RANDOM) a[i] = r.range(0, n * 10);
        else if (which == CASE_SORTED) a[i] = i;
        else if (which == CASE_REVERSE) a[i] = n - i;
        else a[i] = r.range(0, 9);                   // only ten different values
    }
}
template <class T, class L> bool isSorted(const T* a, int n, L less) {
    for (int i = 1; i < n; i++) if (less(a[i], a[i - 1])) return false;
    return true;
}

// ------------------------------------------------------------ storage comparison
// Array vs singly linked list vs doubly linked list, measured on real data.
struct StoreCost { long insertFront, deleteById, deleteKnownNode; long bytes; };
struct SingleNode { Student s; SingleNode* next; };

inline void measureStorage(const RecordList& list, StoreCost& arr, StoreCost& sing, StoreCost& dbl) {
    int n = list.size();
    Student* a = new Student[n + 1];
    list.toArray(a, n);
    int target = a[n / 2].id, idx = n / 2;           // delete something from the middle

    // array: inserting at the front shifts everything; deleting shifts the tail
    arr.insertFront = n;
    arr.deleteById = (idx + 1) + (n - idx - 1);      // scan to find it, then shift the rest left
    arr.deleteKnownNode = (n - idx - 1);             // even knowing the index, the tail must shift
    arr.bytes = (long)n * (long)sizeof(Student);

    // singly linked list: front insert is O(1), but removing needs the PREVIOUS node
    SingleNode* head = nullptr;
    for (int i = n - 1; i >= 0; i--) head = new SingleNode{a[i], head};
    long steps = 0;
    for (SingleNode* p = head; p; p = p->next) { steps++; if (p->s.id == target) break; }   // a real list also remembers prev here
    sing.insertFront = 1;
    sing.deleteById = steps;                         // prev is tracked during the same walk
    sing.deleteKnownNode = idx;                      // holding only the node, we must walk again to find prev
    sing.bytes = (long)n * (long)sizeof(SingleNode);
    while (head) { SingleNode* x = head; head = head->next; delete x; }

    // doubly linked list: node already knows prev and next
    Counters c; zero(c);
    SNode* node = list.find(target, c);
    (void)node;
    dbl.insertFront = 1;
    dbl.deleteById = c.comparisons;                  // walk to find it, then unlink in O(1)
    dbl.deleteKnownNode = 1;                         // given the node, unlink is O(1)
    dbl.bytes = (long)n * (long)sizeof(SNode);
    delete[] a;
}
