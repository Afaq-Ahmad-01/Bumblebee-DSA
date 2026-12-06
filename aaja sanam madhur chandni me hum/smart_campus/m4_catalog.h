// =============================================================================
//  m4_catalog.h - Module M4: Course Catalog (binary search tree + recursion)
//
//  ADT BST (keys are unique ints, each key carries a title)
//    insert(key,title)   recursive      O(h)    false if the key exists
//    search(key)         iterative      O(h)    node or nullptr
//    remove(key)         recursive      O(h)    false if the key is missing
//    inorder/preorder/postorder          O(n)   recursive, fill an array of keys
//    levelOrder                          O(n)   uses a queue (array of node pointers)
//    height(), size()                    O(n) / O(1)
//  h is the height of the tree: about log n when balanced, up to n when keys arrive sorted.
//
//  Delete has three cases:
//    1. leaf              just remove it
//    2. one child         the child takes its place
//    3. two children      copy the INORDER SUCCESSOR (smallest key in the right subtree)
//                         into this node, then delete that successor from the right subtree
//
//  Hierarchy: a general tree stored first-child / next-sibling, listed recursively
//  (department > program > course).
// =============================================================================
#pragma once
#include "common.h"

struct BNode { int key; char title[40]; BNode *l, *r; };

class BST {
    BNode* root; int n;

    static BNode* ins(BNode* p, int key, const char* title, bool& added, Counters& c) {
        if (!p) { BNode* x = new BNode; x->key = key; copyStr(x->title, title, sizeof x->title); x->l = x->r = nullptr; added = true; return x; }
        c.comparisons++;
        if (key < p->key) p->l = ins(p->l, key, title, added, c);
        else if (key > p->key) p->r = ins(p->r, key, title, added, c);
        return p;                                              // equal key: do nothing
    }
    static BNode* del(BNode* p, int key, bool& removed, Counters& c) {
        if (!p) return nullptr;
        c.comparisons++;
        if (key < p->key) p->l = del(p->l, key, removed, c);
        else if (key > p->key) p->r = del(p->r, key, removed, c);
        else {
            removed = true;
            if (!p->l) { BNode* r = p->r; delete p; return r; }            // case 1 and case 2 (right child only)
            if (!p->r) { BNode* l = p->l; delete p; return l; }            // case 2 (left child only)
            BNode* s = p->r; while (s->l) s = s->l;                        // case 3: inorder successor
            p->key = s->key; copyStr(p->title, s->title, sizeof p->title);
            bool dummy = false;
            p->r = del(p->r, s->key, dummy, c);
        }
        return p;
    }
    static void freeAll(BNode* p) { if (!p) return; freeAll(p->l); freeAll(p->r); delete p; }
    static void inRec(const BNode* p, int* o, int& k) { if (!p) return; inRec(p->l, o, k); o[k++] = p->key; inRec(p->r, o, k); }
    static void preRec(const BNode* p, int* o, int& k) { if (!p) return; o[k++] = p->key; preRec(p->l, o, k); preRec(p->r, o, k); }
    static void postRec(const BNode* p, int* o, int& k) { if (!p) return; postRec(p->l, o, k); postRec(p->r, o, k); o[k++] = p->key; }
    static int hgt(const BNode* p) { if (!p) return 0; int a = hgt(p->l), b = hgt(p->r); return 1 + (a > b ? a : b); }
public:
    BST() : root(nullptr), n(0) {}
    ~BST() { freeAll(root); }
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    const BNode* getRoot() const { return root; }
    int size() const { return n; }
    int height() const { return hgt(root); }
    bool insert(int key, const char* title, Counters& c) { bool added = false; root = ins(root, key, title, added, c); if (added) n++; return added; }
    bool remove(int key, Counters& c) { bool removed = false; root = del(root, key, removed, c); if (removed) n--; return removed; }
    const BNode* search(int key, Counters& c) const {
        const BNode* p = root;
        while (p) { c.comparisons++; if (key == p->key) return p; p = key < p->key ? p->l : p->r; }
        return nullptr;
    }
    // keys on the way from the root to `key` (stops at the key or where it would be), for the viewer
    int pathTo(int key, int* out) const {
        int k = 0; const BNode* p = root;
        while (p) { out[k++] = p->key; if (key == p->key) break; p = key < p->key ? p->l : p->r; }
        return k;
    }
    void inorder(int* out, int& k) const { k = 0; inRec(root, out, k); }
    void preorder(int* out, int& k) const { k = 0; preRec(root, out, k); }
    void postorder(int* out, int& k) const { k = 0; postRec(root, out, k); }
    void levelOrder(int* out, int& k) const {
        k = 0;
        if (!root) return;
        const BNode** q = new const BNode*[n + 1];             // queue = plain array of pointers
        int head = 0, tail = 0;
        q[tail++] = root;
        while (head < tail) {
            const BNode* p = q[head++];
            out[k++] = p->key;
            if (p->l) q[tail++] = p->l;
            if (p->r) q[tail++] = p->r;
        }
        delete[] q;
    }
};

// ------------------------------------------------------------ hierarchy (general tree)
struct HNode { char label[48]; HNode *child, *sibling; };

class Hierarchy {
    HNode* root; int count;
    static void freeAll(HNode* p) { if (!p) return; freeAll(p->child); freeAll(p->sibling); delete p; }
    static void listRec(const HNode* p, int depth, char lines[][64], int& k, int cap) {
        for (; p; p = p->sibling) {                            // walk the siblings, recurse into the children
            if (k < cap) {
                int ind = depth * 2;
                for (int i = 0; i < ind && i < 20; i++) lines[k][i] = ' ';
                snprintf(lines[k] + (ind < 20 ? ind : 20), 64 - (ind < 20 ? ind : 20), "%s", p->label);
                k++;
            }
            listRec(p->child, depth + 1, lines, k, cap);
        }
    }
public:
    Hierarchy() : root(nullptr), count(0) {}
    ~Hierarchy() { freeAll(root); }
    Hierarchy(const Hierarchy&) = delete;
    Hierarchy& operator=(const Hierarchy&) = delete;
    HNode* addChild(HNode* parent, const char* label) {
        HNode* x = new HNode; copyStr(x->label, label, sizeof x->label); x->child = x->sibling = nullptr;
        count++;
        if (!parent) { root = x; return x; }
        if (!parent->child) parent->child = x;
        else { HNode* p = parent->child; while (p->sibling) p = p->sibling; p->sibling = x; }
        return x;
    }
    int size() const { return count; }
    int list(char lines[][64], int cap) const { int k = 0; listRec(root, 0, lines, k, cap); return k; }
};

inline void loadSampleCourses(BST& t) {
    static const int codes[12] = {201, 102, 301, 101, 203, 302, 401, 202, 303, 205, 305, 402};
    static const char* titles[12] = {"Data Structures", "Calculus", "Algorithms", "Programming Fundamentals",
        "Object Oriented Programming", "Operating Systems", "Machine Learning", "Discrete Mathematics",
        "Databases", "Digital Logic", "Software Engineering", "Computer Networks"};
    Counters c; zero(c);
    for (int i = 0; i < 12; i++) t.insert(codes[i], titles[i], c);
}
inline void loadSampleHierarchy(Hierarchy& h) {
    HNode* u = h.addChild(nullptr, "University");
    HNode* cs = h.addChild(u, "Dept of Computer Science");
    HNode* bscs = h.addChild(cs, "BS Computer Science");
    h.addChild(bscs, "Programming Fundamentals"); h.addChild(bscs, "Data Structures"); h.addChild(bscs, "Algorithms");
    HNode* bsse = h.addChild(cs, "BS Software Engineering");
    h.addChild(bsse, "Software Engineering"); h.addChild(bsse, "Databases");
    HNode* ee = h.addChild(u, "Dept of Electrical Engineering");
    HNode* bsee = h.addChild(ee, "BS Electrical Engineering");
    h.addChild(bsee, "Digital Logic"); h.addChild(bsee, "Circuit Analysis");
    HNode* ma = h.addChild(u, "Dept of Mathematics");
    HNode* bsm = h.addChild(ma, "BS Mathematics");
    h.addChild(bsm, "Calculus"); h.addChild(bsm, "Discrete Mathematics");
}
