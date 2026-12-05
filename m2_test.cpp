// m2_test.cpp - unit + edge-case tests for Module M2
// Build: g++ -std=c++17 -Wall -Wextra m2_test.cpp module_m2.cpp -o m2_test && ./m2_test
#include <cmath>
#include <cstdlib>
#include <iostream>

#include "module_m2.h"

// Own check macro: works even if compiled with -DNDEBUG (assert would vanish).
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "FAIL line " << __LINE__ << ": " #cond "\n";            \
            std::exit(1);                                                        \
        }                                                                        \
    } while (0)

// WHY epsilon: doubles like 3.60 carry binary rounding error.
static bool approxEqual(float a, float b) { return std::fabs(a - b) < 1e-4f; }

static ServiceRequest makeReq(int id) {
    ServiceRequest r;
    r.requestId = id;
    r.studentId = id;
    r.studentName = "S" + std::to_string(id);
    return r;
}

static StudentRecordSnapshot makeSnap(int n) {
    StudentRecordSnapshot s;
    s.studentId = n;
    s.name = "N" + std::to_string(n);
    s.cgpa = n / 10.0f;
    return s;
}

static void testManagerBasics() {
    ModuleM2Manager m2;
    StudentRecordSnapshot snap;
    ServiceRequest req;

    // empty-state safety
    CHECK(!m2.hasRecord());
    CHECK(!m2.undoEdit(snap));
    CHECK(!m2.redoEdit(snap));
    CHECK(!m2.applyRecordEdit("X", 1.0, "n"));
    CHECK(!m2.viewNextRequest(req));
    CHECK(!m2.serveNextRequest(req));
    CHECK(m2.pendingRequestCount() == 0);

    // undo/redo + branch invalidation
    m2.loadInitialRecord(101, "Amina Tariq", 3.45);
    CHECK(m2.applyRecordEdit("Amina Tariq", 3.60, "Spring grade update"));
    CHECK(m2.applyRecordEdit("Amina K. Tariq", 3.60, "Name correction"));
    CHECK(m2.undoEdit(snap));
    CHECK(snap.name == "Amina Tariq" && approxEqual(snap.cgpa, 3.60));
    CHECK(m2.applyRecordEdit("Amina Tariq", 3.72, "Dean list revision"));
    CHECK(!m2.redoEdit(snap));  // redo cleared by new edit
    CHECK(m2.redoCount() == 0);
    CHECK(m2.undoEdit(snap));
    CHECK(snap.name == "Amina Tariq" && approxEqual(snap.cgpa, 3.60));
    CHECK(m2.redoEdit(snap));
    CHECK(snap.name == "Amina Tariq" && approxEqual(snap.cgpa, 3.72));

    // undo all the way back to initial record
    CHECK(m2.undoCount() == 2);  // history: initial + one edit
    CHECK(m2.undoEdit(snap));
    CHECK(m2.undoEdit(snap));
    CHECK(approxEqual(snap.cgpa, 3.45));
    CHECK(!m2.undoEdit(snap));
    CHECK(m2.undoCount() == 0);

    // loading new record resets history
    m2.loadInitialRecord(202, "Bilal", 2.9);
    CHECK(m2.undoCount() == 0 && m2.redoCount() == 0);
}

static void testStackResizeAndOrder() {
    RecordEditStack st(2);
    StudentRecordSnapshot out;
    CHECK(st.isEmpty() && st.size() == 0);
    CHECK(!st.pop(out));
    CHECK(!st.peek(out));

    for (int i = 1; i <= 20; ++i) st.push(makeSnap(i));  // forces 2->4->8->16->32
    CHECK(st.size() == 20);
    CHECK(st.getCapacity() == 32);
    CHECK(st.peek(out) && out.studentId == 20);
    CHECK(st.size() == 20);  // peek did not remove

    for (int i = 20; i >= 1; --i) {  // strict LIFO
        CHECK(st.pop(out));
        CHECK(out.studentId == i);
    }
    CHECK(st.isEmpty());

    // clear keeps buffer, resets logical size
    st.push(makeSnap(1));
    st.push(makeSnap(2));
    int capBefore = st.getCapacity();
    st.clear();
    CHECK(st.isEmpty() && st.getCapacity() == capBefore);
}

static void testQueueWrapAroundResize() {
    ServiceDeskQueue q(8);
    ServiceRequest out;

    // Move front forward, then wrap rear around the end of the array.
    for (int i = 1; i <= 8; ++i) q.enqueue(makeReq(i));
    for (int i = 1; i <= 5; ++i) {
        CHECK(q.dequeue(out));
        CHECK(out.requestId == i);
    }
    for (int i = 9; i <= 13; ++i) q.enqueue(makeReq(i));  // wraps; now full (8 items)
    CHECK(q.size() == 8);
    CHECK(q.getCapacity() == 8);

    q.enqueue(makeReq(14));  // full + wrapped (front != 0) -> resize must unwrap
    CHECK(q.getCapacity() == 16);
    CHECK(q.size() == 9);

    for (int i = 6; i <= 14; ++i) {  // FIFO order 6..14, nothing lost
        CHECK(q.peek(out) && out.requestId == i);
        CHECK(q.dequeue(out));
        CHECK(out.requestId == i);
    }
    CHECK(q.isEmpty());
    CHECK(!q.dequeue(out));
    CHECK(!q.peek(out));

    // reuse after becoming empty
    q.enqueue(makeReq(99));
    CHECK(q.dequeue(out) && out.requestId == 99);
}

static void testQueueManagerFifo() {
    ModuleM2Manager m2;
    ServiceRequest req;
    for (int i = 1; i <= 12; ++i) {  // 8 -> 16 resize
        int id = m2.submitServiceRequest(200 + i, "Student " + std::to_string(i),
                                         "Transcript", "Request " + std::to_string(i));
        CHECK(id == 1000 + i);
    }
    CHECK(m2.pendingRequestCount() == 12);
    CHECK(m2.viewNextRequest(req) && req.requestId == 1001);
    CHECK(m2.pendingRequestCount() == 12);
    for (int i = 1; i <= 12; ++i) {
        CHECK(m2.serveNextRequest(req));
        CHECK(req.requestId == 1000 + i);
    }
    CHECK(!m2.serveNextRequest(req));
}

static void testDeepCopy() {
    // Stack: copy ctor
    RecordEditStack a(4);
    a.push(makeSnap(1));
    a.push(makeSnap(2));
    RecordEditStack b(a);
    a.clear();
    a.push(makeSnap(99));
    StudentRecordSnapshot out;
    CHECK(b.size() == 2);
    CHECK(b.pop(out) && out.studentId == 2);
    CHECK(b.pop(out) && out.studentId == 1);

    // Stack: copy assignment + self-assignment
    RecordEditStack c(2);
    c = a;
    c = c;  // must not crash or corrupt
    CHECK(c.size() == 1);
    CHECK(c.pop(out) && out.studentId == 99);

    // Queue: copy ctor independent of original
    ServiceDeskQueue q1(4);
    q1.enqueue(makeReq(1));
    q1.enqueue(makeReq(2));
    ServiceDeskQueue q2(q1);
    ServiceRequest r;
    CHECK(q1.dequeue(r) && r.requestId == 1);
    CHECK(q2.size() == 2);
    CHECK(q2.dequeue(r) && r.requestId == 1);

    // Queue: copy assignment + self-assignment
    ServiceDeskQueue q3(2);
    q3 = q2;
    q3 = q3;
    CHECK(q3.size() == 1);
    CHECK(q3.dequeue(r) && r.requestId == 2);
}

static void testCounters() {
    ModuleM2Manager m2;
    StudentRecordSnapshot snap;
    ServiceRequest req;
    m2.loadInitialRecord(1, "A", 3.0);
    m2.applyRecordEdit("A", 3.1, "e1");       // push 1
    m2.undoEdit(snap);                         // pop 1, push 1
    m2.submitServiceRequest(1, "A", "ID", "d");  // enqueue 1
    m2.viewNextRequest(req);                   // peek 1
    m2.serveNextRequest(req);                  // dequeue 1
    M2Counter c = m2.getCounters();
    CHECK(c.pushes == 2);
    CHECK(c.pops == 1);
    CHECK(c.peeks == 1);
    CHECK(c.enqueues == 1);
    CHECK(c.dequeues == 1);
}

int main() {
    testManagerBasics();
    testStackResizeAndOrder();
    testQueueWrapAroundResize();
    testQueueManagerFifo();
    testDeepCopy();
    testCounters();
    std::cout << "All M2 unit & edge-case tests passed successfully.\n";
    return 0;
}
