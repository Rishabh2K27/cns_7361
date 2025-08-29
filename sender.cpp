#include <iostream>
#include <unistd.h>
#include <netinet/in.h>
#include <cstring>
#include <vector>

using namespace std;

// Function to convert string to bits
vector<int> stringToBits(const string& msg) {
    vector<int> bits;
    for (char c : msg) {
        for (int i = 7; i >= 0; --i) {
            bits.push_back((c >> i) & 1);
        }
    }
    return bits;
}

// Hamming(7,4) encode 4 bits
vector<int> hammingEncode4bits(const vector<int>& data4) {
    // data4 size must be 4
    // positions: 1-based indexing for bits: p1 p2 d1 p3 d2 d3 d4
    // bits indices: 0   1  2  3  4  5  6
    // p1 covers bits 3,5,7 (indices 2,4,6)
    // p2 covers bits 3,6,7 (2,5,6)
    // p3 covers bits 5,6,7 (4,5,6)
    
    vector<int> codeword(7);
    // place data bits
    codeword[2] = data4[0]; // d1
    codeword[4] = data4[1]; // d2
    codeword[5] = data4[2]; // d3
    codeword[6] = data4[3]; // d4

    // calculate parity bits
    codeword[0] = codeword[2] ^ codeword[4] ^ codeword[6]; // p1
    codeword[1] = codeword[2] ^ codeword[5] ^ codeword[6]; // p2
    codeword[3] = codeword[4] ^ codeword[5] ^ codeword[6]; // p3

    return codeword;
}

// Encode whole data bits using Hamming(7,4)
vector<int> hammingEncode(const vector<int>& data) {
    vector<int> encodedBits;
    int n = data.size();

    for (int i = 0; i < n; i += 4) {
        vector<int> block(4, 0);
        for (int j = 0; j < 4; ++j) {
            if (i + j < n) {
                block[j] = data[i + j];
            }
            else {
                block[j] = 0; // padding zeros if needed
            }
        }
        vector<int> codeword = hammingEncode4bits(block);
        encodedBits.insert(encodedBits.end(), codeword.begin(), codeword.end());
    }
    return encodedBits;
}

// Convert bit vector to byte vector (pack 8 bits per byte)
vector<uint8_t> bitsToBytes(const vector<int>& bits) {
    vector<uint8_t> bytes;
    int size = bits.size();
    for (int i = 0; i < size; i += 8) {
        uint8_t b = 0;
        for (int j = 0; j < 8 && (i + j) < size; ++j) {
            b = (b << 1) | bits[i + j];
        }
        if ((size - i) < 8) {
            b <<= (8 - (size - i));
        }
        bytes.push_back(b);
    }
    return bytes;
}

void printBits(const vector<int>& bits) {
    for (int b : bits) cout << b;
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd == -1){
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in server_addr = {};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(7361);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if(bind(server_fd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0){
        perror("bind");
        return 1;
    }

    listen(server_fd, 1);
    cout << "Waiting for connection..." << endl;

    int client_fd = accept(server_fd, nullptr, nullptr);
    if(client_fd < 0){
        perror("accept");
        return 1;
    }

    while(true) {
        cout << "\nChoose option:\n1. Send without error\n2. Send with error\n3. Exit\nEnter choice: ";
        int choice; 
        cin >> choice;
        cin.ignore(); // flush newline

        if (choice == 3) {
            cout << "Exiting...\n";
            break;
        }

        cout << "Enter message to send: ";
        string msg;
        getline(cin, msg);

        vector<int> dataBits = stringToBits(msg);
        vector<int> encodedBits = hammingEncode(dataBits);

        // Introduce error if requested
        if (choice == 2) {
            if (encodedBits.size() > 5) {
                encodedBits[5] = encodedBits[5] ^ 1; // flip bit 5
            }
        } else if (choice != 1) {
            cout << "Invalid choice, try again.\n";
            continue;
        }

        cout << "\n--- Output ---\n";
        cout << "Message: " << msg << "\n";
        cout << "Message in binary: ";
        printBits(dataBits);
        cout << "\n";

        cout << "Encoded with Hamming(7,4): ";
        printBits(encodedBits);
        cout << "\n";

        vector<uint8_t> sendBytes = bitsToBytes(encodedBits);

        ssize_t sent = send(client_fd, sendBytes.data(), sendBytes.size(), 0);
        if (sent < 0) {
            perror("send");
            close(client_fd);
            close(server_fd);
            return 1;
        }
        cout << "Sent " << sent << " bytes with Hamming code.\n";
    }

    close(client_fd);
    close(server_fd);
    return 0;
}

