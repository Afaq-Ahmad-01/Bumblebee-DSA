// =============================================================================
//  m2_desk.h - Module M2: Undo/Redo (two stacks) and the Service Desk (queue)
//
//  ADT CmdStack (array based, LIFO)
//    push(c)   store a command            O(1)   false when full
//    pop(c)    remove the newest          O(1)   false when empty
//    peek(c)   look at the newest         O(1)   false when empty
//    isEmpty(), size(), clear()           O(1)
//
//  ADT RequestQueue (circular array, FIFO)
//    enqueue(r)  add at the back          O(1)   false when full
//    dequeue(r)  remove from the front    O(1)   false when empty
//    peek(r)     look at the front        O(1)   false when empty
//    isEmpty(), isFull(), size()          O(1)
//    "Circular" means the front index wraps round to 0, so nothing is ever shifted.
//
//  History = undo stack + redo stack acting on a RecordList.
//    Every edit pushes a command on UNDO and clears REDO.
//    undo pops UNDO, applies the inverse, pushes the command on REDO.
//    redo pops REDO, applies it again, pushes it back on UNDO.
// =============================================================================
#pragma once
#include "common.h"
#include "m1_records.h"

enum CmdType { CMD_INSERT = 1, CMD_DELETE = 2, CMD_EDIT = 3 };
struct Cmd { int type; Student before, after; };

inline void describeCmd(const Cmd& c, char* out, int cap) {
    if (c.type == CMD_INSERT) snprintf(out, cap, "insert %d", c.after.id);
    else if (c.type == CMD_DELETE) snprintf(out, cap, "delete %d", c.before.id);
    else snprintf(out, cap, "edit %d", c.after.id);
}

class CmdStack {
    Cmd* a; int top, cap; Trace* tr; int sid;
public:
    explicit CmdStack(int capacity = 100, Trace* t = nullptr, int stackId = 0)
        : a(new Cmd[capacity]), top(0), cap(capacity), tr(t), sid(stackId) {}
    ~CmdStack() { delete[] a; }
    CmdStack(const CmdStack&) = delete;
    CmdStack& operator=(const CmdStack&) = delete;
    bool push(const Cmd& c) {
        if (top == cap) return false;
        a[top++] = c;
        char lb[28]; describeCmd(c, lb, sizeof lb);
        TR(tr, "push", sid, top, 0, lb, "%s stack: push \"%s\" (size %d)", sid == 0 ? "Undo" : "Redo", lb, top);
        return true;
    }
    bool pop(Cmd& out) {
        if (top == 0) return false;
        out = a[--top];
        char lb[28]; describeCmd(out, lb, sizeof lb);
        TR(tr, "pop", sid, top, 0, lb, "%s stack: pop \"%s\" (size %d)", sid == 0 ? "Undo" : "Redo", lb, top);
        return true;
    }
    bool peek(Cmd& out) const { if (top == 0) return false; out = a[top - 1]; return true; }
    bool isEmpty() const { return top == 0; }
    int size() const { return top; }
    void clear() {
        if (top > 0) TR(tr, "clear", sid, 0, 0, "", "%s stack cleared (%d commands dropped)", sid == 0 ? "Undo" : "Redo", top);
        top = 0;
    }
};

struct Request { int id; char text[48]; };

class RequestQueue {
    Request* a; int head, count, cap; Trace* tr;
public:
    explicit RequestQueue(int capacity = 50, Trace* t = nullptr)
        : a(new Request[capacity]), head(0), count(0), cap(capacity), tr(t) {}
    ~RequestQueue() { delete[] a; }
    RequestQueue(const RequestQueue&) = delete;
    RequestQueue& operator=(const RequestQueue&) = delete;
    bool enqueue(const Request& r) {
        if (count == cap) return false;
        a[(head + count) % cap] = r; count++;               // the % makes the array circular
        char lb[28]; snprintf(lb, sizeof lb, "#%d", r.id);
        TR(tr, "enq", 2, count, 0, lb, "Queue: request #%d joins the back (%d waiting)", r.id, count);
        return true;
    }
    bool dequeue(Request& out) {
        if (count == 0) return false;
        out = a[head]; head = (head + 1) % cap; count--;
        char lb[28]; snprintf(lb, sizeof lb, "#%d", out.id);
        TR(tr, "deq", 2, count, 0, lb, "Queue: request #%d served from the front (%d waiting)", out.id, count);
        return true;
    }
    bool peek(Request& out) const {
        if (count == 0) return false;
        out = a[head];
        char lb[28]; snprintf(lb, sizeof lb, "#%d", out.id);
        TR(tr, "peek", 2, count, 0, lb, "Queue: next to serve is request #%d", out.id);
        return true;
    }
    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == cap; }
    int size() const { return count; }
    // read-only access to the i-th waiting request (0 = front), for display
    const Request& at(int i) const { return a[(head + i) % cap]; }
};

class History {
    RecordList& list; CmdStack undoStack, redoStack;
public:
    explicit History(RecordList& l, Trace* t = nullptr) : list(l), undoStack(100, t, 0), redoStack(100, t, 1) {}
    int undoSize() const { return undoStack.size(); }
    int redoSize() const { return redoStack.size(); }

    bool doInsert(const Student& s) {
        Counters c; zero(c);
        if (list.find(s.id, c)) return false;               // IDs must stay unique
        list.append(s);
        Cmd cmd{CMD_INSERT, Student{}, s};
        undoStack.push(cmd); redoStack.clear();
        return true;
    }
    bool doDelete(int id) {
        Counters c; zero(c);
        Student old;
        if (!list.removeById(id, &old, c)) return false;
        Cmd cmd{CMD_DELETE, old, Student{}};
        undoStack.push(cmd); redoStack.clear();
        return true;
    }
    bool doEdit(int id, double cgpa) {
        Counters c; zero(c);
        double old;
        if (!list.updateCgpa(id, cgpa, &old, c)) return false;
        Student before{}, after{};
        SNode* p = list.find(id, c);
        after = p->s; before = p->s; before.cgpa = old;
        Cmd cmd{CMD_EDIT, before, after};
        undoStack.push(cmd); redoStack.clear();
        return true;
    }
    bool undo(char* msg, int cap) {
        Cmd c; Counters k; zero(k);
        if (!undoStack.pop(c)) { snprintf(msg, cap, "Nothing to undo."); return false; }
        if (c.type == CMD_INSERT) { list.removeById(c.after.id, nullptr, k); snprintf(msg, cap, "Undid insert of %d.", c.after.id); }
        else if (c.type == CMD_DELETE) { list.append(c.before); snprintf(msg, cap, "Undid delete of %d (restored at the end).", c.before.id); }
        else { list.updateCgpa(c.before.id, c.before.cgpa, nullptr, k); snprintf(msg, cap, "Undid edit of %d (CGPA back to %.2f).", c.before.id, c.before.cgpa); }
        redoStack.push(c);
        return true;
    }
    bool redo(char* msg, int cap) {
        Cmd c; Counters k; zero(k);
        if (!redoStack.pop(c)) { snprintf(msg, cap, "Nothing to redo."); return false; }
        if (c.type == CMD_INSERT) { list.append(c.after); snprintf(msg, cap, "Redid insert of %d.", c.after.id); }
        else if (c.type == CMD_DELETE) { list.removeById(c.before.id, nullptr, k); snprintf(msg, cap, "Redid delete of %d.", c.before.id); }
        else { list.updateCgpa(c.after.id, c.after.cgpa, nullptr, k); snprintf(msg, cap, "Redid edit of %d (CGPA %.2f).", c.after.id, c.after.cgpa); }
        undoStack.push(c);
        return true;
    }
};
