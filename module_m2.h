// module_m2.h - declarations for Module M2 (Undo/Redo stack + Service Desk queue)
// No STL containers inside the data structures (project rule).
#ifndef MODULE_M2_H
#define MODULE_M2_H

#include <string>

// Operation counters. Pass &counter to the ADTs; nullptr = no counting.
struct M2Counter {
    long long pushes = 0;
    long long pops = 0;
    long long peeks = 0;
    long long enqueues = 0;
    long long dequeues = 0;
    long long resizes = 0;
};

// Full snapshot of a student record (fields match M1 StudentData).
struct StudentRecordSnapshot {
    int studentId = 0;
    std::string name;
    float cgpa = 0.0f;
    std::string actionNote;
};

// One ticket in the service desk queue.
struct ServiceRequest {
    int requestId = 0;
    int studentId = 0;
    std::string studentName;
    std::string category;
    std::string description;
};

// ADT 1: dynamic array stack (Undo / Redo history)
class RecordEditStack {
private:
    StudentRecordSnapshot* data;
    int capacity;
    int topIndex;  // -1 = empty
    M2Counter* counter;

    void resize(int newCapacity);

public:
    explicit RecordEditStack(int initialCapacity = 8, M2Counter* sharedCounter = nullptr);
    RecordEditStack(const RecordEditStack& other);
    RecordEditStack& operator=(const RecordEditStack& other);
    ~RecordEditStack();

    bool isEmpty() const;
    int size() const;
    int getCapacity() const;
    void clear();
    void push(const StudentRecordSnapshot& snapshot);
    bool pop(StudentRecordSnapshot& outSnapshot);
    bool peek(StudentRecordSnapshot& outSnapshot) const;
};

// ADT 2: circular dynamic array queue (strict FIFO)
class ServiceDeskQueue {
private:
    ServiceRequest* data;
    int capacity;
    int frontIndex;
    int rearIndex;
    int currentSize;
    M2Counter* counter;

    void resize(int newCapacity);

public:
    explicit ServiceDeskQueue(int initialCapacity = 8, M2Counter* sharedCounter = nullptr);
    ServiceDeskQueue(const ServiceDeskQueue& other);
    ServiceDeskQueue& operator=(const ServiceDeskQueue& other);
    ~ServiceDeskQueue();

    bool isEmpty() const;
    int size() const;
    int getCapacity() const;
    void enqueue(const ServiceRequest& req);
    bool dequeue(ServiceRequest& outReq);
    bool peek(ServiceRequest& outReq) const;
};

// Controller: record edit history + service desk
class ModuleM2Manager {
private:
    StudentRecordSnapshot currentRecord;
    bool hasActiveRecord;
    M2Counter counter;  // must be declared BEFORE the members that point to it
    RecordEditStack undoStack;
    RecordEditStack redoStack;
    ServiceDeskQueue requestQueue;
    int nextRequestId;

public:
    ModuleM2Manager();
    ModuleM2Manager(const ModuleM2Manager&) = delete;             // members hold &counter
    ModuleM2Manager& operator=(const ModuleM2Manager&) = delete;

    void loadInitialRecord(int studentId, const std::string& name, float cgpa);
    bool hasRecord() const;
    StudentRecordSnapshot getCurrentRecord() const;

    bool applyRecordEdit(const std::string& newName, float newCgpa, const std::string& note);
    bool undoEdit(StudentRecordSnapshot& restoredState);
    bool redoEdit(StudentRecordSnapshot& reappliedState);

    int submitServiceRequest(int studentId, const std::string& studentName,
                             const std::string& category, const std::string& description);
    bool viewNextRequest(ServiceRequest& nextReq) const;
    bool serveNextRequest(ServiceRequest& servedReq);

    int pendingRequestCount() const;
    int undoCount() const;
    int redoCount() const;
    M2Counter getCounters() const;

    void runMenu();  // interactive console menu (defined in module_m2.cpp)
};

#endif  // MODULE_M2_H
