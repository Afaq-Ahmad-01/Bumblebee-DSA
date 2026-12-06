// =============================================================================
//  export.h - writes smart_campus_export.json for the HTML viewer.
//  Each section runs the REAL algorithms with a Trace attached and saves the steps.
//  The viewer only replays and draws them; it never computes anything itself.
// =============================================================================
#pragma once
#include "tests.h"

inline void exportRecords(FILE* f, const RecordList& l) {
    fputs("\"records\":[", f);
    bool first = true;
    for (SNode* p = l.first(); p; p = p->next) {
        fprintf(f, "%s{\"id\":%d,\"name\":", first ? "" : ",", p->s.id); jstr(f, p->s.name);
        fprintf(f, ",\"cgpa\":%.2f}", p->s.cgpa);
        first = false;
    }
    fputc(']', f);
}

inline void exportSorting(FILE* f) {
    Rng r(12345);
    int values[16];
    for (int i = 0; i < 16; i++) values[i] = r.range(5, 95);
    fputs("\"sorting\":{\"values\":", f); jints(f, values, 16); fputs(",\"algos\":[", f);
    for (int algo = 0; algo < NUM_ALGOS; algo++) {
        int a[16]; for (int i = 0; i < 16; i++) a[i] = values[i];
        Counters c; zero(c); Trace t(1500);
        runSort(algo, a, 16, IntLess(), c, &t);
        if (!isSorted(a, 16, IntLess())) fprintf(stderr, "BUG: %s did not sort\n", ALGO_NAME[algo]);
        fprintf(f, "%s{\"name\":\"%s\",\"comparisons\":%ld,\"swaps\":%ld,\"trace\":", algo ? "," : "", ALGO_NAME[algo], c.comparisons, c.swaps);
        jtrace(f, t); fputc('}', f);
    }
    fputs("]}", f);
}

inline void exportDesk(FILE* f) {
    Trace t(300);
    RecordList l; loadSampleStudents(l);
    History h(l, &t);
    RequestQueue q(20, &t);
    char msg[100];
    SNode* sp = l.first();
    int idA = sp->s.id; sp = sp->next; int idB = sp->s.id; sp = sp->next; int idC = sp->s.id;   // three existing students
    t.add("note", -1, 0, 0, "", "UNDO / REDO: add student 20001, edit student %d, delete student %d", idA, idB);
    h.doInsert(Student{20001, "Zara Ali", 3.4});
    h.doEdit(idA, 3.9);
    h.doDelete(idB);
    t.add("note", -1, 0, 0, "", "Now undo twice: each undo moves a command from the Undo stack to the Redo stack");
    h.undo(msg, sizeof msg); h.undo(msg, sizeof msg);
    t.add("note", -1, 0, 0, "", "Redo once: the command moves back");
    h.redo(msg, sizeof msg);
    t.add("note", -1, 0, 0, "", "A NEW edit (student %d) makes the old redo history meaningless, so Redo is cleared", idC);
    h.doEdit(idC, 2.2);
    t.add("note", -1, 0, 0, "", "SERVICE DESK: four requests arrive");
    const char* texts[5] = {"Transcript copy", "ID card lost", "Fee challan", "Hostel letter", "Degree attestation"};
    for (int i = 0; i < 4; i++) { Request r; r.id = 501 + i; copyStr(r.text, texts[i], sizeof r.text); q.enqueue(r); }
    Request o;
    t.add("note", -1, 0, 0, "", "View next (peek) does not remove anything");
    q.peek(o);
    t.add("note", -1, 0, 0, "", "Serve two requests from the front: first come, first served");
    q.dequeue(o); q.dequeue(o);
    t.add("note", -1, 0, 0, "", "A new request joins the back");
    { Request r; r.id = 505; copyStr(r.text, texts[4], sizeof r.text); q.enqueue(r); }
    q.dequeue(o);
    fputs("\"desk\":{\"trace\":", f); jtrace(f, t); fputc('}', f);
}

inline void exportLookup(FILE* f) {
    RecordList sample; loadSampleStudents(sample);
    int all[40], na = 0;
    for (SNode* p = sample.first(); p && na < 40; p = p->next) all[na++] = p->s.id;
    { Counters k; zero(k); heapSort(all, na, IntLess(), k); }    // binary search needs sorted data
    int demo[16];
    for (int i = 0; i < 16; i++) demo[i] = all[(i * 5) / 2];     // 16 of the 40 IDs, in sorted order
    int absent = demo[3] + 1;                                    // a value that is not in the data
    for (bool again = true; again;) { again = false; for (int i = 0; i < na; i++) if (all[i] == absent) { absent++; again = true; } }
    int targets[2] = {demo[11], absent};                         // one present, one absent
    fputs("\"lookup\":{\"array\":", f); jints(f, demo, 16); fputs(",\"cases\":[", f);
    for (int k = 0; k < 2; k++) {
        Counters c1, c2, c3; zero(c1); zero(c2); zero(c3);
        Trace t1(100), t2(100), t3(100); int depth = 0;
        int i1 = linearSearch(demo, 16, targets[k], c1, &t1);
        int i2 = binarySearchIter(demo, 16, targets[k], c2, &t2);
        int i3 = binarySearchRec(demo, 0, 15, targets[k], c3, 0, depth, &t3);
        fprintf(f, "%s{\"target\":%d,\"found\":%s,\"depth\":%d,\"linear\":{\"counters\":", k ? "," : "", targets[k], i1 >= 0 ? "true" : "false", depth + 1);
        jcounters(f, c1); fputs(",\"trace\":", f); jtrace(f, t1);
        fputs("},\"binIter\":{\"counters\":", f); jcounters(f, c2); fputs(",\"trace\":", f); jtrace(f, t2);
        fputs("},\"binRec\":{\"counters\":", f); jcounters(f, c3); fputs(",\"trace\":", f); jtrace(f, t3);
        fputs("}}", f);
        (void)i2; (void)i3;
    }
    fputs("],\"hash\":{\"m\":47,", f);
    RecordList l; loadSampleStudents(l);
    int ids[40]; int n = 0;
    for (SNode* p = l.first(); p && n < 40; p = p->next) ids[n++] = p->s.id;
    fputs("\"ids\":", f); jints(f, ids, n); fputs(",\"methods\":[", f);
    for (int m = 0; m < 3; m++) {
        Counters c; zero(c); Trace t(900);
        if (m == 0) { ChainTable tb(47); for (int i = 0; i < n; i++) tb.insert(ids[i], c, &t); }
        else { OpenTable tb(47, m == 2, 43); for (int i = 0; i < n; i++) tb.insert(ids[i], c, &t); }
        const char* names[3] = {"Separate chaining", "Linear probing", "Double hashing"};
        fprintf(f, "%s{\"name\":\"%s\",\"collisions\":%ld,\"probes\":%ld,\"trace\":", m ? "," : "", names[m], c.collisions, c.probes);
        jtrace(f, t); fputc('}', f);
    }
    fputs("]}}", f);
}

inline void jnodes(FILE* f, const BNode* p, bool& first) {
    if (!p) return;
    fprintf(f, "%s{\"k\":%d,\"t\":", first ? "" : ",", p->key); first = false;
    jstr(f, p->title);
    fprintf(f, ",\"l\":%d,\"r\":%d}", p->l ? p->l->key : -1, p->r ? p->r->key : -1);
    jnodes(f, p->l, first); jnodes(f, p->r, first);
}
inline void jframe(FILE* f, bool& firstFrame, const BST& t, const int* hl, int nh, const char* text) {
    fprintf(f, "%s{\"text\":", firstFrame ? "" : ","); firstFrame = false;
    jstr(f, text); fputs(",\"hl\":", f); jints(f, hl, nh); fputs(",\"nodes\":[", f);
    bool first = true; jnodes(f, t.getRoot(), first);
    fputs("]}", f);
}

inline void exportCatalog(FILE* f) {
    BST t; Counters c; zero(c);
    static const int codes[12] = {201, 102, 301, 101, 203, 302, 401, 202, 303, 205, 305, 402};
    static const char* titles[12] = {"Data Structures", "Calculus", "Algorithms", "Programming Fundamentals",
        "Object Oriented Programming", "Operating Systems", "Machine Learning", "Discrete Mathematics",
        "Databases", "Digital Logic", "Software Engineering", "Computer Networks"};
    fputs("\"catalog\":{\"frames\":[", f);
    bool first = true; int path[40] = {0}; char text[160];
    jframe(f, first, t, path, 0, "Empty tree");
    for (int i = 0; i < 12; i++) {
        t.insert(codes[i], titles[i], c);
        int np = t.pathTo(codes[i], path);
        snprintf(text, sizeof text, "Insert %d (%s): go left if smaller, right if larger, attach as a new leaf", codes[i], titles[i]);
        jframe(f, first, t, path, np, text);
    }
    int np = t.pathTo(303, path);
    jframe(f, first, t, path, np, "Search 303: follow the same left/right choices until the key is found");
    int del[3] = {101, 302, 203};
    const char* why[3] = {"a LEAF: just remove it", "ONE child: the child takes its place", "TWO children: copy the inorder successor (smallest key on the right) here, then delete that successor"};
    int io[40], ik, pre[40], pk, post[40], qk, lvl[40], lk;
    t.inorder(io, ik); t.preorder(pre, pk); t.postorder(post, qk); t.levelOrder(lvl, lk);
    int ioA[40], preA[40], postA[40], lvlA[40];
    for (int i = 0; i < ik; i++) ioA[i] = io[i];
    for (int i = 0; i < pk; i++) preA[i] = pre[i];
    for (int i = 0; i < qk; i++) postA[i] = post[i];
    for (int i = 0; i < lk; i++) lvlA[i] = lvl[i];
    for (int i = 0; i < 3; i++) {
        np = t.pathTo(del[i], path);
        snprintf(text, sizeof text, "Delete %d: first find it", del[i]);
        jframe(f, first, t, path, np, text);
        t.remove(del[i], c);
        snprintf(text, sizeof text, "Deleted %d, it was %s", del[i], why[i]);
        jframe(f, first, t, path, 0, text);
    }
    fputs("],\"traversals\":{\"inorder\":", f); jints(f, ioA, ik);
    fputs(",\"preorder\":", f); jints(f, preA, pk);
    fputs(",\"postorder\":", f); jints(f, postA, qk);
    fputs(",\"level\":", f); jints(f, lvlA, lk);
    fputs("},\"hierarchy\":[", f);
    Hierarchy h; loadSampleHierarchy(h);
    char lines[64][64]; int n = h.list(lines, 64);
    for (int i = 0; i < n; i++) { if (i) fputc(',', f); jstr(f, lines[i]); }
    fputs("]}", f);
}

inline void exportMap(FILE* f) {
    using namespace m5;
    build(false);
    int from = 0, to = 6;
    Trace tb(300), td(300), tg(300), tp(300), tk(300);
    PathResult b = bfs(from, to, tb), d = dijkstra(from, to, td);
    DfsResult g = dfs(from, tg);
    MstResult p = prim(tp), k = kruskal(tk);
    fputs("\"map\":{\"buildings\":[", f);
    for (int i = 0; i < N; i++) { fprintf(f, "%s{\"id\":%d,\"name\":", i ? "," : "", i); jstr(f, NAME[i]); fprintf(f, ",\"x\":%d,\"y\":%d}", POS[i][0], POS[i][1]); }
    fputs("],\"edges\":[", f);
    for (int i = 0; i < activeCount; i++) fprintf(f, "%s{\"a\":%d,\"b\":%d,\"w\":%d}", i ? "," : "", active[i].a, active[i].b, active[i].w);
    fprintf(f, "],\"totalWalkways\":%d,\"from\":%d,\"to\":%d", totalWalkways(), from, to);
    const PathResult* pr[2] = {&b, &d}; const Trace* pt[2] = {&tb, &td}; const char* pn[2] = {"bfs", "dijkstra"};
    for (int i = 0; i < 2; i++) {
        fprintf(f, ",\"%s\":{\"found\":%s,\"hops\":%d,\"dist\":%d,\"path\":", pn[i], pr[i]->found ? "true" : "false", pr[i]->hops, pr[i]->dist);
        jints(f, pr[i]->path, pr[i]->found ? pr[i]->len : 0);
        fputs(",\"counters\":", f); jcounters(f, pr[i]->c); fputs(",\"trace\":", f); jtrace(f, *pt[i]); fputc('}', f);
    }
    int unreachable[N], nu = 0;
    for (int i = 0; i < N; i++) if (!g.reached[i]) unreachable[nu++] = i;
    fprintf(f, ",\"dfs\":{\"start\":%d,\"reached\":%d,\"order\":", g.start, g.count); jints(f, g.order, g.count);
    fputs(",\"unreachable\":", f); jints(f, unreachable, nu);
    fputs(",\"counters\":", f); jcounters(f, g.c); fputs(",\"trace\":", f); jtrace(f, tg); fputc('}', f);
    const MstResult* mr[2] = {&p, &k}; const Trace* mt[2] = {&tp, &tk}; const char* mn[2] = {"prim", "kruskal"};
    for (int i = 0; i < 2; i++) {
        fprintf(f, ",\"%s\":{\"total\":%d,\"count\":%d,\"connected\":%s,\"edges\":[", mn[i], mr[i]->total, mr[i]->count, mr[i]->connected ? "true" : "false");
        for (int j = 0; j < mr[i]->count; j++) fprintf(f, "%s{\"a\":%d,\"b\":%d,\"w\":%d}", j ? "," : "", mr[i]->ea[j], mr[i]->eb[j], mr[i]->ew[j]);
        fputs("],\"counters\":", f); jcounters(f, mr[i]->c); fputs(",\"trace\":", f); jtrace(f, *mt[i]); fputc('}', f);
    }
    fputc('}', f);
}

inline void exportHuffman(FILE* f) {
    Huffman h; Trace t(400);
    HuffStats s = huffmanStats(h, NOTICE_TEXT, &t);
    long bits = 0;
    char* enc = h.encode(NOTICE_TEXT, bits);
    char* dec = h.decode(enc);
    char preview[161]; int pl = (int)(bits < 160 ? bits : 160);
    for (int i = 0; i < pl; i++) preview[i] = enc[i];
    preview[pl] = 0;
    fputs("\"huffman\":{\"text\":", f); jstr(f, NOTICE_TEXT);
    fprintf(f, ",\"stats\":{\"chars\":%ld,\"distinct\":%ld,\"origBits\":%ld,\"compBits\":%ld,\"ratio\":%.4f,\"savedPct\":%.2f,\"ok\":%s}",
            s.chars, s.distinct, s.origBits, s.compBits, s.ratio, s.savedPct, s.ok ? "true" : "false");
    fputs(",\"bitsPreview\":", f); jstr(f, preview);
    char dpre[61]; int dl = 0; while (dec[dl] && dl < 60) { dpre[dl] = dec[dl]; dl++; } dpre[dl] = 0;
    fputs(",\"decodedPreview\":", f); jstr(f, dpre);
    fprintf(f, ",\"root\":%d,\"nodes\":[", h.getRoot() ? h.getRoot()->id : -1);
    for (int i = 0; i < h.nodeTotal(); i++) {
        const HuffNode* p = h.nodeAt(i);
        char nm[8]; if (p->ch >= 0) charName(p->ch, nm, sizeof nm); else nm[0] = 0;
        fprintf(f, "%s{\"id\":%d,\"ch\":%d,\"name\":", i ? "," : "", p->id, p->ch); jstr(f, nm);
        fprintf(f, ",\"freq\":%ld,\"l\":%d,\"r\":%d,\"step\":%d}", p->freq, p->l ? p->l->id : -1, p->r ? p->r->id : -1, p->step);
    }
    fputs("],\"codes\":[", f);
    bool first = true;
    for (int ch = 0; ch < 256; ch++) {
        if (!h.freqOf(ch)) continue;
        char nm[8]; charName(ch, nm, sizeof nm);
        fprintf(f, "%s{\"name\":", first ? "" : ","); jstr(f, nm);
        fprintf(f, ",\"freq\":%ld,\"code\":\"%s\"}", h.freqOf(ch), h.codeOf(ch));
        first = false;
    }
    fputs("],\"trace\":", f); jtrace(f, t); fputc('}', f);
    delete[] enc; delete[] dec;
}

inline void exportEvaluation(FILE* f, int* passed, int* total) {
    RecordList l; loadSampleStudents(l);
    Table* tb[8]; for (int i = 0; i < 8; i++) tb[i] = new Table;
    buildStorageTable(*tb[0], l);
    buildSortTables(*tb[1], *tb[2]);
    buildSearchTable(*tb[3], l);
    buildHashTable(*tb[4], l);
    buildGraphTable(*tb[5], 0, 6);
    buildCompressionTable(*tb[6], NOTICE_TEXT);
    tb[7]->init("Correctness tests: input, expected output, actual output", 6, "Area", "Operation", "Input", "Expected", "Actual", "Result");
    TestLog L{tb[7], 0, 0};
    runTests(L);
    *passed = L.passed; *total = L.total;
    fputs("\"evaluation\":{\"tables\":[", f);
    for (int i = 0; i < 7; i++) { if (i) fputc(',', f); jtable(f, *tb[i]); }
    fprintf(f, "]},\"tests\":{\"passed\":%d,\"total\":%d,\"table\":", L.passed, L.total);
    jtable(f, *tb[7]); fputc('}', f);
    for (int i = 0; i < 8; i++) delete tb[i];
}

inline bool exportAll(const char* file, int* passed, int* total) {
    FILE* f = fopen(file, "w");
    if (!f) return false;
    RecordList l; loadSampleStudents(l);
    fputc('{', f);
    exportRecords(f, l); fputc(',', f);
    exportSorting(f); fputc(',', f);
    exportDesk(f); fputc(',', f);
    exportLookup(f); fputc(',', f);
    exportCatalog(f); fputc(',', f);
    exportMap(f); fputc(',', f);
    exportHuffman(f); fputc(',', f);
    exportEvaluation(f, passed, total);
    fputs("}\n", f);
    fclose(f);
    return true;
}
