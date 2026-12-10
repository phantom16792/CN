
#include <iostream>
#include <fstream>
#include <cstring>
#include <string>
#include <vector>
#include <cstdint>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;

#define PORT 5001
#define BUFFER_SIZE 65536

// Send all bytes reliably
bool sendAll(int sock, const char* data, size_t size) {
    size_t total = 0;

    while (total < size) {
        ssize_t sent = send(sock, data + total,
                            size - total, 0);

        if (sent <= 0)
            return false;

        total += sent;
    }

    return true;
}

// Receive exactly the requested number of bytes
bool recvAll(int sock, char* data, size_t size) {
    size_t total = 0;

    while (total < size) {
        ssize_t received = recv(sock, data + total,
                                size - total, 0);

        if (received <= 0)
            return false;

        total += received;
    }

    return true;
}

// Send a 64-bit file size in network byte order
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

// SERVER: Receive audio/video file
void startServer() {

    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0) {
        cerr << "Socket creation failed\n";
        return;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) < 0) {
        cerr << "Bind failed\n";
        close(serverSocket);
        return;
    }

    if (listen(serverSocket, 5) < 0) {
        cerr << "Listen failed\n";
        close(serverSocket);
        return;
    }

    cout << "Server listening on port " << PORT << "\n";

    while (true) {

        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);

        int clientSocket = accept(
            serverSocket,
            (sockaddr*)&clientAddr,
            &clientLen
        );

        if (clientSocket < 0) {
            cerr << "Accept failed\n";
            continue;
        }

        char ip[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &clientAddr.sin_addr, ip, sizeof(ip));

        cout << "\nConnected to: " << ip << "\n";

        uint32_t nameLengthNetwork;
        uint64_t fileSizeNetwork;

        if (!recvAll(clientSocket,
                     (char*)&nameLengthNetwork,
                     sizeof(nameLengthNetwork)) ||
            !recvAll(clientSocket,
                     (char*)&fileSizeNetwork,
                     sizeof(fileSizeNetwork))) {
            cerr << "Failed to receive metadata\n";
            close(clientSocket);
            continue;
        }

        uint32_t nameLength = ntohl(nameLengthNetwork);
        uint64_t fileSize = networkToHost64(fileSizeNetwork);

        if (nameLength == 0 || nameLength > 255 ||
            fileSize > static_cast<uint64_t>(
                numeric_limits<streamsize>::max())) {
            cerr << "Invalid file metadata\n";
            close(clientSocket);
            continue;
        }

        string filename(nameLength, '\0');

        if (!recvAll(clientSocket, filename.data(), nameLength)) {
            cerr << "Filename reception failed\n";
            close(clientSocket);
            continue;
        }

        // Remove directory components from the supplied filename
        filename = fs::path(filename).filename().string();

        if (filename.empty() || filename == "." || filename == "..") {
            cerr << "Invalid filename\n";
            close(clientSocket);
            continue;
        }

        fs::create_directories("received_files");

        string outputPath = "received_files/" + filename;
        ofstream output(outputPath, ios::binary);

        if (!output) {
            cerr << "Cannot create output file\n";
            close(clientSocket);
            continue;
        }

        cout << "Receiving: " << filename << "\n";
        cout << "File size: " << fileSize << " bytes\n";

        char buffer[BUFFER_SIZE];
        uint64_t receivedTotal = 0;

        bool success = true;

        while (receivedTotal < fileSize) {

            size_t remaining = static_cast<size_t>(
                min<uint64_t>(BUFFER_SIZE,
                              fileSize - receivedTotal)
            );

            ssize_t bytes = recv(clientSocket, buffer,
                                 remaining, 0);

            if (bytes <= 0) {
                success = false;
                break;
            }

            output.write(buffer, bytes);

            if (!output) {
                success = false;
                break;
            }

            receivedTotal += bytes;

            double progress =
                (receivedTotal * 100.0) / fileSize;

            cout << "\rProgress: " << progress << "%"
                 << flush;
        }

        output.close();

        if (success && receivedTotal == fileSize) {
            cout << "\nFile received successfully!\n";

            const char* ack = "TRANSFER_COMPLETE";
            sendAll(clientSocket, ack, strlen(ack));
        } else {
            cout << "\nFile transfer incomplete!\n";
        }

        close(clientSocket);
    }

    close(serverSocket);
}

// CLIENT: Send audio/video file
void sendFile(string serverIP, string filepath) {

    if (!fs::exists(filepath) || !fs::is_regular_file(filepath)) {
        cerr << "File not found\n";
        return;
    }

    uint64_t fileSize = fs::file_size(filepath);

    string filename = fs::path(filepath).filename().string();

    if (filename.empty() || filename.size() > 255) {
        cerr << "Invalid filename\n";
        return;
    }

    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0) {
        cerr << "Socket creation failed\n";
        return;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, serverIP.c_str(),
                  &serverAddr.sin_addr) != 1) {
        cerr << "Invalid IP address\n";
        close(clientSocket);
        return;
    }

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) < 0) {
        cerr << "Connection failed\n";
        close(clientSocket);
        return;
    }

    cout << "Connected to receiver!\n";

    uint32_t nameLengthNetwork = htonl(
        static_cast<uint32_t>(filename.size())
    );

    uint64_t fileSizeNetwork = hostToNetwork64(fileSize);

    if (!sendAll(clientSocket,
                 (char*)&nameLengthNetwork,
                 sizeof(nameLengthNetwork)) ||
        !sendAll(clientSocket,
                 (char*)&fileSizeNetwork,
                 sizeof(fileSizeNetwork)) ||
        !sendAll(clientSocket, filename.data(), filename.size())) {
        cerr << "Metadata transmission failed\n";
        close(clientSocket);
        return;
    }

    ifstream input(filepath, ios::binary);

    if (!input) {
        cerr << "Cannot open file\n";
        close(clientSocket);
        return;
    }

    char buffer[BUFFER_SIZE];
    uint64_t sentTotal = 0;

    while (input) {

        input.read(buffer, BUFFER_SIZE);
        streamsize bytes = input.gcount();

        if (bytes <= 0)
            break;

        if (!sendAll(clientSocket, buffer,
                     static_cast<size_t>(bytes))) {
            cerr << "\nTransmission failed\n";
            close(clientSocket);
            return;
        }

        sentTotal += bytes;

        double progress =
            (sentTotal * 100.0) / fileSize;

        cout << "\rProgress: " << progress << "%"
             << flush;
    }

    input.close();

    if (sentTotal != fileSize) {
        cerr << "\nFile transmission incomplete\n";
        close(clientSocket);
        return;
    }

    cout << "\nWaiting for receiver acknowledgement...\n";

    char response[32]{};
    ssize_t received = recv(clientSocket, response,
                            sizeof(response), 0);

    if (received == 17 &&
        string(response, received) == "TRANSFER_COMPLETE") {
        cout << "File transferred successfully!\n";
    } else {
        cout << "Acknowledgement not received correctly\n";
    }

    close(clientSocket);
}

int main(int argc, char* argv[]) {

    if (argc < 2) {
        cout << "Usage:\n";
        cout << "Receiver: ./transfer server\n";
        cout << "Sender: ./transfer send <IP> <FILE>\n";
        return 0;
    }

    string mode = argv[1];

    if (mode == "server") {
        startServer();
    }
    else if (mode == "send" && argc == 4) {
        sendFile(argv[2], argv[3]);
    }
    else {
        cout << "Invalid command\n";
    }

    return 0;
}
