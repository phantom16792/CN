
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <filesystem>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>

#include <sys/time.h>

using namespace std;
namespace fs = std::filesystem;

#define PORT 5002
#define CHUNK_SIZE 1200
#define MAX_RETRIES 10

// Packet types
const uint8_t START = 1;
const uint8_t DATA  = 2;
const uint8_t END   = 3;
const uint8_t ACK   = 4;

// Convert 64-bit integer to network byte order
uint64_t hostToNetwork64(uint64_t value) {
    uint32_t high = htonl(static_cast<uint32_t>(value >> 32));
    uint32_t low = htonl(static_cast<uint32_t>(value));
    return (static_cast<uint64_t>(low) << 32) | high;
}

uint64_t networkToHost64(uint64_t value) {
    uint32_t high = ntohl(static_cast<uint32_t>(value));
    uint32_t low = ntohl(static_cast<uint32_t>(value >> 32));
    return (static_cast<uint64_t>(high) << 32) | low;
}

// Create packet: TYPE + SEQUENCE NUMBER
vector<char> makePacket(uint8_t type, uint32_t seq) {
    vector<char> packet(5);

    packet[0] = static_cast<char>(type);

    uint32_t networkSeq = htonl(seq);
    memcpy(packet.data() + 1, &networkSeq, 4);

    return packet;
}

// Read packet type and sequence number
bool parsePacket(const char* data, size_t length,
                 uint8_t& type, uint32_t& seq) {
    if (length < 5)
        return false;

    type = static_cast<uint8_t>(data[0]);

    uint32_t networkSeq;
    memcpy(&networkSeq, data + 1, 4);

    seq = ntohl(networkSeq);
    return true;
}

// Send ACK
void sendAck(int sock, const sockaddr_in& address,
             uint32_t seq) {
    vector<char> packet = makePacket(ACK, seq);

    sendto(sock, packet.data(), packet.size(), 0,
           (const sockaddr*)&address, sizeof(address));
}

// Send packet and wait for its ACK
bool sendReliable(int sock, const sockaddr_in& server,
                  const vector<char>& packet,
                  uint32_t seq) {

    for (int attempt = 1; attempt <= MAX_RETRIES; attempt++) {

        sendto(sock, packet.data(), packet.size(), 0,
               (const sockaddr*)&server, sizeof(server));

        char buffer[64];

        sockaddr_in from{};
        socklen_t fromLen = sizeof(from);

        ssize_t n = recvfrom(sock, buffer, sizeof(buffer), 0,
                             (sockaddr*)&from, &fromLen);

        if (n >= 5) {
            uint8_t type;
            uint32_t receivedSeq;

            if (parsePacket(buffer, n, type, receivedSeq) &&
                type == ACK && receivedSeq == seq &&
                from.sin_addr.s_addr == server.sin_addr.s_addr &&
                from.sin_port == server.sin_port) {

                return true;
            }
        }

        cout << "\nTimeout: retransmitting packet "
             << seq << " (attempt " << attempt << ")\n";
    }

    return false;
}

// ================= RECEIVER =================

void startReceiver() {

    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0) {
        cerr << "Socket creation failed\n";
        return;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&server, sizeof(server)) < 0) {
        cerr << "Bind failed\n";
        close(sock);
        return;
    }

    cout << "UDP Receiver listening on port "
         << PORT << "\n";

    while (true) {

        char buffer[CHUNK_SIZE + 64];
        sockaddr_in client{};
        socklen_t clientLen = sizeof(client);

        // Wait for START packet
        ssize_t n = recvfrom(sock, buffer, sizeof(buffer), 0,
                             (sockaddr*)&client, &clientLen);

        if (n < 15)
            continue;

        uint8_t type;
        uint32_t seq;

        if (!parsePacket(buffer, n, type, seq) ||
            type != START || seq != 0)
            continue;

        // START format:
        // TYPE(1) + SEQ(4) + NAME_LENGTH(2)
        // + FILE_SIZE(8) + FILENAME

        uint16_t networkNameLength;
        uint64_t networkFileSize;

        memcpy(&networkNameLength, buffer + 5, 2);
        memcpy(&networkFileSize, buffer + 7, 8);

        uint16_t nameLength = ntohs(networkNameLength);
        uint64_t fileSize = networkToHost64(networkFileSize);

        if (nameLength == 0 || nameLength > 255 ||
            n != 15 + nameLength ||
            fileSize > static_cast<uint64_t>(
                numeric_limits<streamsize>::max())) {
            cerr << "Invalid file metadata\n";
            continue;
        }

        string filename(buffer + 15, nameLength);
        filename = fs::path(filename).filename().string();

        if (filename.empty() || filename == "." ||
            filename == "..") {
            cerr << "Invalid filename\n";
            continue;
        }

        fs::create_directories("received_files");

        string outputPath = "received_files/" + filename;

        ofstream output(outputPath, ios::binary);

        if (!output) {
            cerr << "Cannot create output file\n";
            continue;
        }

        cout << "\nReceiving: " << filename << "\n";
        cout << "File size: " << fileSize << " bytes\n";

        uint32_t expectedSeq = 1;
        uint64_t receivedTotal = 0;
        bool complete = false;

        // Acknowledge START
        sendAck(sock, client, 0);

        while (true) {

            clientLen = sizeof(client);

            n = recvfrom(sock, buffer, sizeof(buffer), 0,
                         (sockaddr*)&client, &clientLen);

            if (n < 5)
                continue;

            uint8_t packetType;
            uint32_t packetSeq;

            if (!parsePacket(buffer, n,
                             packetType, packetSeq))
                continue;

            if (packetType == DATA) {

                // Accept only the expected packet
                if (packetSeq == expectedSeq &&
                    receivedTotal < fileSize) {

                    size_t payloadSize = n - 5;

                    uint64_t remaining = fileSize - receivedTotal;

                    if (payloadSize == 0 ||
                        payloadSize > remaining ||
                        payloadSize > CHUNK_SIZE) {
                        continue;
                    }

                    output.write(buffer + 5, payloadSize);

                    if (!output)
                        break;

                    receivedTotal += payloadSize;

                    sendAck(sock, client, packetSeq);

                    expectedSeq++;

                    double progress =
                        receivedTotal * 100.0 / fileSize;

                    cout << "\rProgress: "
                         << progress << "%" << flush;
                }

                // Duplicate packet: acknowledge again
                else if (packetSeq == expectedSeq - 1) {
                    sendAck(sock, client, packetSeq);
                }
            }

            else if (packetType == END &&
                     packetSeq == expectedSeq &&
                     receivedTotal == fileSize) {

                output.close();

                sendAck(sock, client, packetSeq);

                complete = true;
                break;
            }

            else if (packetType == END &&
                     packetSeq == expectedSeq - 1 &&
                     receivedTotal == fileSize) {

                // Duplicate END packet
                sendAck(sock, client, packetSeq);
            }
        }

        output.close();

        if (complete) {
            cout << "\nFile received successfully!\n";
            cout << "Saved at: " << outputPath << "\n";
        } else {
            cout << "\nTransfer failed or incomplete!\n";
        }
    }

    close(sock);
}

// ================= SENDER =================

void sendFile(string serverIP, string filepath) {

    if (!fs::exists(filepath) ||
        !fs::is_regular_file(filepath)) {
        cerr << "File not found\n";
        return;
    }

    uint64_t fileSize = fs::file_size(filepath);

    string filename = fs::path(filepath).filename().string();

    if (filename.empty() || filename.size() > 255) {
        cerr << "Invalid filename\n";
        return;
    }

    ifstream input(filepath, ios::binary);

    if (!input) {
        cerr << "Cannot open file\n";
        return;
    }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0) {
        cerr << "Socket creation failed\n";
        return;
    }

    // Set timeout for ACK reception
    timeval timeout{};
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if (inet_pton(AF_INET, serverIP.c_str(),
                  &server.sin_addr) != 1) {
        cerr << "Invalid IP address\n";
        close(sock);
        return;
    }

    cout << "Sending: " << filename << "\n";
    cout << "File size: " << fileSize << " bytes\n";

    // Build START packet
    vector<char> startPacket = makePacket(START, 0);

    uint16_t nameLengthNetwork =
        htons(static_cast<uint16_t>(filename.size()));

    uint64_t fileSizeNetwork = hostToNetwork64(fileSize);

    size_t oldSize = startPacket.size();

    startPacket.resize(oldSize + 10 + filename.size());

    memcpy(startPacket.data() + oldSize,
           &nameLengthNetwork, 2);

    memcpy(startPacket.data() + oldSize + 2,
           &fileSizeNetwork, 8);

    memcpy(startPacket.data() + oldSize + 10,
           filename.data(), filename.size());

    // Send metadata
    if (!sendReliable(sock, server, startPacket, 0)) {
        cerr << "Receiver did not acknowledge START\n";
        close(sock);
        return;
    }

    // Send file data
    uint32_t seq = 1;
    uint64_t sentTotal = 0;

    char buffer[CHUNK_SIZE];

    while (input) {

        input.read(buffer, CHUNK_SIZE);
        streamsize bytes = input.gcount();

        if (bytes <= 0)
            break;

        vector<char> packet = makePacket(DATA, seq);

        packet.insert(packet.end(), buffer,
                      buffer + bytes);

        if (!sendReliable(sock, server, packet, seq)) {
            cerr << "\nPacket transmission failed: "
                 << seq << "\n";
            close(sock);
            return;
        }

        sentTotal += bytes;
        seq++;

        double progress =
            sentTotal * 100.0 / fileSize;

        cout << "\rProgress: " << progress << "%"
             << flush;
    }

    input.close();

    if (sentTotal != fileSize) {
        cerr << "\nFile reading incomplete\n";
        close(sock);
        return;
    }

    // Send END packet
    vector<char> endPacket = makePacket(END, seq);

    if (sendReliable(sock, server, endPacket, seq)) {
        cout << "\nFile transferred successfully!\n";
    } else {
        cout << "\nFinal acknowledgement failed\n";
    }

    close(sock);
}

// ================= MAIN =================

int main(int argc, char* argv[]) {

    if (argc < 2) {
        cout << "UDP File Transfer\n\n";

        cout << "Receiver:\n";
        cout << "./udp_transfer server\n\n";

        cout << "Sender:\n";
        cout << "./udp_transfer send <IP> <FILE>\n";

        return 0;
    }

    string mode = argv[1];

    if (mode == "server") {
        startReceiver();
    }

    else if (mode == "send" && argc == 4) {
        sendFile(argv[2], argv[3]);
    }

    else {
        cout << "Invalid command\n";
    }

    return 0;
}
