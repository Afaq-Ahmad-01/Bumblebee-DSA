// =============================================================================
//  tests.h - correctness test table (input, expected output, actual output)
//  for every operation of every ADT, including empty and single-item cases.
// =============================================================================
#pragma once
#include "eval.h"

struct TestLog { Table* t; int total, passed; };

inline void chk(TestLog& L, const char* area, const char* op, const char* input, const char* expected, const char* actual) {
    bool ok = eqStr(expected, actual);
    L.total++; if (ok) L.passed++;
    int r = L.t->addRow();
    L.t->set(r, 0, "%s", area); L.t->set(r, 1, "%s", op); L.t->set(r, 2, "%s", input);
    L.t->set(r, 3, "%s", expected); L.t->set(r, 4, "%s", actual); L.t->set(r, 5, "%s", ok ? "PASS" : "FAIL");
}
inline void chkI(TestLog& L, const char* area, const char* op, const char* input, long expected, long actual) {
    char e[40], a[40]; snprintf(e, sizeof e, "%ld", expected); snprintf(a, sizeof a, "%ld", actual);
    chk(L, area, op, input, e, a);
}
inline void chkB(TestLog& L, const char* area, const char* op, const char* input, bool expected, bool actual) {
    chk(L, area, op, input, expected ? "true" : "false", actual ? "true" : "false");
}
inline void joinInts(const int* a, int n, char* out, int cap) {
    int k = 0; out[0] = 0;
    for (int i = 0; i < n && k < cap - 8; i++) k += snprintf(out + k, cap - k, "%s%d", i ? " " : "", a[i]);
}
inline void listIds(const RecordList& l, char* out, int cap) {
    int k = 0; out[0] = 0;
    for (SNode* p = l.first(); p && k < cap - 8; p = p->next) k += snprintf(out + k, cap - k, "%s%d", k ? " " : "", p->s.id);
}
inline Student mk(int id, const char* name, double g) { Student s; s.id = id; copyStr(s.name, name, sizeof s.name); s.cgpa = g; return s; }

inline void runTests(TestLog& L) {
    char buf[200];
    Counters c; zero(c);

    // ---------------- M1 RecordList ----------------
    {
        RecordList l;
        chkI(L, "M1 list", "size", "empty list", 0, l.size());
        chkB(L, "M1 list", "find", "empty list, id 5", false, l.find(5, c) != nullptr);
        chkB(L, "M1 list", "removeById", "empty list, id 5", false, l.removeById(5, nullptr, c));
        l.append(mk(10, "A", 3.0));
        chkI(L, "M1 list", "append then size", "append 10", 1, l.size());
        chkB(L, "M1 list", "find", "single item, id 10", true, l.find(10, c) != nullptr);
        l.append(mk(20, "B", 3.1)); l.append(mk(30, "C", 3.2));
        listIds(l, buf, sizeof buf); chk(L, "M1 list", "append x3", "10, 20, 30", "10 20 30", buf);
        l.removeById(20, nullptr, c); listIds(l, buf, sizeof buf); chk(L, "M1 list", "remove middle", "remove 20", "10 30", buf);
        l.removeById(10, nullptr, c); listIds(l, buf, sizeof buf); chk(L, "M1 list", "remove head", "remove 10", "30", buf);
        l.prepend(mk(5, "D", 2.0)); listIds(l, buf, sizeof buf); chk(L, "M1 list", "prepend", "prepend 5", "5 30", buf);
        l.removeById(30, nullptr, c); listIds(l, buf, sizeof buf); chk(L, "M1 list", "remove tail", "remove 30", "5", buf);
        double old = 0;
        chkB(L, "M1 list", "updateCgpa", "id 5 to 3.9", true, l.updateCgpa(5, 3.9, &old, c));
        chkB(L, "M1 list", "updateCgpa missing", "id 99", false, l.updateCgpa(99, 3.0, &old, c));
        l.removeById(5, nullptr, c);
        chkI(L, "M1 list", "remove the only item", "remove 5", 0, l.size());
        l.append(mk(1, "E", 1.0));                                        // list still usable after being emptied
        chkI(L, "M1 list", "append after emptying", "append 1", 1, l.size());
    }

    // ---------------- M1 sorts ----------------
    {
        for (int algo = 0; algo < NUM_ALGOS; algo++) {
            int good = 0;
            for (int cs = 0; cs < NUM_CASES; cs++) {
                int a[60]; Rng r(7 + cs); makeInts(a, 60, cs, r);
                long sumBefore = 0, sumAfter = 0;
                for (int i = 0; i < 60; i++) sumBefore += a[i];
                Counters k; zero(k); runSort(algo, a, 60, IntLess(), k);
                for (int i = 0; i < 60; i++) sumAfter += a[i];
                if (isSorted(a, 60, IntLess()) && sumBefore == sumAfter) good++;      // sorted AND nothing lost
            }
            chkI(L, "M1 sort", ALGO_NAME[algo], "random, sorted, reverse, duplicates (n=60)", 4, good);
        }
        int e0[1] = {0}; int one[1] = {7}; int two[2] = {9, 4};
        Counters k; zero(k);
        runSort(MERGE, e0, 0, IntLess(), k); runSort(QUICK, e0, 0, IntLess(), k); runSort(HEAP, e0, 0, IntLess(), k);
        chkI(L, "M1 sort", "empty array (n=0)", "merge, quick, heap", 0, k.comparisons);
        for (int algo = 0; algo < NUM_ALGOS; algo++) runSort(algo, one, 1, IntLess(), k);
        chkI(L, "M1 sort", "single item stays", "n=1, all 7", 7, one[0]);
        for (int algo = 0; algo < NUM_ALGOS; algo++) { two[0] = 9; two[1] = 4; runSort(algo, two, 2, IntLess(), k); if (!(two[0] == 4 && two[1] == 9)) chkI(L, "M1 sort", ALGO_NAME[algo], "two items 9,4", 4, two[0]); }
        chkI(L, "M1 sort", "two items 9,4", "all 7 give 4 9", 4, two[0]);

        const int stableAlgos[3] = {BUBBLE, INSERTION, MERGE};
        for (int s = 0; s < 3; s++) {
            Student st[6]; double g[6] = {3, 2, 3, 2, 3, 2};
            for (int i = 0; i < 6; i++) st[i] = mk(i + 1, "x", g[i]);
            StudentLess less; less.key = BY_CGPA;
            Counters kk; zero(kk); runSort(stableAlgos[s], st, 6, less, kk);
            int ids[6]; for (int i = 0; i < 6; i++) ids[i] = st[i].id;
            joinInts(ids, 6, buf, sizeof buf);
            chk(L, "M1 sort", "stable on equal CGPA", ALGO_NAME[stableAlgos[s]], "2 4 6 1 3 5", buf);
        }
        Student byName[3] = {mk(1, "Zara", 3), mk(2, "Ali", 3), mk(3, "Mona", 3)};
        StudentLess ln; ln.key = BY_NAME; Counters kn; zero(kn); heapSort(byName, 3, ln, kn);
        snprintf(buf, sizeof buf, "%s %s %s", byName[0].name, byName[1].name, byName[2].name);
        chk(L, "M1 sort", "by name", "Zara, Ali, Mona", "Ali Mona Zara", buf);
    }

    // ---------------- M2 stack, queue, history ----------------
    {
        CmdStack st(3);
        Cmd x{CMD_INSERT, Student{}, mk(1, "a", 1)}, y = x, z = x, w = x; y.after.id = 2; z.after.id = 3; w.after.id = 4;
        Cmd out;
        chkB(L, "M2 stack", "pop on empty", "new stack", false, st.pop(out));
        chkB(L, "M2 stack", "peek on empty", "new stack", false, st.peek(out));
        chkB(L, "M2 stack", "isEmpty", "new stack", true, st.isEmpty());
        st.push(x); st.push(y); st.push(z);
        chkB(L, "M2 stack", "push on full", "capacity 3, 4th push", false, st.push(w));
        st.peek(out); chkI(L, "M2 stack", "peek", "after 1,2,3", 3, out.after.id);
        st.pop(out); chkI(L, "M2 stack", "pop (LIFO)", "after 1,2,3", 3, out.after.id);
        st.pop(out); chkI(L, "M2 stack", "pop (LIFO)", "next", 2, out.after.id);
        chkI(L, "M2 stack", "size", "one left", 1, st.size());

        RequestQueue q(3);
        Request r1{1, "a"}, r2{2, "b"}, r3{3, "c"}, r4{4, "d"}, r5{5, "e"}, o;
        chkB(L, "M2 queue", "dequeue on empty", "new queue", false, q.dequeue(o));
        chkB(L, "M2 queue", "peek on empty", "new queue", false, q.peek(o));
        q.enqueue(r1); q.enqueue(r2); q.enqueue(r3);
        chkB(L, "M2 queue", "enqueue on full", "capacity 3, 4th", false, q.enqueue(r4));
        q.peek(o); chkI(L, "M2 queue", "peek", "after 1,2,3", 1, o.id);
        q.dequeue(o); chkI(L, "M2 queue", "dequeue (FIFO)", "after 1,2,3", 1, o.id);
        q.dequeue(o); q.enqueue(r4); q.enqueue(r5);                      // the front index wraps round the array here
        int got[3]; for (int i = 0; i < 3; i++) { q.dequeue(o); got[i] = o.id; }
        joinInts(got, 3, buf, sizeof buf); chk(L, "M2 queue", "circular wrap-around", "1,2,3 then 4,5", "3 4 5", buf);
        chkB(L, "M2 queue", "isEmpty", "all served", true, q.isEmpty());

        RecordList l; l.append(mk(1, "A", 3.0)); l.append(mk(2, "B", 3.5));
        History h(l);
        char m[100];
        chkB(L, "M2 undo", "undo with nothing", "new history", false, h.undo(m, sizeof m));
        chkB(L, "M2 undo", "redo with nothing", "new history", false, h.redo(m, sizeof m));
        h.doInsert(mk(3, "C", 2.5));
        chkB(L, "M2 undo", "duplicate ID refused", "insert id 3 again", false, h.doInsert(mk(3, "C2", 1.0)));
        h.undo(m, sizeof m); listIds(l, buf, sizeof buf); chk(L, "M2 undo", "undo insert", "insert 3, undo", "1 2", buf);
        h.redo(m, sizeof m); listIds(l, buf, sizeof buf); chk(L, "M2 undo", "redo insert", "then redo", "1 2 3", buf);
        h.doEdit(2, 4.0); h.undo(m, sizeof m);
        chkI(L, "M2 undo", "undo edit (CGPA x10)", "2: 3.5 to 4.0, undo", 35, (long)(l.find(2, c)->s.cgpa * 10 + 0.5));
        h.doDelete(1); h.undo(m, sizeof m);
        chkB(L, "M2 undo", "undo delete restores record", "delete 1, undo", true, l.find(1, c) != nullptr);
        h.undo(m, sizeof m);                                              // undo the edit (back on redo stack)
        h.doEdit(1, 2.0);                                                 // a NEW edit must clear redo
        chkB(L, "M2 undo", "new edit clears redo", "edit after undo, redo", false, h.redo(m, sizeof m));
    }

    // ---------------- M3 searching and hashing ----------------
    {
        int a[5] = {2, 5, 9, 14, 20}; int depth = 0;
        chkI(L, "M3 search", "linear found", "14 in 2,5,9,14,20", 3, linearSearch(a, 5, 14, c));
        chkI(L, "M3 search", "linear not found", "7", -1, linearSearch(a, 5, 7, c));
        chkI(L, "M3 search", "linear empty array", "n=0", -1, linearSearch(a, 0, 7, c));
        chkI(L, "M3 search", "binary iterative found", "20 (last)", 4, binarySearchIter(a, 5, 20, c));
        chkI(L, "M3 search", "binary iterative found", "2 (first)", 0, binarySearchIter(a, 5, 2, c));
        chkI(L, "M3 search", "binary iterative not found", "1", -1, binarySearchIter(a, 5, 1, c));
        chkI(L, "M3 search", "binary iterative empty", "n=0", -1, binarySearchIter(a, 0, 1, c));
        chkI(L, "M3 search", "binary recursive found", "9", 2, binarySearchRec(a, 0, 4, 9, c, 0, depth));
        chkI(L, "M3 search", "binary recursive not found", "21", -1, binarySearchRec(a, 0, 4, 21, c, 0, depth));
        int one[1] = {7};
        chkI(L, "M3 search", "single item (binary)", "7 in [7]", 0, binarySearchIter(one, 1, 7, c));
        Counters w; zero(w); int big[64]; for (int i = 0; i < 64; i++) big[i] = i;
        binarySearchIter(big, 64, 63, w);
        chkB(L, "M3 search", "binary worst case <= log2(n)+1", "64 items", true, w.comparisons <= 7);

        ChainTable ct(7);
        ct.insert(1, c); ct.insert(8, c); ct.insert(15, c);
        chkB(L, "M3 chaining", "find colliding keys", "1, 8, 15 in one bucket", true, ct.find(1, c) && ct.find(8, c) && ct.find(15, c));
        chkB(L, "M3 chaining", "find missing", "22", false, ct.find(22, c));
        chkI(L, "M3 chaining", "bucket length", "bucket 1", 3, ct.bucketLength(1));
        OpenTable lp(7, false, 5);
        Counters ci; zero(ci);
        lp.insert(1, ci); lp.insert(8, ci); lp.insert(15, ci);
        chkI(L, "M3 linear", "collisions", "1, 8, 15 (all slot 1)", 3, ci.collisions);
        chkB(L, "M3 linear", "find after collisions", "15", true, lp.find(15, c));
        chkB(L, "M3 linear", "find missing", "22", false, lp.find(22, c));
        OpenTable lf(7, false, 5), df(7, true, 5);
        bool allLinear = true, allDouble = true;
        for (int i = 0; i < 7; i++) { allLinear = allLinear && lf.insert(1 + 7 * i, c); allDouble = allDouble && df.insert(1 + 7 * i, c); }
        chkB(L, "M3 linear", "fills all 7 slots", "7 keys, all hash to slot 1", true, allLinear);
        chkB(L, "M3 linear", "insert into full table", "8th key", false, lf.insert(100, c));
        chkB(L, "M3 double", "fills all 7 slots", "m=7, q=5", true, allDouble);
        chkB(L, "M3 double", "insert into full table", "8th key", false, df.insert(100, c));
        chkB(L, "M3 double", "find in a full table", "29", true, df.find(29, c));
        chkB(L, "M3 double", "missing key in a full table", "100 (terminates)", false, df.find(100, c));
    }

    // ---------------- M4 BST and hierarchy ----------------
    {
        BST t;
        chkB(L, "M4 BST", "search in empty tree", "key 5", false, t.search(5, c) != nullptr);
        chkB(L, "M4 BST", "remove from empty tree", "key 5", false, t.remove(5, c));
        const int keys[7] = {50, 30, 70, 20, 40, 60, 80};
        for (int i = 0; i < 7; i++) t.insert(keys[i], "x", c);
        chkB(L, "M4 BST", "duplicate insert", "50 again", false, t.insert(50, "x", c));
        chkI(L, "M4 BST", "size", "7 keys", 7, t.size());
        int o[20], k;
        t.inorder(o, k); joinInts(o, k, buf, sizeof buf); chk(L, "M4 BST", "inorder", "50 30 70 20 40 60 80", "20 30 40 50 60 70 80", buf);
        t.preorder(o, k); joinInts(o, k, buf, sizeof buf); chk(L, "M4 BST", "preorder", "same tree", "50 30 20 40 70 60 80", buf);
        t.postorder(o, k); joinInts(o, k, buf, sizeof buf); chk(L, "M4 BST", "postorder", "same tree", "20 40 30 60 80 70 50", buf);
        t.levelOrder(o, k); joinInts(o, k, buf, sizeof buf); chk(L, "M4 BST", "level order", "same tree", "50 30 70 20 40 60 80", buf);
        chkB(L, "M4 BST", "search found", "60", true, t.search(60, c) != nullptr);
        chkB(L, "M4 BST", "search missing", "65", false, t.search(65, c) != nullptr);
        chkI(L, "M4 BST", "height", "7 keys, balanced", 3, t.height());
        chkB(L, "M4 BST", "delete missing", "99", false, t.remove(99, c));
        t.remove(20, c); t.inorder(o, k); joinInts(o, k, buf, sizeof buf); chk(L, "M4 BST", "delete a LEAF", "20", "30 40 50 60 70 80", buf);
        t.remove(30, c); t.inorder(o, k); joinInts(o, k, buf, sizeof buf); chk(L, "M4 BST", "delete ONE child", "30 (only child 40)", "40 50 60 70 80", buf);
        t.remove(50, c); t.preorder(o, k); joinInts(o, k, buf, sizeof buf); chk(L, "M4 BST", "delete TWO children (root)", "50, successor 60", "60 40 70 80", buf);
        chkI(L, "M4 BST", "size after 3 deletes", "7 - 3", 4, t.size());
        BST single; single.insert(1, "a", c); single.remove(1, c);
        chkB(L, "M4 BST", "delete the only node", "tree of one", true, single.getRoot() == nullptr && single.size() == 0);
        BST sorted; for (int i = 1; i <= 10; i++) sorted.insert(i, "x", c);
        chkI(L, "M4 BST", "sorted input = worst case height", "keys 1..10", 10, sorted.height());

        Hierarchy hh; loadSampleHierarchy(hh);
        char lines[64][64]; int n = hh.list(lines, 64);
        chkI(L, "M4 hierarchy", "recursive listing prints every node", "sample catalog", hh.size(), n);
        chk(L, "M4 hierarchy", "first line is the root", "sample catalog", "University", lines[0]);
    }

    // ---------------- M5 graph ----------------
    {
        Trace tc(300);
        m5::build(false);
        m5::PathResult b = m5::bfs(0, 6, tc), d = m5::dijkstra(0, 6, tc), same = m5::bfs(3, 3, tc), same2 = m5::dijkstra(3, 3, tc);
        chkI(L, "M5 graph", "BFS walkways", "Main Gate to Library", 2, b.hops);
        chkI(L, "M5 graph", "BFS metres", "Main Gate to Library", 270, b.dist);
        chkI(L, "M5 graph", "Dijkstra metres", "Main Gate to Library", 230, d.dist);
        chkI(L, "M5 graph", "Dijkstra walkways", "Main Gate to Library", 3, d.hops);
        chkB(L, "M5 graph", "BFS and Dijkstra differ", "same pair", true, b.hops != d.hops);
        chkI(L, "M5 graph", "BFS same building", "Mosque to Mosque", 0, same.hops);
        chkI(L, "M5 graph", "Dijkstra same building", "Mosque to Mosque", 0, same2.dist);
        m5::MstResult p = m5::prim(tc), kr = m5::kruskal(tc);
        chkI(L, "M5 graph", "Prim edges", "15 buildings", 14, p.count);
        chkI(L, "M5 graph", "Kruskal edges", "15 buildings", 14, kr.count);
        chkB(L, "M5 graph", "Prim total = Kruskal total", "both methods", true, p.total == kr.total);
        m5::DfsResult g = m5::dfs(0, tc);
        chkI(L, "M5 graph", "DFS reaches everything", "from Main Gate", 15, g.count);
        m5::build(true);
        m5::DfsResult g2 = m5::dfs(0, tc);
        chkI(L, "M5 graph", "DFS with Hostel B cut off", "from Main Gate", 14, g2.count);
        m5::PathResult nb = m5::bfs(0, 11, tc), nd = m5::dijkstra(0, 11, tc);
        chkB(L, "M5 graph", "BFS to unreachable building", "Hostel B", false, nb.found);
        chkB(L, "M5 graph", "Dijkstra to unreachable building", "Hostel B", false, nd.found);
        m5::MstResult dp = m5::prim(tc);
        chkB(L, "M5 graph", "Prim on a disconnected map", "Hostel B cut off", false, dp.connected);
        m5::build(false);
    }

    // ---------------- M6 Huffman ----------------
    {
        Huffman h;
        chkB(L, "M6 Huffman", "notice is at least 500 characters", "the sample notice", true, lenStr(NOTICE_TEXT) >= 500);
        HuffStats s = huffmanStats(h, NOTICE_TEXT);
        chkB(L, "M6 Huffman", "decode(encode(text)) = text", "sample notice", true, s.ok);
        chkB(L, "M6 Huffman", "compressed is smaller", "sample notice", true, s.compBits < s.origBits);
        const char* texts[5] = {"aaaa", "ab", "hello world\nhello", "", "x"};
        const char* names[5] = {"one repeated char", "two chars", "spaces and newline", "empty text", "single char"};
        for (int i = 0; i < 5; i++) {
            HuffStats t = huffmanStats(h, texts[i]);
            chkB(L, "M6 Huffman", "round trip", names[i], true, t.ok);
        }
        huffmanStats(h, "aaaa");
        chk(L, "M6 Huffman", "code for a one-letter text", "\"aaaa\"", "0", h.codeOf('a'));
        huffmanStats(h, "ab");
        chkI(L, "M6 Huffman", "two letters get 1-bit codes", "\"ab\"", 1, lenStr(h.codeOf('a')));
        huffmanStats(h, "aaaabbc");
        chkB(L, "M6 Huffman", "frequent letter has the shortest code", "aaaabbc", true, lenStr(h.codeOf('a')) < lenStr(h.codeOf('c')));
        MinHeap mh(4);
        HuffNode n1{0, 'a', 5, 0, 0, nullptr, nullptr}, n2{1, 'b', 2, 1, 0, nullptr, nullptr}, n3{2, 'c', 9, 2, 0, nullptr, nullptr};
        mh.insert(&n1); mh.insert(&n2); mh.insert(&n3);
        int order[3]; for (int i = 0; i < 3; i++) order[i] = (int)mh.extractMin()->freq;
        joinInts(order, 3, buf, sizeof buf); chk(L, "M6 heap", "extractMin order", "5, 2, 9", "2 5 9", buf);
    }
}
