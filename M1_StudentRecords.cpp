#include <iostream>
#include <string>
using namespace std;

// Student record
struct StudentData
{
    int id;
    string name;
    float cgpa;
};

// Linked list node
struct Node
{
    StudentData data;
    Node* next;
};

// Sorting criteria
enum Criteria
{
    BY_ID = 1,
    BY_NAME = 2,
    BY_CGPA = 3
};

// Global counters for sorting analysis
int comparisons = 0;
int swaps = 0;


// Compare two students according to selected criteria
int compareStudents(StudentData a, StudentData b, int criteria)
{
    comparisons++;

    if (criteria == BY_ID)
    {
        if (a.id < b.id)
            return -1;
        else if (a.id > b.id)
            return 1;
        else
            return 0;
    }

    else if (criteria == BY_NAME)
    {
        if (a.name < b.name)
            return -1;
        else if (a.name > b.name)
            return 1;
        else
            return 0;
    }

    else if (criteria == BY_CGPA)
    {
        if (a.cgpa < b.cgpa)
            return -1;
        else if (a.cgpa > b.cgpa)
            return 1;
        else
            return 0;
    }

    return 0;
}


// Manually swap student records
void swapData(StudentData& a, StudentData& b)
{
    StudentData temp = a;
    a = b;
    b = temp;

    swaps++;
}


//==================================================
// LINKED LIST CLASS
//==================================================

class StudentList
{
private:

    Node* head;

    // Get node at a particular index
    Node* getNode(int index)
    {
        Node* temp = head;

        for (int i = 0; i < index && temp != NULL; i++)
        {
            temp = temp->next;
        }

        return temp;
    }

    // Count nodes
    int countNodes()
    {
        int count = 0;
        Node* temp = head;

        while (temp != NULL)
        {
            count++;
            temp = temp->next;
        }

        return count;
    }


    //==================================================
    // BUBBLE SORT
    //==================================================

    void bubbleSort(int criteria)
    {
        int n = countNodes();

        for (int i = 0; i < n - 1; i++)
        {
            Node* current = head;

            for (int j = 0; j < n - i - 1; j++)
            {
                if (compareStudents(current->data,
                    current->next->data,
                    criteria) > 0)
                {
                    swapData(current->data, current->next->data);
                }

                current = current->next;
            }
        }
    }


    //==================================================
    // INSERTION SORT
    //==================================================

    void insertionSort(int criteria)
    {
        int n = countNodes();

        for (int i = 1; i < n; i++)
        {
            StudentData key = getNode(i)->data;

            int j = i - 1;

            while (j >= 0 &&
                compareStudents(getNode(j)->data, key, criteria) > 0)
            {
                getNode(j + 1)->data = getNode(j)->data;
                swaps++;

                j--;
            }

            getNode(j + 1)->data = key;
        }
    }


    //==================================================
    // SELECTION SORT
    //==================================================

    void selectionSort(int criteria)
    {
        int n = countNodes();

        for (int i = 0; i < n - 1; i++)
        {
            int minIndex = i;

            for (int j = i + 1; j < n; j++)
            {
                if (compareStudents(getNode(j)->data,
                    getNode(minIndex)->data,
                    criteria) < 0)
                {
                    minIndex = j;
                }
            }

            if (minIndex != i)
            {
                swapData(getNode(i)->data, getNode(minIndex)->data);
            }
        }
    }


    //==================================================
    // SHELL SORT
    //==================================================

    void shellSort(int criteria)
    {
        int n = countNodes();

        for (int gap = n / 2; gap > 0; gap /= 2)
        {
            for (int i = gap; i < n; i++)
            {
                StudentData temp = getNode(i)->data;

                int j = i;

                while (j >= gap &&
                    compareStudents(getNode(j - gap)->data,
                        temp,
                        criteria) > 0)
                {
                    getNode(j)->data = getNode(j - gap)->data;
                    swaps++;

                    j = j - gap;
                }

                getNode(j)->data = temp;
            }
        }
    }


    //==================================================
    // MERGE SORT
    //==================================================

    Node* merge(Node* left, Node* right, int criteria)
    {
        Node dummy;
        dummy.next = NULL;

        Node* tail = &dummy;

        while (left != NULL && right != NULL)
        {
            if (compareStudents(left->data,
                right->data,
                criteria) <= 0)
            {
                tail->next = left;
                left = left->next;
            }
            else
            {
                tail->next = right;
                right = right->next;
            }

            tail = tail->next;
        }

        if (left != NULL)
            tail->next = left;

        else
            tail->next = right;

        return dummy.next;
    }


    Node* mergeSort(Node* node, int criteria)
    {
        if (node == NULL || node->next == NULL)
            return node;

        Node* slow = node;
        Node* fast = node->next;

        // Find middle
        while (fast != NULL && fast->next != NULL)
        {
            slow = slow->next;
            fast = fast->next->next;
        }

        Node* right = slow->next;
        slow->next = NULL;

        Node* left = mergeSort(node, criteria);
        right = mergeSort(right, criteria);

        return merge(left, right, criteria);
    }


    //==================================================
    // QUICK SORT
    //==================================================

    int partition(int low, int high, int criteria)
    {
        StudentData pivot = getNode(high)->data;

        int i = low - 1;

        for (int j = low; j < high; j++)
        {
            if (compareStudents(getNode(j)->data,
                pivot,
                criteria) <= 0)
            {
                i++;

                if (i != j)
                {
                    swapData(getNode(i)->data, getNode(j)->data);
                }
            }
        }

        if (i + 1 != high)
        {
            swapData(getNode(i + 1)->data,
                getNode(high)->data);
        }

        return i + 1;
    }


    void quickSort(int low, int high, int criteria)
    {
        if (low < high)
        {
            int pivotIndex = partition(low, high, criteria);

            quickSort(low, pivotIndex - 1, criteria);

            quickSort(pivotIndex + 1, high, criteria);
        }
    }


    //==================================================
    // HEAP SORT
    //==================================================

    void heapify(int n, int i, int criteria)
    {
        int largest = i;

        int left = 2 * i + 1;
        int right = 2 * i + 2;

        if (left < n &&
            compareStudents(getNode(left)->data,
                getNode(largest)->data,
                criteria) > 0)
        {
            largest = left;
        }

        if (right < n &&
            compareStudents(getNode(right)->data,
                getNode(largest)->data,
                criteria) > 0)
        {
            largest = right;
        }

        if (largest != i)
        {
            swapData(getNode(i)->data,
                getNode(largest)->data);

            heapify(n, largest, criteria);
        }
    }


    void heapSort(int criteria)
    {
        int n = countNodes();

        // Build max heap
        for (int i = n / 2 - 1; i >= 0; i--)
        {
            heapify(n, i, criteria);
        }

        // Extract elements
        for (int i = n - 1; i > 0; i--)
        {
            swapData(getNode(0)->data,
                getNode(i)->data);

            heapify(i, 0, criteria);
        }
    }


public:

    // Constructor
    StudentList()
    {
        head = NULL;
    }


    //==================================================
    // INSERT STUDENT
    //==================================================

    void insertStudent(int id, string name, float cgpa)
    {
        // Check duplicate ID
        Node* temp = head;

        while (temp != NULL)
        {
            if (temp->data.id == id)
            {
                cout << "Student ID already exists!\n";
                return;
            }

            temp = temp->next;
        }

        Node* newNode = new Node;

        newNode->data.id = id;
        newNode->data.name = name;
        newNode->data.cgpa = cgpa;
        newNode->next = NULL;

        // If list is empty
        if (head == NULL)
        {
            head = newNode;
        }

        else
        {
            Node* temp = head;

            while (temp->next != NULL)
            {
                temp = temp->next;
            }

            temp->next = newNode;
        }

        cout << "Student inserted successfully!\n";
    }


    //==================================================
    // DELETE STUDENT
    //==================================================

    void deleteStudent(int id)
    {
        if (head == NULL)
        {
            cout << "List is empty!\n";
            return;
        }

        // Delete first node
        if (head->data.id == id)
        {
            Node* temp = head;

            head = head->next;

            delete temp;

            cout << "Student deleted successfully!\n";
            return;
        }

        Node* current = head;

        while (current->next != NULL &&
            current->next->data.id != id)
        {
            current = current->next;
        }

        if (current->next == NULL)
        {
            cout << "Student not found!\n";
        }

        else
        {
            Node* temp = current->next;

            current->next = temp->next;

            delete temp;

            cout << "Student deleted successfully!\n";
        }
    }


    //==================================================
    // SEARCH STUDENT
    //==================================================

    void searchStudent(int id)
    {
        Node* temp = head;

        while (temp != NULL)
        {
            if (temp->data.id == id)
            {
                cout << "\nStudent Found!\n";

                cout << "ID: " << temp->data.id << endl;
                cout << "Name: " << temp->data.name << endl;
                cout << "CGPA: " << temp->data.cgpa << endl;

                return;
            }

            temp = temp->next;
        }

        cout << "Student not found!\n";
    }


    //==================================================
    // DISPLAY STUDENTS
    //==================================================

    void displayStudents()
    {
        if (head == NULL)
        {
            cout << "No student records available!\n";
            return;
        }

        Node* temp = head;

        cout << "\n------------------------------------------\n";
        cout << "ID\tName\t\tCGPA\n";
        cout << "------------------------------------------\n";

        while (temp != NULL)
        {
            cout << temp->data.id << "\t"
                << temp->data.name << "\t\t"
                << temp->data.cgpa << endl;

            temp = temp->next;
        }

        cout << "------------------------------------------\n";
    }


    //==================================================
    // SORTING MENU FUNCTION
    //==================================================

    void sortStudents(int algorithm, int criteria)
    {
        comparisons = 0;
        swaps = 0;

        int n = countNodes();

        if (n < 2)
        {
            cout << "Not enough students to sort!\n";
            return;
        }

        switch (algorithm)
        {
        case 1:
            bubbleSort(criteria);
            cout << "Bubble Sort completed!\n";
            break;

        case 2:
            insertionSort(criteria);
            cout << "Insertion Sort completed!\n";
            break;

        case 3:
            selectionSort(criteria);
            cout << "Selection Sort completed!\n";
            break;

        case 4:
            shellSort(criteria);
            cout << "Shell Sort completed!\n";
            break;

        case 5:
            head = mergeSort(head, criteria);
            cout << "Merge Sort completed!\n";
            break;

        case 6:
            quickSort(0, n - 1, criteria);
            cout << "Quick Sort completed!\n";
            break;

        case 7:
            heapSort(criteria);
            cout << "Heap Sort completed!\n";
            break;

        default:
            cout << "Invalid sorting algorithm!\n";
            return;
        }

        cout << "\nComparisons: " << comparisons << endl;
        cout << "Swaps/Moves: " << swaps << endl;

        displayStudents();
    }


    // Destructor
    ~StudentList()
    {
        Node* temp;

        while (head != NULL)
        {
            temp = head;

            head = head->next;

            delete temp;
        }
    }
};


//==================================================
// MAIN FUNCTION
//==================================================

int main()
{
    StudentList students;

    int choice;

    do
    {
        cout << "\n========== STUDENT RECORDS ==========\n";

        cout << "1. Insert Student\n";
        cout << "2. Delete Student\n";
        cout << "3. Search Student\n";
        cout << "4. Display All Students\n";
        cout << "5. Sort Students\n";
        cout << "6. Exit\n";

        cout << "Enter choice: ";
        cin >> choice;


        if (choice == 1)
        {
            int id;
            string name;
            float cgpa;

            cout << "Enter ID: ";
            cin >> id;

            cout << "Enter Name (single word): ";
            cin >> name;

            cout << "Enter CGPA: ";
            cin >> cgpa;

            students.insertStudent(id, name, cgpa);
        }


        else if (choice == 2)
        {
            int id;

            cout << "Enter student ID to delete: ";
            cin >> id;

            students.deleteStudent(id);
        }


        else if (choice == 3)
        {
            int id;

            cout << "Enter student ID to search: ";
            cin >> id;

            students.searchStudent(id);
        }


        else if (choice == 4)
        {
            students.displayStudents();
        }


        else if (choice == 5)
        {
            int criteria;
            int algorithm;

            cout << "\nSort By:\n";
            cout << "1. ID\n";
            cout << "2. Name\n";
            cout << "3. CGPA\n";

            cout << "Enter sorting criteria: ";
            cin >> criteria;


            cout << "\nSorting Algorithms:\n";
            cout << "1. Bubble Sort\n";
            cout << "2. Insertion Sort\n";
            cout << "3. Selection Sort\n";
            cout << "4. Shell Sort\n";
            cout << "5. Merge Sort\n";
            cout << "6. Quick Sort\n";
            cout << "7. Heap Sort\n";

            cout << "Enter algorithm: ";
            cin >> algorithm;

            students.sortStudents(algorithm, criteria);
        }


        else if (choice == 6)
        {
            cout << "Program ended.\n";
        }


        else
        {
            cout << "Invalid choice!\n";
        }

    } while (choice != 6);


    return 0;
}
