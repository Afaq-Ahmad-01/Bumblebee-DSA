// =============================================================================
//  m6_huffman.h - Module M6: Notice Compression (Huffman coding)
//
//  Idea: frequent characters get SHORT bit codes, rare ones get LONG codes.
//    1. count how often each character appears                      O(n)
//    2. put one leaf per character in a min-heap ordered by count   O(k log k)
//    3. repeatedly take the two smallest, join them under a new node  O(k log k)
//       (k = number of different characters)
//    4. walk the finished tree: left edge = 0, right edge = 1        O(k)
//    5. encode: replace each character by its code                   O(n)
//    6. decode: walk the tree bit by bit, output a char at each leaf O(bits)
//
//  ADT MinHeap (array based): insert O(log k), extractMin O(log k), size O(1).
//  Ties are broken by an "order" number so the same text always gives the same tree.
//
//  Honest note: the compressed size reported excludes the code table you would have
//  to store with the data (or rebuild from the frequencies) to decode it later.
// =============================================================================
#pragma once
#include "common.h"

struct HuffNode { int id; int ch; long freq; int order; int step; HuffNode *l, *r; };   // ch = -1 for inner nodes

class MinHeap {
    HuffNode** a; int n;
    static bool less(const HuffNode* x, const HuffNode* y) { return x->freq < y->freq || (x->freq == y->freq && x->order < y->order); }
public:
    explicit MinHeap(int cap) : a(new HuffNode*[cap]), n(0) {}
    ~MinHeap() { delete[] a; }
    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;
    int size() const { return n; }
    void insert(HuffNode* x) {
        int i = n++;
        a[i] = x;
        while (i > 0 && less(a[i], a[(i - 1) / 2])) { HuffNode* t = a[i]; a[i] = a[(i - 1) / 2]; a[(i - 1) / 2] = t; i = (i - 1) / 2; }   // sift up
    }
    HuffNode* extractMin() {
        HuffNode* top = a[0];
        a[0] = a[--n];
        int i = 0;
        for (;;) {                                                                                  // sift down
            int l = 2 * i + 1, r = l + 1, m = i;
            if (l < n && less(a[l], a[m])) m = l;
            if (r < n && less(a[r], a[m])) m = r;
            if (m == i) break;
            HuffNode* t = a[i]; a[i] = a[m]; a[m] = t; i = m;
        }
        return top;
    }
};

inline void charName(int ch, char* out, int cap) {
    if (ch == ' ') snprintf(out, cap, "SP");
    else if (ch == '\n') snprintf(out, cap, "NL");
    else if (ch == '\t') snprintf(out, cap, "TAB");
    else if (ch >= 33 && ch < 127) snprintf(out, cap, "%c", ch);
    else snprintf(out, cap, "#%d", ch);
}

class Huffman {
    HuffNode* nodes[600]; int nodeCount;     // every node ever made, in creation order (id = index)
    HuffNode* root;
    char* code[256]; long freq[256];
    int distinct; long textLen;

    HuffNode* make(int ch, long f, int order, int step) {
        HuffNode* x = new HuffNode{nodeCount, ch, f, order, step, nullptr, nullptr};
        nodes[nodeCount++] = x;
        return x;
    }
    void assign(const HuffNode* p, char* buf, int depth) {
        if (!p) return;
        if (!p->l && !p->r) {                                  // leaf: remember its code
            if (depth == 0) { buf[0] = '0'; depth = 1; }       // only one different character: give it the code "0"
            buf[depth] = 0;
            code[p->ch] = new char[depth + 1];
            copyStr(code[p->ch], buf, depth + 1);
            return;
        }
        buf[depth] = '0'; assign(p->l, buf, depth + 1);
        buf[depth] = '1'; assign(p->r, buf, depth + 1);
    }
    void clearAll() {
        for (int i = 0; i < nodeCount; i++) delete nodes[i];
        for (int i = 0; i < 256; i++) { delete[] code[i]; code[i] = nullptr; freq[i] = 0; }
        nodeCount = 0; root = nullptr; distinct = 0; textLen = 0;
    }
public:
    Huffman() : nodeCount(0), root(nullptr), distinct(0), textLen(0) { for (int i = 0; i < 256; i++) { code[i] = nullptr; freq[i] = 0; } }
    ~Huffman() { clearAll(); }
    Huffman(const Huffman&) = delete;
    Huffman& operator=(const Huffman&) = delete;

    int nodeTotal() const { return nodeCount; }
    const HuffNode* nodeAt(int i) const { return nodes[i]; }
    const HuffNode* getRoot() const { return root; }
    const char* codeOf(int ch) const { return code[ch]; }
    long freqOf(int ch) const { return freq[ch]; }
    int distinctChars() const { return distinct; }

    void build(const char* text, Trace* t = nullptr) {
        clearAll();
        textLen = lenStr(text);
        for (int i = 0; i < textLen; i++) freq[(unsigned char)text[i]]++;          // step 1
        for (int ch = 0; ch < 256; ch++) if (freq[ch]) distinct++;
        if (distinct == 0) return;
        MinHeap heap(distinct + 1);
        for (int ch = 0; ch < 256; ch++) if (freq[ch]) heap.insert(make(ch, freq[ch], ch, 0));   // step 2
        int order = 256, step = 0;
        while (heap.size() > 1) {                                                   // step 3
            HuffNode* x = heap.extractMin();
            HuffNode* y = heap.extractMin();
            HuffNode* p = make(-1, x->freq + y->freq, order++, ++step);
            p->l = x; p->r = y;
            char a[8], b[8]; charName(x->ch, a, sizeof a); charName(y->ch, b, sizeof b);
            char la[24], lb[24];
            if (x->ch >= 0) snprintf(la, sizeof la, "'%s'(%ld)", a, x->freq); else snprintf(la, sizeof la, "node(%ld)", x->freq);
            if (y->ch >= 0) snprintf(lb, sizeof lb, "'%s'(%ld)", b, y->freq); else snprintf(lb, sizeof lb, "node(%ld)", y->freq);
            TR(t, "merge", p->id, x->id, y->id, "", "Merge %s and %s into a node of weight %ld", la, lb, p->freq);
            heap.insert(p);
        }
        root = heap.extractMin();
        char buf[300];
        assign(root, buf, 0);                                                       // step 4
    }
    long encodedBits(const char* text) const {
        long total = 0;
        for (int i = 0; text[i]; i++) { const char* c = code[(unsigned char)text[i]]; if (c) total += lenStr(c); }
        return total;
    }
    // returns a new[] string of '0'/'1' characters; caller must delete[] it
    char* encode(const char* text, long& bits) const {
        bits = encodedBits(text);
        char* out = new char[bits + 1];
        long k = 0;
        for (int i = 0; text[i]; i++) {
            const char* c = code[(unsigned char)text[i]];
            for (int j = 0; c && c[j]; j++) out[k++] = c[j];
        }
        out[k] = 0;
        return out;
    }
    // returns a new[] string; caller must delete[] it
    char* decode(const char* bits) const {
        long n = lenStr(bits);
        char* out = new char[n + 1];
        long k = 0;
        if (!root) { out[0] = 0; return out; }
        const HuffNode* p = root;
        for (long i = 0; i < n; i++) {
            if (!root->l && !root->r) { out[k++] = (char)root->ch; continue; }   // single-character text
            p = (bits[i] == '0') ? p->l : p->r;
            if (!p->l && !p->r) { out[k++] = (char)p->ch; p = root; }
        }
        out[k] = 0;
        return out;
    }
};

// A notice of well over 500 characters, as the project asks.
static const char* NOTICE_TEXT =
    "NOTICE: Mid-semester examinations will begin on Monday, 12 January, in the main examination hall and the science block. "
    "Students must carry their university ID cards and arrive thirty minutes before the paper. "
    "Mobile phones, smart watches and calculators with memory are not allowed inside the hall. "
    "Students with a clash in the schedule must submit a written application to the examination office by Friday, 9 January. "
    "Results will be displayed on the notice board and on the student portal two weeks after the last paper. "
    "For help, please contact the examination office between 9 AM and 4 PM on working days. "
    "Issued by the Controller of Examinations.";
