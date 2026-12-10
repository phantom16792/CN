
#include <iostream>
#include <string>
#include <cstring>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

// Forward DNS: Hostname -> IP address
void forwardLookup(const string& hostname) {
    struct addrinfo hints{}, *result;

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int status = getaddrinfo(hostname.c_str(), nullptr, &hints, &result);

    if (status != 0) {
        cout << "DNS lookup failed: "
             << gai_strerror(status) << endl;
        return;
    }

    cout << "\nIP addresses for " << hostname << ":\n";

    for (struct addrinfo* p = result; p != nullptr; p = p->ai_next) {
        char ip[INET6_ADDRSTRLEN];

        void* address;

        if (p->ai_family == AF_INET) {
            address = &((struct sockaddr_in*)p->ai_addr)->sin_addr;
        }
        else if (p->ai_family == AF_INET6) {
            address = &((struct sockaddr_in6*)p->ai_addr)->sin6_addr;
        }
        else {
            continue;
        }

        inet_ntop(p->ai_family, address, ip, sizeof(ip));

        cout << ip << endl;
    }

    freeaddrinfo(result);
}

// Reverse DNS: IP address -> Hostname
void reverseLookup(const string& ip) {
    struct sockaddr_storage address{};
    socklen_t addressLength;
    int family;

    // Check IPv4
    struct sockaddr_in* ipv4 =
        (struct sockaddr_in*)&address;

    if (inet_pton(AF_INET, ip.c_str(), &ipv4->sin_addr) == 1) {
        family = AF_INET;
        ipv4->sin_family = AF_INET;
        addressLength = sizeof(struct sockaddr_in);
    }
    // Check IPv6
    else {
        struct sockaddr_in6* ipv6 =
            (struct sockaddr_in6*)&address;

        if (inet_pton(AF_INET6, ip.c_str(), &ipv6->sin6_addr) == 1) {
            family = AF_INET6;
            ipv6->sin6_family = AF_INET6;
            addressLength = sizeof(struct sockaddr_in6);
        }
        else {
            cout << "Invalid IP address!" << endl;
            return;
        }
    }

    char hostname[NI_MAXHOST];

    int status = getnameinfo(
        (struct sockaddr*)&address,
        addressLength,
        hostname,
        sizeof(hostname),
        nullptr,
        0,
        NI_NAMEREQD
    );

    if (status != 0) {
        cout << "Reverse DNS lookup failed: "
             << gai_strerror(status) << endl;
        return;
    }

    cout << "\nHostname for " << ip
         << " is: " << hostname << endl;
}

int main() {
    int choice;
    string input;

    cout << "===== DNS LOOKUP PROGRAM =====\n";
    cout << "1. Hostname/URL to IP Address\n";
    cout << "2. IP Address to Hostname/URL\n";
    cout << "Enter your choice: ";
    cin >> choice;

    cout << "Enter hostname or IP address: ";
    cin >> input;

    if (choice == 1) {
        forwardLookup(input);
    }
    else if (choice == 2) {
        reverseLookup(input);
    }
    else {
        cout << "Invalid choice!" << endl;
    }

    return 0;
}
