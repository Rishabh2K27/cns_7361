#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <vector>
#include <cstring>

using namespace std;

// Convert bytes to bits (limit to bitsCount bits)
vector<int> bytesToBits(const vector<uint8_t>& bytes, int bitsCount) {
    vector<int> bits;
    for (size_t i = 0; i < bytes.size(); ++i) {
        for (int j = 7; j >= 0; --j) {
            bits.push_back((bytes[i] >> j) & 1);
        }
    }
    if ((int)bits.size() > bitsCount) bits.resize(bitsCount);
    return bits;
}

// Hamming(7,4) decode a 7-bit codeword, correct single-bit error
// Returns original 4 data bits
vector<int> hammingDecode7bits(vector<int> codeword) {
    // positions 1-based:
    // bit1 = codeword[0], bit2=codeword[1], ... bit7=codeword[6]

    int s1 = codeword[0] ^ codeword[2] ^ codeword[4] ^ codeword[6];
    int s2 = codeword[1] ^ codeword[2] ^ codeword[5] ^ codeword[6];
    int s3 = codeword[3] ^ codeword[4] ^ codeword[5] ^ codeword[6];

    int error_pos = (s3 << 2) | (s2 << 1) | s1; // syndrome

    if (error_pos != 0) {
        // correct error bit (1-based to 0-based)
        int bit_to_flip = error_pos - 1;
        if (bit_to_flip >=0 && bit_to_flip < 7) {
            codeword[bit_to_flip] ^= 1;
            cout << "Corrected bit at position " << error_pos << " in codeword.\n";
        }
    } else {
        cout << "No error in this codeword.\n";
    }

    // Extract original data bits from positions 3,5,6,7 (0-based: 2,4,5,6)
    return {codeword[2], codeword[4], codeword[5], codeword[6]};
}

// Convert bits to string
string bitsToString(const vector<int>& bits) {
    string s;
    for (size_t i = 0; i + 7 < bits.size(); i += 8) {
        char c = 0;
        for (int j = 0; j < 8; ++j) {
            c = (c << 1) | bits[i + j];
        }
        s.push_back(c);
    }
    return s;
}

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        perror("socket");
        return 1;
    }

    sockaddr_in server_addr = {};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(7361);
    inet_pton(AF_INET, "127.0.0.61", &server_addr.sin_addr);

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    uint8_t buffer[1024];
    ssize_t n = read(sock, buffer, sizeof(buffer));
    if (n <= 0) {
        perror("read");
        close(sock);
        return 1;
    }

    vector<uint8_t> recvBytes(buffer, buffer + n);
    int totalBits = n * 8;

    vector<int> recvBits = bytesToBits(recvBytes, totalBits);

    if (totalBits % 7 != 0) {
        cout << "Warning: received bits length not multiple of 7, trimming extra bits.\n";
        recvBits.resize((totalBits / 7) * 7);
    }

    vector<int> dataBits;

    for (size_t i = 0; i < recvBits.size(); i += 7) {
        vector<int> codeword(recvBits.begin() + i, recvBits.begin() + i + 7);
        vector<int> decodedData = hammingDecode7bits(codeword);
        dataBits.insert(dataBits.end(), decodedData.begin(), decodedData.end());
    }

    // Convert extracted data bits to string
    string originalMessage = bitsToString(dataBits);
    cout << "\nReceived and decoded message: " << originalMessage << endl;

    close(sock);
    return 0;
}

