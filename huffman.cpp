#include <iostream>
#include <fstream>
#include <queue>
#include <string>

using namespace std;

// Node of the Huffman tree
struct Node {
    char data;
    int freq;
    Node* left;
    Node* right;

    Node(char data, int freq) {
        this->left = nullptr;
        this->right = nullptr;
        this->data = data;
        this->freq = freq;
    }
};

// Compare struct for the priority queue
struct Compare {
    bool operator()(Node* l, Node* r) {
        return l->freq > r->freq; // Min-heap based on frequency
    }
};

// Recursive function to generate Huffman codes for each character
void generateCodes(struct Node* root, string str, string huffmanCode[]) {
    if (!root) {
        return;
    }

    // If it's a leaf node, save the code
    if (root->data != '\0') {
        huffmanCode[(unsigned char)root->data] = str;
    }

    generateCodes(root->left, str + "0", huffmanCode);
    generateCodes(root->right, str + "1", huffmanCode);
}

// Function to compress the file
void compressFile(string inputFile, string outputFile) {
    // Step 1: Count frequencies
    ifstream inFile(inputFile, ios::binary);
    if (!inFile.is_open()) {
        cout << "Could not open input file!" << endl;
        return;
    }

    int freq[256] = {0};
    char ch;
    while (inFile.get(ch)) {
        freq[(unsigned char)ch]++;
    }
    
    // Check if empty
    int totalValidChars = 0;
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) totalValidChars++;
    }
    
    if (totalValidChars == 0) {
        cout << "File is empty!" << endl;
        inFile.close();
        return;
    }

    // Step 2: Build the Huffman Tree
    priority_queue<Node*, vector<Node*>, Compare> pq;
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            pq.push(new Node((char)i, freq[i]));
        }
    }

    // If there's only 1 character but multiple times
    if (pq.size() == 1) {
        Node* singleNode = pq.top();
        pq.pop();
        Node* top = new Node('\0', singleNode->freq);
        top->left = singleNode;
        pq.push(top);
    }

    while (pq.size() != 1) {
        Node* left = pq.top();
        pq.pop();
        
        Node* right = pq.top();
        pq.pop();
        
        // '\0' is a special character for internal nodes
        Node* top = new Node('\0', left->freq + right->freq);
        top->left = left;
        top->right = right;
        pq.push(top);
    }
    Node* root = pq.top();

    // Step 3: Generate codes
    string huffmanCode[256];
    generateCodes(root, "", huffmanCode);

    // Step 4: Write compressed data
    ofstream outFile(outputFile, ios::binary);
    
    // Write frequencies to output file (as a header so we can decompress later)
    for (int i = 0; i < 256; i++) {
        outFile.write((char*)&freq[i], sizeof(freq[i]));
    }

    // Reset input file to read again
    inFile.clear();
    inFile.seekg(0, ios::beg);

    unsigned char currentByte = 0;
    int bitCount = 0;

    while (inFile.get(ch)) {
        string code = huffmanCode[(unsigned char)ch];
        for (int i = 0; i < code.length(); i++) {
            currentByte = currentByte << 1;
            if (code[i] == '1') {
                currentByte = currentByte | 1;
            }
            bitCount++;

            if (bitCount == 8) {
                outFile.write((char*)&currentByte, sizeof(currentByte));
                currentByte = 0;
                bitCount = 0;
            }
        }
    }

    // Write any remaining bits
    if (bitCount > 0) {
        currentByte = currentByte << (8 - bitCount);
        outFile.write((char*)&currentByte, sizeof(currentByte));
    }

    inFile.close();
    outFile.close();

    cout << "File compressed successfully into " << outputFile << endl;
}

// Function to decompress the file
void decompressFile(string inputFile, string outputFile) {
    ifstream inFile(inputFile, ios::binary);
    if (!inFile.is_open()) {
        cout << "Could not open compressed file!" << endl;
        return;
    }

    // Step 1: Read the frequency header
    int freq[256] = {0};
    int totalValidChars = 0;
    for (int i = 0; i < 256; i++) {
        inFile.read((char*)&freq[i], sizeof(freq[i]));
        totalValidChars += freq[i]; // Total characters in the original file
    }

    if (totalValidChars == 0) {
        cout << "File is empty or corrupted!" << endl;
        inFile.close();
        return;
    }

    // Step 2: Rebuild the Huffman Tree
    priority_queue<Node*, vector<Node*>, Compare> pq;
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            pq.push(new Node((char)i, freq[i]));
        }
    }

    if (pq.size() == 1) {
        Node* singleNode = pq.top();
        pq.pop();
        Node* top = new Node('\0', singleNode->freq);
        top->left = singleNode;
        pq.push(top);
    }

    while (pq.size() != 1) {
        Node* left = pq.top();
        pq.pop();
        
        Node* right = pq.top();
        pq.pop();
        
        Node* top = new Node('\0', left->freq + right->freq);
        top->left = left;
        top->right = right;
        pq.push(top);
    }
    Node* root = pq.top();

    // Step 3: Read bits and write characters
    ofstream outFile(outputFile, ios::binary);
    Node* current = root;
    int charsWritten = 0;
    char byteRead;

    while (inFile.get(byteRead)) {
        for (int i = 7; i >= 0; i--) {
            int bit = (byteRead >> i) & 1;

            if (bit == 0) {
                current = current->left;
            } else {
                current = current->right;
            }

            // If we hit a leaf, write the character
            if (current->left == nullptr && current->right == nullptr) {
                if (current->data != '\0') {
                    outFile.put(current->data);
                    charsWritten++;
                }
                current = root; // Go back to root for next character

                if (charsWritten == totalValidChars) {
                    break; // Stop when all valid characters are written
                }
            }
        }
        if (charsWritten == totalValidChars) {
            break;
        }
    }

    inFile.close();
    outFile.close();

    cout << "File decompressed successfully into " << outputFile << endl;
}

int main() {
    int choice;
    string inputFile, outputFile;

    cout << "=== Simple Huffman Compression ===" << endl;
    cout << "1. Compress a file" << endl;
    cout << "2. Decompress a file" << endl;
    cout << "Enter your choice (1 or 2): ";
    cin >> choice;

    if (choice == 1) {
        cout << "Enter input file name (e.g., sample.txt): ";
        cin >> inputFile;
        cout << "Enter output file name (e.g., compressed.bin): ";
        cin >> outputFile;
        compressFile(inputFile, outputFile);
    } else if (choice == 2) {
        cout << "Enter input file name (e.g., compressed.bin): ";
        cin >> inputFile;
        cout << "Enter output file name (e.g., decompressed.txt): ";
        cin >> outputFile;
        decompressFile(inputFile, outputFile);
    } else {
        cout << "Invalid choice!" << endl;
    }

    return 0;
}
