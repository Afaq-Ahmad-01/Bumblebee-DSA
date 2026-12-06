// =============================================================================
//  main.cpp - Smart Campus Assistant: the menu that joins the six modules
//
//  Build:  g++ -std=c++11 -Wall -Wextra -o smart_campus main.cpp
//  Run:    ./smart_campus              interactive menu
//          ./smart_campus --test       run the correctness test table only
//          ./smart_campus --eval       print the evaluation tables only
//          ./smart_campus --export     write smart_campus_export.json for viewer.html
// =============================================================================
#include "export.h"

struct CF { int ch; long f; };                         // a character and how often it appears (for the code table)
inline long tv(const CF& x) { return x.f; }
struct CFLess { bool operator()(const CF& a, const CF& b) const { return a.f > b.f || (a.f == b.f && a.ch < b.ch); } };

static RecordList g_records;
static History* g_hist = nullptr;
static RequestQueue* g_queue = nullptr;
static BST g_bst;
static Hierarchy g_hier;
static Huffman g_huff;
static char g_text[2000];
static int g_nextRequest = 1;
static bool g_verbose = false;
static Trace g_trace(600);

static void showTrace(const Trace& t, int limit = 40) {
    if (!g_verbose) return;
    for (int i = 0; i < t.n && i < limit; i++) printf("    step %2d | %s\n", i + 1, t.ev[i].text);
    if (t.n > limit) printf("    ... (%d more steps)\n", t.n - limit);
}

// ------------------------------------------------------------ M1
static void menuRecords() {
    for (;;) {
        printf("\n--- M1 Student Records (%d records) ---\n 1. Show all\n 2. Add a student\n 3. Delete a student\n"
               " 4. Search by ID\n 5. Edit a CGPA\n 6. Sort the records\n 7. Compare storage (array / singly / doubly)\n 0. Back\n", g_records.size());
        int c = readInt("Choose: ", 0, 7);
        if (g_eof || c == 0) return;
        if (c == 1) printStudents(g_records, 100);
        else if (c == 2) {
            Student s;
            s.id = readInt("  ID (1-99999): ", 1, 99999); if (g_eof) return;
            char nm[64]; readLine("  Name: ", nm, sizeof nm); if (g_eof) return;
            if (!nm[0]) { printf("  A name is needed.\n"); continue; }
            copyStr(s.name, nm, sizeof s.name);
            s.cgpa = readDouble("  CGPA (0.0-4.0): ", 0.0, 4.0); if (g_eof) return;
            printf(g_hist->doInsert(s) ? "  Added (you can undo it from the M2 menu).\n" : "  That ID already exists, nothing added.\n");
        } else if (c == 3) {
            int id = readInt("  ID to delete: ", 1, 99999); if (g_eof) return;
            printf(g_hist->doDelete(id) ? "  Deleted (you can undo it from the M2 menu).\n" : "  No student with that ID.\n");
        } else if (c == 4) {
            int id = readInt("  ID to find: ", 1, 99999); if (g_eof) return;
            Counters k; zero(k);
            SNode* p = g_records.find(id, k);
            if (p) printf("  Found: %d  %s  CGPA %.2f   (%ld comparisons, linked list search is O(n))\n", p->s.id, p->s.name, p->s.cgpa, k.comparisons);
            else printf("  Not found after %ld comparisons.\n", k.comparisons);
        } else if (c == 5) {
            int id = readInt("  ID to edit: ", 1, 99999); if (g_eof) return;
            double v = readDouble("  New CGPA (0.0-4.0): ", 0.0, 4.0); if (g_eof) return;
            printf(g_hist->doEdit(id, v) ? "  Updated (you can undo it from the M2 menu).\n" : "  No student with that ID.\n");
        } else if (c == 6) {
            int n = g_records.size();
            if (n == 0) { printf("  Nothing to sort.\n"); continue; }
            printf("  Algorithm: 1 Bubble  2 Insertion  3 Selection  4 Shell  5 Merge  6 Quick  7 Heap\n");
            int algo = readInt("  Choose algorithm: ", 1, 7) - 1; if (g_eof) return;
            printf("  Sort by: 1 ID  2 name  3 CGPA\n");
            int key = readInt("  Choose key: ", 1, 3) - 1; if (g_eof) return;
            Student* arr = new Student[n];
            g_records.toArray(arr, n);
            StudentLess less; less.key = (SortKey)key;
            Counters k; zero(k); g_trace.clear();
            runSort(algo, arr, n, less, k, g_verbose ? &g_trace : nullptr);
            g_records.fromArray(arr, n);
            delete[] arr;
            printf("  %s sort by %s: %ld comparisons, %ld swaps/moves. The list is now in that order:\n", ALGO_NAME[algo], KEY_NAME[key], k.comparisons, k.swaps);
            printStudents(g_records, 10);
            showTrace(g_trace);
        } else {
            Table* t = new Table; buildStorageTable(*t, g_records); printTable(*t); delete t;
            printf("  Doubly linked wins only when you already hold the node. Array wins on memory and indexing.\n");
        }
    }
}

// ------------------------------------------------------------ M2
static void menuDesk() {
    for (;;) {
        printf("\n--- M2 Undo/Redo and Service Desk ---\n 1. Undo\n 2. Redo\n 3. Show the two stacks' sizes\n"
               " 4. Submit a service request\n 5. Serve the next request\n 6. View the next request\n 7. Show the whole queue\n 0. Back\n");
        int c = readInt("Choose: ", 0, 7);
        if (g_eof || c == 0) return;
        char msg[120];
        if (c == 1) { g_hist->undo(msg, sizeof msg); printf("  %s\n", msg); }
        else if (c == 2) { g_hist->redo(msg, sizeof msg); printf("  %s\n", msg); }
        else if (c == 3) printf("  Undo stack: %d command(s)   Redo stack: %d command(s)\n", g_hist->undoSize(), g_hist->redoSize());
        else if (c == 4) {
            Request r; r.id = g_nextRequest;
            char tx[80]; readLine("  Describe the request: ", tx, sizeof tx); if (g_eof) return;
            if (!tx[0]) { printf("  Please type something.\n"); continue; }
            copyStr(r.text, tx, sizeof r.text);
            if (g_queue->enqueue(r)) { printf("  Request #%d submitted. %d waiting.\n", r.id, g_queue->size()); g_nextRequest++; }
            else printf("  The queue is full.\n");
        } else if (c == 5) {
            Request r;
            if (g_queue->dequeue(r)) printf("  Serving #%d: %s   (%d still waiting)\n", r.id, r.text, g_queue->size());
            else printf("  No requests waiting.\n");
        } else if (c == 6) {
            Request r;
            if (g_queue->peek(r)) printf("  Next: #%d %s\n", r.id, r.text); else printf("  No requests waiting.\n");
        } else {
            if (g_queue->isEmpty()) printf("  The queue is empty.\n");
            for (int i = 0; i < g_queue->size(); i++) printf("  %d. #%d %s%s\n", i + 1, g_queue->at(i).id, g_queue->at(i).text, i == 0 ? "   <- front" : "");
        }
    }
}

// ------------------------------------------------------------ M3
static void collectIds(int* ids, int& n) { n = 0; for (SNode* p = g_records.first(); p; p = p->next) ids[n++] = p->s.id; }

static void menuLookup() {
    for (;;) {
        printf("\n--- M3 Fast Lookup ---\n 1. Linear search by ID\n 2. Binary search (iterative)\n 3. Binary search (recursive)\n"
               " 4. Hash table lookup (choose the collision method)\n 5. Compare every method for one ID\n 6. Fill a hash table completely\n 0. Back\n");
        int c = readInt("Choose: ", 0, 6);
        if (g_eof || c == 0) return;
        int n; int* ids = new int[g_records.size() + 1]; collectIds(ids, n);
        int* sorted = new int[n + 1];
        for (int i = 0; i < n; i++) sorted[i] = ids[i];
        { Counters k; zero(k); heapSort(sorted, n, IntLess(), k); }          // binary search needs sorted data
        if (c >= 1 && c <= 5 && n == 0) { printf("  There are no records.\n"); delete[] ids; delete[] sorted; continue; }
        if (c >= 1 && c <= 5) {
            int id = readInt("  ID to find: ", 1, 99999);
            if (g_eof) { delete[] ids; delete[] sorted; return; }
            Counters k; zero(k); g_trace.clear(); Trace* tp = g_verbose ? &g_trace : nullptr; int depth = 0;
            if (c == 1) {
                int i = linearSearch(ids, n, id, k, tp);
                if (i >= 0) printf("  Found at position %d after %ld comparisons.\n", i, k.comparisons);
                else printf("  Not found after %ld comparisons. Linear search must look at every element to be sure: O(n).\n", k.comparisons);
            } else if (c == 2 || c == 3) {
                printf("  (The IDs were sorted first with heap sort, because binary search needs sorted data.)\n");
                int i = (c == 2) ? binarySearchIter(sorted, n, id, k, tp) : binarySearchRec(sorted, 0, n - 1, id, k, 0, depth, tp);
                if (i >= 0) printf("  Found at sorted position %d after %ld comparisons.\n", i, k.comparisons);
                else printf("  Not found after %ld comparisons.\n", k.comparisons);
                if (c == 3) printf("  Deepest recursion: %d calls (the call stack costs O(log n) memory).\n", depth + 1);
            } else if (c == 4) {
                printf("  Method: 1 Separate chaining  2 Linear probing  3 Double hashing\n");
                int m = readInt("  Choose: ", 1, 3);
                printf("  Table size: 1 = 47 (crowded)  2 = 101 (roomy)\n");
                int sz = readInt("  Choose: ", 1, 2); if (g_eof) { delete[] ids; delete[] sorted; return; }
                int size = sz == 1 ? 47 : 101, q = sz == 1 ? 43 : 97;
                Counters ci; zero(ci); bool found;
                if (m == 1) { ChainTable tb(size); for (int i = 0; i < n; i++) tb.insert(ids[i], ci); found = tb.find(id, k, tp); }
                else { OpenTable tb(size, m == 3, q); for (int i = 0; i < n; i++) tb.insert(ids[i], ci); found = tb.find(id, k, tp); }
                printf("  Building the table: %ld collisions, %ld probes for %d inserts (load %.2f).\n", ci.collisions, ci.probes, n, (double)n / size);
                printf(found ? "  Found %d after %ld probes.\n" : "  %d not found after %ld probes.\n", id, k.probes);
            } else {
                BST bst; ChainTable chain(101); OpenTable dbl(101, true, 97); Counters tmp; zero(tmp);
                for (int i = 0; i < n; i++) { bst.insert(ids[i], "", tmp); chain.insert(ids[i], tmp); dbl.insert(ids[i], tmp); }
                Counters a, b, d, e, f, g; zero(a); zero(b); zero(d); zero(e); zero(f); zero(g); int dep = 0;
                linearSearch(ids, n, id, a); binarySearchIter(sorted, n, id, b); binarySearchRec(sorted, 0, n - 1, id, d, 0, dep);
                bst.search(id, e); chain.find(id, f); dbl.find(id, g);
                printf("  Looking for %d among %d records:\n    linear %ld | binary (iterative) %ld | binary (recursive) %ld | BST %ld | hash chaining %ld | hash double %ld\n",
                       id, n, a.comparisons, b.comparisons, d.comparisons, e.comparisons, f.probes, g.probes);
            }
            showTrace(g_trace);
        } else {
            printf("  Table of 7 slots; keys 1, 8, 15, 22, 29, 36, 43 all hash to slot 1 (k mod 7).\n");
            Counters k; zero(k);
            OpenTable lin(7, false, 5), dbl(7, true, 5);
            for (int i = 0; i < 7; i++) { lin.insert(1 + 7 * i, k); dbl.insert(1 + 7 * i, k); }
            Counters c1, c2; zero(c1); zero(c2);
            bool l8 = lin.insert(50, c1), d8 = dbl.insert(50, c2);
            printf("  After 7 inserts both tables are 100%% full. An 8th key: linear %s (%ld probes), double %s (%ld probes).\n",
                   l8 ? "inserted" : "REFUSED", c1.probes, d8 ? "inserted" : "REFUSED", c2.probes);
            printf("  Open addressing cannot grow. Separate chaining never fills: its lists just get longer.\n");
        }
        delete[] ids; delete[] sorted;
    }
}

// ------------------------------------------------------------ M4
static void printKeys(const char* label, const int* a, int n) {
    printf("  %-11s", label);
    for (int i = 0; i < n; i++) printf(" %d", a[i]);
    printf("\n");
}
static void menuCatalog() {
    for (;;) {
        printf("\n--- M4 Course Catalog (%d courses, height %d) ---\n 1. Show all four traversals\n 2. Insert a course\n"
               " 3. Search for a course\n 4. Delete a course\n 5. Show department / program / course hierarchy\n 0. Back\n", g_bst.size(), g_bst.height());
        int c = readInt("Choose: ", 0, 5);
        if (g_eof || c == 0) return;
        Counters k; zero(k);
        if (c == 1) {
            int o[100], n;
            if (g_bst.size() == 0) { printf("  The tree is empty.\n"); continue; }
            g_bst.inorder(o, n); printKeys("Inorder:", o, n);
            g_bst.preorder(o, n); printKeys("Preorder:", o, n);
            g_bst.postorder(o, n); printKeys("Postorder:", o, n);
            g_bst.levelOrder(o, n); printKeys("Level order:", o, n);
            printf("  (Inorder on a BST is always sorted.)\n");
        } else if (c == 2) {
            int key = readInt("  Course number (1-9999): ", 1, 9999); if (g_eof) return;
            char t[64]; readLine("  Title: ", t, sizeof t); if (g_eof) return;
            if (!t[0]) { printf("  A title is needed.\n"); continue; }
            printf(g_bst.insert(key, t, k) ? "  Inserted after %ld comparisons.\n" : "  That course number already exists.\n", k.comparisons);
        } else if (c == 3) {
            int key = readInt("  Course number: ", 1, 9999); if (g_eof) return;
            const BNode* p = g_bst.search(key, k);
            int path[100]; int np = g_bst.pathTo(key, path);
            if (p) printf("  Found: %d %s (%ld comparisons)\n", p->key, p->title, k.comparisons);
            else printf("  Not found (%ld comparisons).\n", k.comparisons);
            printf("  Path from the root:"); for (int i = 0; i < np; i++) printf(" %d", path[i]); printf("\n");
        } else if (c == 4) {
            int key = readInt("  Course number to delete: ", 1, 9999); if (g_eof) return;
            const BNode* p = g_bst.search(key, k);
            const char* why = "";
            if (p) why = (!p->l && !p->r) ? "a leaf" : (p->l && p->r) ? "a node with two children (inorder successor used)" : "a node with one child";
            zero(k);
            if (g_bst.remove(key, k)) printf("  Deleted %d, it was %s.\n", key, why);
            else printf("  No such course.\n");
        } else {
            char lines[64][64]; int n = g_hier.list(lines, 64);
            printf("\n");
            for (int i = 0; i < n; i++) printf("  %s\n", lines[i]);
        }
    }
}

// ------------------------------------------------------------ M5
static void menuMap() {
    for (;;) {
        printf("\n--- M5 Campus Map ---\n 1. List buildings\n 2. Show map (adjacency list)\n 3. Fewest walkways route (BFS)\n"
               " 4. Shortest distance route (Dijkstra)\n 5. Compare BFS and Dijkstra\n 6. Reachability from a building (DFS)\n"
               " 7. Cheapest network - Prim\n 8. Cheapest network - Kruskal\n 9. List vs matrix memory\n"
               "10. Test mode: cut Hostel B off (%s)\n 0. Back\n", "toggle");
        int c = readInt("Choose: ", 0, 10);
        if (g_eof || c == 0) return;
        static bool cut = false;
        if (c == 1) m5::listBuildings();
        else if (c == 2) m5::showMap();
        else if (c == 9) m5::memoryCompare();
        else if (c == 10) { cut = !cut; m5::build(cut); printf("  Hostel B is now %s.\n", cut ? "DISCONNECTED" : "connected again"); }
        else if (c == 7) { m5::MstResult r = m5::prim(g_trace); m5::printMst("Prim", r); showTrace(g_trace, 60); }
        else if (c == 8) { m5::MstResult r = m5::kruskal(g_trace); m5::printMst("Kruskal", r); showTrace(g_trace, 60); }
        else if (c == 6) {
            int s = readInt("  Start building (0-14): ", 0, m5::N - 1); if (g_eof) return;
            m5::DfsResult r = m5::dfs(s, g_trace);
            printf("\n[DFS] Reachable from %s: %d of %d buildings\n  Visit order: ", m5::NAME[s], r.count, m5::N);
            for (int i = 0; i < r.count; i++) printf("%s%s", m5::NAME[r.order[i]], i < r.count - 1 ? ", " : "\n");
            if (r.count < m5::N) {
                printf("  Not reachable: "); bool first = true;
                for (int i = 0; i < m5::N; i++) if (!r.reached[i]) { printf("%s%s", first ? "" : ", ", m5::NAME[i]); first = false; }
                printf("\n");
            }
            m5::printCounters(r.c); showTrace(g_trace, 70);
        } else {
            int s = readInt("  From building (0-14, option 1 lists them): ", 0, m5::N - 1); if (g_eof) return;
            int t = readInt("  To building   (0-14): ", 0, m5::N - 1); if (g_eof) return;
            if (c == 3 || c == 5) { Trace tb(600); m5::PathResult r = m5::bfs(s, t, tb); m5::printRoute("BFS - fewest walkways", r, s, t); g_trace.clear(); showTrace(tb, 60); }
            if (c == 4 || c == 5) { Trace td(600); m5::PathResult r = m5::dijkstra(s, t, td); m5::printRoute("Dijkstra - shortest distance", r, s, t); showTrace(td, 60); }
            if (c == 5) {
                Trace x(600); m5::PathResult b = m5::bfs(s, t, x), d = m5::dijkstra(s, t, x);
                if (b.found && d.found) {
                    bool same = (b.len == d.len);
                    for (int i = 0; same && i < b.len; i++) if (b.path[i] != d.path[i]) same = false;
                    printf("\n  %s\n", same ? "Both methods chose the same route for this pair." : "Different routes: BFS minimises walkways, Dijkstra minimises metres.");
                }
            }
        }
    }
}

// ------------------------------------------------------------ M6
static void menuHuffman() {
    for (;;) {
        printf("\n--- M6 Notice Compression ---\n 1. Show the notice (%d characters)\n 2. Compress it (stats and code table)\n"
               " 3. Decompress and check it matches\n 4. Type my own text\n 0. Back\n", lenStr(g_text));
        int c = readInt("Choose: ", 0, 4);
        if (g_eof || c == 0) return;
        if (c == 1) printf("\n%s\n", g_text);
        else if (c == 4) {
            char tx[1990]; readLine("  Type or paste your text (one line): ", tx, sizeof tx); if (g_eof) return;
            if (!tx[0]) { printf("  Nothing typed, keeping the old text.\n"); continue; }
            copyStr(g_text, tx, sizeof g_text);
            printf("  Using your text (%d characters).%s\n", lenStr(g_text), lenStr(g_text) < 500 ? " The project asks for at least 500 for the demo." : "");
        } else {
            Trace t(400);
            HuffStats s = huffmanStats(g_huff, g_text, g_verbose ? &t : nullptr);
            if (c == 2) {
                CF list[256]; int n = 0;
                for (int ch = 0; ch < 256; ch++) if (g_huff.freqOf(ch)) { list[n].ch = ch; list[n].f = g_huff.freqOf(ch); n++; }
                { Counters k; zero(k); insertionSort(list, n, CFLess(), k); }
                printf("\n  Code table (most frequent first)\n  char  count  code\n");
                for (int i = 0; i < n && i < 14; i++) { char nm[8]; charName(list[i].ch, nm, sizeof nm); printf("  %-5s %5ld  %s\n", nm, list[i].f, g_huff.codeOf(list[i].ch)); }
                if (n > 14) printf("  ... (%d more characters, the rarest have the longest codes)\n", n - 14);
                printf("\n  Original : %ld characters x 8 bits = %ld bits\n  Compressed: %ld bits (about %ld bytes)\n  Ratio    : %.3f   Space saved: %.1f%%\n",
                       s.chars, s.origBits, s.compBits, (s.compBits + 7) / 8, s.ratio, s.savedPct);
                printf("  Not counted: the code table you would need to store to decode later.\n");
                showTrace(t, 30);
            } else {
                long bits; char* enc = g_huff.encode(g_text, bits);
                char* dec = g_huff.decode(enc);
                printf("\n  First bits : %.64s%s\n", enc, bits > 64 ? "..." : "");
                printf("  Decoded    : %.80s%s\n", dec, lenStr(dec) > 80 ? "..." : "");
                printf("  Decoded text equals the original: %s\n", s.ok ? "YES (lossless)" : "NO - BUG");
                delete[] enc; delete[] dec;
            }
        }
    }
}

// ------------------------------------------------------------ evaluation, tests, export
static void printEvaluation() {
    Table* t = new Table;
    buildStorageTable(*t, g_records); printTable(*t);
    Table* a = new Table; Table* b = new Table;
    printf("\n(Sorting: 7 algorithms x 4 input cases x 3 sizes. This takes a moment for n = 5000.)\n");
    buildSortTables(*a, *b); printTable(*a); printTable(*b);
    printf("\nHow to read the sorting tables: bubble and insertion collapse to about n comparisons on SORTED input\n"
           "(early exit / nothing to shift), selection never improves, quick sort gets slow on sorted or reverse\n"
           "input because its pivot is the last element, and merge and heap stay near n log n for every input.\n");
    buildSearchTable(*t, g_records); printTable(*t);
    buildHashTable(*t, g_records); printTable(*t);
    printf("\nAt load 0.85 (m=47) linear probing needs more probes than double hashing because its clusters grow;\n"
           "at load 0.40 (m=101) all three are close. Chaining never fills up.\n");
    buildGraphTable(*t, 0, 6); printTable(*t);
    buildCompressionTable(*t, NOTICE_TEXT); printTable(*t);
    delete t; delete a; delete b;
}
static int printTests() {
    Table* t = new Table;
    t->init("Correctness tests: input, expected output, actual output", 6, "Area", "Operation", "Input", "Expected", "Actual", "Result");
    TestLog L{t, 0, 0};
    runTests(L);
    printTable(*t);
    printf("\n%d of %d tests passed.\n", L.passed, L.total);
    int failed = L.total - L.passed;
    delete t;
    return failed;
}

int main(int argc, char** argv) {
    if (argc > 1 && strcmp(argv[1], "--test") == 0) return printTests() ? 1 : 0;
    if (argc > 1 && strcmp(argv[1], "--eval") == 0) { loadSampleStudents(g_records); printEvaluation(); return 0; }
    if (argc > 1 && strcmp(argv[1], "--export") == 0) {
        int p, t;
        if (!exportAll("smart_campus_export.json", &p, &t)) { printf("Could not write smart_campus_export.json\n"); return 1; }
        printf("Wrote smart_campus_export.json (%d of %d tests passed).\n", p, t);
        return 0;
    }

    loadSampleStudents(g_records);
    g_hist = new History(g_records, nullptr);
    g_queue = new RequestQueue(50, nullptr);
    loadSampleCourses(g_bst);
    loadSampleHierarchy(g_hier);
    m5::build(false);
    copyStr(g_text, NOTICE_TEXT, sizeof g_text);

    printf("=== SMART CAMPUS ASSISTANT ===\n");
    for (;;) {
        printf("\n 1. Student records           (M1: linked list + 7 sorts)\n 2. Undo/redo and service desk (M2: stacks + queue)\n"
               " 3. Fast lookup               (M3: searching + hashing)\n 4. Course catalog            (M4: BST + recursion)\n"
               " 5. Campus map                (M5: graph, BFS, DFS, Dijkstra, MST)\n 6. Notice compression       (M6: Huffman coding)\n"
               " 7. Evaluation tables\n 8. Run the correctness tests\n 9. Export for the GUI viewer\n10. Step-by-step trace: %s (toggle)\n 0. Exit\n",
               g_verbose ? "ON" : "OFF");
        int c = readInt("Choose: ", 0, 10);
        if (g_eof || c == 0) break;
        switch (c) {
            case 1: menuRecords(); break;
            case 2: menuDesk(); break;
            case 3: menuLookup(); break;
            case 4: menuCatalog(); break;
            case 5: menuMap(); break;
            case 6: menuHuffman(); break;
            case 7: printEvaluation(); break;
            case 8: printTests(); break;
            case 9: {
                int p, t;
                if (exportAll("smart_campus_export.json", &p, &t)) printf("  Saved smart_campus_export.json. Open viewer.html and load that file.\n");
                else printf("  Could not write the file (is the folder writable?).\n");
                m5::build(false);
                break;
            }
            case 10: g_verbose = !g_verbose; printf("  Trace is now %s. It prints the steps of sorts, searches, graph and Huffman runs.\n", g_verbose ? "ON" : "OFF"); break;
        }
        if (g_eof) break;
    }
    printf("Bye.\n");
    return 0;
}
