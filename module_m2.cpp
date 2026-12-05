// module_m2.cpp - implementations for Module M2
#include "module_m2.h"

#include <iostream>
#include <limits>

// ============================================================================
// RecordEditStack
// WHY array stack: contiguous memory, no heap node per push/pop.
// WHY 2x growth: amortized O(1) push.
// ============================================================================

void RecordEditStack::resize(int newCapacity) {
    StudentRecordSnapshot* nextData = new StudentRecordSnapshot[newCapacity];
    for (int i = 0; i <= topIndex; ++i) {
        nextData[i] = data[i];
    }
    delete[] data;
    data = nextData;
    capacity = newCapacity;
    if (counter) counter->resizes++;
}

RecordEditStack::RecordEditStack(int initialCapacity, M2Counter* sharedCounter)
    : data(nullptr),
      capacity(initialCapacity > 0 ? initialCapacity : 8),
      topIndex(-1),
      counter(sharedCounter) {
    data = new StudentRecordSnapshot[capacity];
}

// Rule of Three: class owns a raw pointer, so deep copy is required.
RecordEditStack::RecordEditStack(const RecordEditStack& other)
    : data(new StudentRecordSnapshot[other.capacity]),
      capacity(other.capacity),
      topIndex(other.topIndex),
      counter(other.counter) {
    for (int i = 0; i <= topIndex; ++i) {
        data[i] = other.data[i];
    }
}

RecordEditStack& RecordEditStack::operator=(const RecordEditStack& other) {
    if (this != &other) {
        StudentRecordSnapshot* nextData = new StudentRecordSnapshot[other.capacity];
        for (int i = 0; i <= other.topIndex; ++i) {
            nextData[i] = other.data[i];
        }
        delete[] data;
        data = nextData;
        capacity = other.capacity;
        topIndex = other.topIndex;
        counter = other.counter;
    }
    return *this;
}

RecordEditStack::~RecordEditStack() { delete[] data; }

bool RecordEditStack::isEmpty() const { return topIndex < 0; }  // O(1)
int RecordEditStack::size() const { return topIndex + 1; }      // O(1)
int RecordEditStack::getCapacity() const { return capacity; }   // O(1)

// Logical reset, keeps buffer for reuse. O(1).
void RecordEditStack::clear() { topIndex = -1; }

// O(1) amortized; O(n) only on resize.
void RecordEditStack::push(const StudentRecordSnapshot& snapshot) {
    if (topIndex + 1 >= capacity) {
        resize(capacity * 2);
    }
    data[++topIndex] = snapshot;
    if (counter) counter->pushes++;
}

// O(1). false when empty (routine in a menu, so no exception).
bool RecordEditStack::pop(StudentRecordSnapshot& outSnapshot) {
    if (isEmpty()) return false;
    outSnapshot = data[topIndex--];
    if (counter) counter->pops++;
    return true;
}

// O(1). Read top without removing.
bool RecordEditStack::peek(StudentRecordSnapshot& outSnapshot) const {
    if (isEmpty()) return false;
    outSnapshot = data[topIndex];
    if (counter) counter->peeks++;
    return true;
}

// ============================================================================
// ServiceDeskQueue
// WHY circular: no O(n) shifting on dequeue, no dead space at the front.
// WHY currentSize: tells empty (0) from full (capacity) when front == rear.
// ============================================================================

// Doubles buffer and unwraps circular layout to start at index 0.
void ServiceDeskQueue::resize(int newCapacity) {
    ServiceRequest* nextData = new ServiceRequest[newCapacity];
    for (int i = 0; i < currentSize; ++i) {
        nextData[i] = data[(frontIndex + i) % capacity];
    }
    delete[] data;
    data = nextData;
    capacity = newCapacity;
    frontIndex = 0;
    rearIndex = (currentSize > 0) ? (currentSize - 1) : 0;
    if (counter) counter->resizes++;
}

ServiceDeskQueue::ServiceDeskQueue(int initialCapacity, M2Counter* sharedCounter)
    : data(nullptr),
      capacity(initialCapacity > 0 ? initialCapacity : 8),
      frontIndex(0),
      rearIndex(0),
      currentSize(0),
      counter(sharedCounter) {
    data = new ServiceRequest[capacity];
}

ServiceDeskQueue::ServiceDeskQueue(const ServiceDeskQueue& other)
    : data(new ServiceRequest[other.capacity]),
      capacity(other.capacity),
      frontIndex(other.frontIndex),
      rearIndex(other.rearIndex),
      currentSize(other.currentSize),
      counter(other.counter) {
    for (int i = 0; i < capacity; ++i) {
        data[i] = other.data[i];
    }
}

ServiceDeskQueue& ServiceDeskQueue::operator=(const ServiceDeskQueue& other) {
    if (this != &other) {
        ServiceRequest* nextData = new ServiceRequest[other.capacity];
        for (int i = 0; i < other.capacity; ++i) {
            nextData[i] = other.data[i];
        }
        delete[] data;
        data = nextData;
        capacity = other.capacity;
        frontIndex = other.frontIndex;
        rearIndex = other.rearIndex;
        currentSize = other.currentSize;
        counter = other.counter;
    }
    return *this;
}

ServiceDeskQueue::~ServiceDeskQueue() { delete[] data; }

bool ServiceDeskQueue::isEmpty() const { return currentSize == 0; }  // O(1)
int ServiceDeskQueue::size() const { return currentSize; }           // O(1)
int ServiceDeskQueue::getCapacity() const { return capacity; }       // O(1)

// O(1) amortized; O(n) only on resize.
void ServiceDeskQueue::enqueue(const ServiceRequest& req) {
    if (currentSize >= capacity) {
        resize(capacity * 2);
    }
    if (isEmpty()) {
        frontIndex = 0;
        rearIndex = 0;
    } else {
        rearIndex = (rearIndex + 1) % capacity;
    }
    data[rearIndex] = req;
    currentSize++;
    if (counter) counter->enqueues++;
}

// O(1). Removes oldest request.
bool ServiceDeskQueue::dequeue(ServiceRequest& outReq) {
    if (isEmpty()) return false;
    outReq = data[frontIndex];
    currentSize--;
    if (currentSize == 0) {
        frontIndex = 0;
        rearIndex = 0;
    } else {
        frontIndex = (frontIndex + 1) % capacity;
    }
    if (counter) counter->dequeues++;
    return true;
}

// O(1). Oldest request without removing.
bool ServiceDeskQueue::peek(ServiceRequest& outReq) const {
    if (isEmpty()) return false;
    outReq = data[frontIndex];
    if (counter) counter->peeks++;
    return true;
}

// ============================================================================
// ModuleM2Manager
// WHY two stacks: undo and redo are both LIFO. A new edit after undo clears
// redo (abandoned branch).
// ============================================================================

ModuleM2Manager::ModuleM2Manager()
    : hasActiveRecord(false),
      undoStack(8, &counter),
      redoStack(8, &counter),
      requestQueue(8, &counter),
      nextRequestId(1001) {}

void ModuleM2Manager::loadInitialRecord(int studentId, const std::string& name, float cgpa) {
    currentRecord = StudentRecordSnapshot{studentId, name, cgpa, "Initial record"};
    hasActiveRecord = true;
    undoStack.clear();
    redoStack.clear();
}

bool ModuleM2Manager::hasRecord() const { return hasActiveRecord; }
StudentRecordSnapshot ModuleM2Manager::getCurrentRecord() const { return currentRecord; }

// 1) push OLD state to undo  2) clear redo  3) overwrite.
bool ModuleM2Manager::applyRecordEdit(const std::string& newName, float newCgpa,
                                      const std::string& note) {
    if (!hasActiveRecord) return false;
    undoStack.push(currentRecord);
    redoStack.clear();
    currentRecord.name = newName;
    currentRecord.cgpa = newCgpa;
    currentRecord.actionNote = note;
    return true;
}

bool ModuleM2Manager::undoEdit(StudentRecordSnapshot& restoredState) {
    if (!hasActiveRecord || undoStack.isEmpty()) return false;
    StudentRecordSnapshot previous;
    if (!undoStack.pop(previous)) return false;
    redoStack.push(currentRecord);
    currentRecord = previous;
    restoredState = currentRecord;
    return true;
}

bool ModuleM2Manager::redoEdit(StudentRecordSnapshot& reappliedState) {
    if (!hasActiveRecord || redoStack.isEmpty()) return false;
    StudentRecordSnapshot nextState;
    if (!redoStack.pop(nextState)) return false;
    undoStack.push(currentRecord);
    currentRecord = nextState;
    reappliedState = currentRecord;
    return true;
}

int ModuleM2Manager::submitServiceRequest(int studentId, const std::string& studentName,
                                          const std::string& category,
                                          const std::string& description) {
    ServiceRequest req;
    req.requestId = nextRequestId++;
    req.studentId = studentId;
    req.studentName = studentName;
    req.category = category;
    req.description = description;
    requestQueue.enqueue(req);
    return req.requestId;
}

bool ModuleM2Manager::viewNextRequest(ServiceRequest& nextReq) const {
    return requestQueue.peek(nextReq);
}
bool ModuleM2Manager::serveNextRequest(ServiceRequest& servedReq) {
    return requestQueue.dequeue(servedReq);
}

int ModuleM2Manager::pendingRequestCount() const { return requestQueue.size(); }
int ModuleM2Manager::undoCount() const { return undoStack.size(); }
int ModuleM2Manager::redoCount() const { return redoStack.size(); }
M2Counter ModuleM2Manager::getCounters() const { return counter; }

// ---------------------------------------------------------------------------
// Console menu + safe input helpers (file-local)
// ---------------------------------------------------------------------------
namespace {

void flushLine() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

bool readInt(const char* prompt, int& out) {
    std::cout << prompt;
    if (!(std::cin >> out)) {
        std::cin.clear();
        flushLine();
        std::cout << "Invalid number.\n";
        return false;
    }
    flushLine();
    return true;
}

bool readCgpa(const char* prompt, float& out) {
    std::cout << prompt;
    if (!(std::cin >> out)) {
        std::cin.clear();
        flushLine();
        std::cout << "Invalid number.\n";
        return false;
    }
    flushLine();
    if (out < 0.0f || out > 4.0f) {
        std::cout << "CGPA must be between 0.0 and 4.0.\n";
        return false;
    }
    return true;
}

}  // namespace

void ModuleM2Manager::runMenu() {
    using std::cin;
    using std::cout;
    using std::string;

    while (true) {
        cout << "\n--- Module M2: Undo/Redo & Service Desk ---\n";
        if (hasActiveRecord) {
            cout << "Active Record: [" << currentRecord.studentId << "] "
                 << currentRecord.name << " | CGPA: " << currentRecord.cgpa
                 << " (" << currentRecord.actionNote << ")\n";
            cout << "Undo depth: " << undoCount() << " | Redo depth: " << redoCount() << "\n";
        } else {
            cout << "Active Record: <None loaded>\n";
        }
        cout << "Pending Service Requests: " << pendingRequestCount() << "\n"
             << "1. Load/Set Active Student Record\n"
             << "2. Edit Active Student Record\n"
             << "3. Undo Last Edit\n"
             << "4. Redo Edit\n"
             << "5. Submit Service Desk Request\n"
             << "6. View Next Service Request (Peek)\n"
             << "7. Serve Next Service Request (Dequeue)\n"
             << "8. Show M2 Operation Counters\n"
             << "0. Back to Main Menu\n";

        int choice;
        if (!readInt("Enter choice: ", choice)) {
            if (cin.eof()) break;  // input closed: leave menu
            continue;
        }

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            int id;
            float cgpa;
            string name;
            if (!readInt("Student ID: ", id)) continue;
            cout << "Name: ";
            std::getline(cin, name);
            if (!readCgpa("CGPA (0.0-4.0): ", cgpa)) continue;
            loadInitialRecord(id, name, cgpa);
            cout << "Record loaded.\n";
        } else if (choice == 2) {
            if (!hasActiveRecord) {
                cout << "Load a record first (Option 1).\n";
                continue;
            }
            string name, note;
            float cgpa;
            cout << "New Name: ";
            std::getline(cin, name);
            if (!readCgpa("New CGPA (0.0-4.0): ", cgpa)) continue;
            cout << "Edit Note: ";
            std::getline(cin, note);
            applyRecordEdit(name, cgpa, note);
            cout << "Edit applied.\n";
        } else if (choice == 3) {
            StudentRecordSnapshot state;
            if (undoEdit(state)) {
                cout << "Undid edit -> [" << state.studentId << "] " << state.name
                     << " (CGPA: " << state.cgpa << ")\n";
            } else {
                cout << "Nothing to undo.\n";
            }
        } else if (choice == 4) {
            StudentRecordSnapshot state;
            if (redoEdit(state)) {
                cout << "Redid edit -> [" << state.studentId << "] " << state.name
                     << " (CGPA: " << state.cgpa << ")\n";
            } else {
                cout << "Nothing to redo.\n";
            }
        } else if (choice == 5) {
            int sid;
            string sname, cat, desc;
            if (!readInt("Student ID: ", sid)) continue;
            cout << "Student Name: ";
            std::getline(cin, sname);
            cout << "Category (Transcript/ID/Fee): ";
            std::getline(cin, cat);
            cout << "Description: ";
            std::getline(cin, desc);
            int reqId = submitServiceRequest(sid, sname, cat, desc);
            cout << "Request #" << reqId << " queued.\n";
        } else if (choice == 6) {
            ServiceRequest req;
            if (viewNextRequest(req)) {
                cout << "Next -> #" << req.requestId << " | " << req.studentName
                     << " (" << req.studentId << ") | " << req.category << ": "
                     << req.description << "\n";
            } else {
                cout << "Service queue is empty.\n";
            }
        } else if (choice == 7) {
            ServiceRequest req;
            if (serveNextRequest(req)) {
                cout << "Served #" << req.requestId << " for " << req.studentName
                     << " (" << req.category << ").\n";
            } else {
                cout << "No pending requests to serve.\n";
            }
        } else if (choice == 8) {
            cout << "Pushes: " << counter.pushes << " | Pops: " << counter.pops
                 << " | Peeks: " << counter.peeks << " | Enqueues: " << counter.enqueues
                 << " | Dequeues: " << counter.dequeues
                 << " | Resizes: " << counter.resizes << "\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
}
