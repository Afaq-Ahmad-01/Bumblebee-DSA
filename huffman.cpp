#include <iostream>
#include <string>
using namespace std;

// this is a struct for storing the data of nodes of the huffman tree like its character, frequency, and its left and right child
struct huffman {
    char value;
    int frequency;
    huffman* left;
    huffman* right;
    
    // fixed the parameter order so left and right don't get swapped by mistake
    huffman(char val, int freq, huffman* l = nullptr, huffman* r = nullptr) {
        this->value = val;
        this->frequency = freq;
        this->left = l;
        this->right = r;
    }
};

// this is a list node for storing the huffman tree nodes inside the priority queue
struct pq_node {
    huffman* node;
    pq_node* next;
    
    pq_node(huffman* n = nullptr, pq_node* nxt = nullptr) {
        this->node = n;
        this->next = nxt;
    }
};

// this is a class for custom priority queue which will be used for keeping the nodes sorted based on their frequency
class priority_Queue {
    pq_node* head;
    int count;
public:
    priority_Queue() {
        head = nullptr;
        count = 0;
    }
    
    ~priority_Queue() {
        pq_node* temp = head;
        while (head != nullptr) {
            head = head->next;
            delete temp;
            temp = head;
        }
    }
    
    // it will insert the node in the list in a sorted manner based on frequency
    void push(huffman* node) {
        if (head == nullptr) {
            head = new pq_node(node, nullptr);
        }
        else if (head->node->frequency > node->frequency) {
            head = new pq_node(node, head);
        }
        else {
            pq_node* temp = head;
            while (temp->next != nullptr && temp->next->node->frequency <= node->frequency) {
                temp = temp->next;
            }
            temp->next = new pq_node(node, temp->next);
        }
        count++;
    }
    
    bool empty() {
        return head == nullptr;
    }
    
    // it will return the node with the lowest frequency and remove it from the list
    huffman* pop() {
        if (empty()) {
            return nullptr;
        }
        pq_node* temp = head;
        head = head->next;
        huffman* to_be_returned = temp->node;
        delete temp;
        
        count--; // fixed: was missing this, which caused an infinite loop
        
        return to_be_returned;
    }
    
    int size() const {
        return count;
    }
};

// huffman class will be used for encoding and decoding the text using huffman algorithm
class Huffman {
    string codes[256];
    int frequencies[256];
    huffman* root;

    // this will count the frequency of each character in the given text
    void buildfrequencies(const string& anything) {
        for (int i = 0; i < 256; i++) {
            frequencies[i] = 0;
        }
        for (char x : anything) {
            frequencies[(unsigned char)x]++;
        }
    }

    // this will traverse the tree and generate the binary codes for each character
    void generate_codes(huffman* node, string code) {
        if (node == nullptr) return;
        
        // if it's a leaf node, save the code and stop going further down
        if (node->left == nullptr && node->right == nullptr) {
            codes[(unsigned char)node->value] = code;
            return; 
        }
        
        generate_codes(node->left, code + "0");
        generate_codes(node->right, code + "1");
    }

    // this will recursively delete all the nodes of the huffman tree to prevent memory leaks
    void freetree(huffman* anyone) {
        if (anyone == nullptr) return;
        freetree(anyone->left);
        freetree(anyone->right);
        delete anyone;
    }

public:
    Huffman() {
        root = nullptr;
        for (int i = 0; i < 256; i++) {
            codes[i] = "";
        }
    }
    
    ~Huffman() {
        freetree(root);
    }

    // this will build the actual huffman tree using the priority queue
    void buildtree(const string& str) {
        buildfrequencies(str);
        priority_Queue pq;
        
        for (int i = 0; i < 256; i++) {
            if (frequencies[i] > 0) {
                pq.push(new huffman((char)i, frequencies[i]));
            }
        }
        
        if (pq.empty()) {
            return;
        }
        
        // fixed: pop the node first before trying to read root->value, otherwise it crashes
        if (pq.size() == 1) {
            root = pq.pop();
            codes[(unsigned char)root->value] = "0";
            return;
        }
        
        while (pq.size() > 1) {
            huffman* left = pq.pop();
            huffman* right = pq.pop();
            
            // fixed: used '\0' (single quotes for char) instead of "\0" (double quotes for string)
            huffman* newnode = new huffman('\0', left->frequency + right->frequency, left, right);
            pq.push(newnode);
        }
        
        root = pq.pop();
        generate_codes(root, "");
    }

    // this will convert the original text into the encoded binary string
    string encode(const string& text) {
        string encoded = "";
        for (auto x : text) {
            encoded += codes[(unsigned char)x];
        }
        return encoded;
    }

    // this will convert the encoded binary string back to the original text
    string decode(const string& encoded_text) {
        if (!root) return "";
        
        // edge case: if the tree only has one single character
        if (!root->right && !root->left) {
            string decoded = "";
            for (size_t i = 0; i < encoded_text.length(); i++) {
                decoded += root->value;
            }
            return decoded;
        }
        
        string decoded = "";
        huffman* current = root;
        
        for (char bit : encoded_text) {
            if (bit == '0') {
                current = current->left;
            }
            else if (bit == '1') {
                current = current->right;
            }
            
            // fixed: used && (logical AND) instead of & (bitwise AND) to check for leaf node
            if (current && !current->left && !current->right) {
                decoded += current->value;
                current = root; // reset back to root for the next character
            }
        }
        return decoded;
    }

    // this will print all the generated huffman codes for the characters present in the text
    void printCodes() {
        cout << "\n--- Huffman Codes ---\n";
        for (int i = 0; i < 256; i++) {
            if (!codes[i].empty()) {
                char displayChar = (i == 32) ? ' ' : (char)i;
                cout << "'" << displayChar << "' (ASCII " << i << ") : " << codes[i] << "\n";
            }
        }
        cout << "---------------------\n";
    }
};

// main execution
int main() {
    string text = "hello huffman encoding algorithm example";
    
    cout << "Original Text: " << text << "\n";
    cout << "Original Size: " << text.length() * 8 << " bits (assuming 8-bit ASCII)\n";

    Huffman huff;
    
    huff.buildtree(text);
    huff.printCodes();

    string encodedText = huff.encode(text);
    cout << "\nEncoded Text: " << encodedText << "\n";
    cout << "Encoded Size: " << encodedText.length() << " bits\n";

    string decodedText = huff.decode(encodedText);
    cout << "\nDecoded Text: " << decodedText << "\n";

    if (text == decodedText) {
        cout << "\n[SUCCESS] Decoded text matches the original text perfectly!\n";
    } else {
        cout << "\n[ERROR] Decoded text does not match the original text.\n";
    }

    return 0;
}