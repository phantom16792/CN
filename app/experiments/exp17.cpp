
#include <iostream>
#include <iomanip>
#include <cstring>
#include <cstdlib>
#include <cstdint>

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/ethernet.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>

using namespace std;

void analyzePacket(unsigned char* buffer, int size) {

    // Ethernet Header
    if (size < (int)sizeof(struct ethhdr)) {
        return;
    }

    struct ethhdr* eth = (struct ethhdr*)buffer;

    cout << "\n====================================\n";
    cout << "       PACKET ANALYSIS\n";
    cout << "====================================\n";

    cout << "\n[ Ethernet Header ]\n";

    cout << "Source MAC      : ";
    for (int i = 0; i < 6; i++) {
        cout << hex << setfill('0') << setw(2)
             << (int)eth->h_source[i];
        if (i != 5) cout << ":";
    }

    cout << "\nDestination MAC : ";
    for (int i = 0; i < 6; i++) {
        cout << hex << setfill('0') << setw(2)
             << (int)eth->h_dest[i];
        if (i != 5) cout << ":";
    }

    cout << dec << "\n";

    unsigned short protocol = ntohs(eth->h_proto);

    cout << "EtherType       : 0x"
         << hex << protocol << dec << "\n";

    // Check IPv4
    if (protocol != ETH_P_IP) {
        cout << "Non-IPv4 packet\n";
        return;
    }

    int ethernetHeaderLength = sizeof(struct ethhdr);

    if (size < ethernetHeaderLength + (int)sizeof(struct iphdr)) {
        return;
    }

    // IP Header
    struct iphdr* ip =
        (struct iphdr*)(buffer + ethernetHeaderLength);

    int ipHeaderLength = ip->ihl * 4;

    if (ipHeaderLength < 20 ||
        size < ethernetHeaderLength + ipHeaderLength) {
        return;
    }

    char sourceIP[INET_ADDRSTRLEN];
    char destinationIP[INET_ADDRSTRLEN];

    inet_ntop(AF_INET, &ip->saddr,
              sourceIP, sizeof(sourceIP));

    inet_ntop(AF_INET, &ip->daddr,
              destinationIP, sizeof(destinationIP));

    cout << "\n[ IP Header ]\n";
    cout << "Version         : " << (int)ip->version << "\n";
    cout << "Header Length   : " << ipHeaderLength << " bytes\n";
    cout << "Total Length    : " << ntohs(ip->tot_len) << " bytes\n";
    cout << "TTL             : " << (int)ip->ttl << "\n";
    cout << "Protocol        : " << (int)ip->protocol << "\n";
    cout << "Source IP       : " << sourceIP << "\n";
    cout << "Destination IP  : " << destinationIP << "\n";

    // Locate transport layer header
    unsigned char* transport =
        buffer + ethernetHeaderLength + ipHeaderLength;

    int transportLength =
        size - ethernetHeaderLength - ipHeaderLength;

    // TCP Header
    if (ip->protocol == IPPROTO_TCP) {

        if (transportLength < (int)sizeof(struct tcphdr)) {
            return;
        }

        struct tcphdr* tcp = (struct tcphdr*)transport;

        cout << "\n[ TCP Header ]\n";
        cout << "Source Port     : " << ntohs(tcp->source) << "\n";
        cout << "Destination Port: " << ntohs(tcp->dest) << "\n";
        cout << "Sequence Number : " << ntohl(tcp->seq) << "\n";
        cout << "Acknowledgment  : " << ntohl(tcp->ack_seq) << "\n";
        cout << "Header Length   : " << (int)tcp->doff * 4 << " bytes\n";

        cout << "Flags           : ";
        if (tcp->syn) cout << "SYN ";
        if (tcp->ack) cout << "ACK ";
        if (tcp->fin) cout << "FIN ";
        if (tcp->rst) cout << "RST ";
        if (tcp->psh) cout << "PSH ";
        if (tcp->urg) cout << "URG ";
        cout << "\n";
    }

    // UDP Header
    else if (ip->protocol == IPPROTO_UDP) {

        if (transportLength < (int)sizeof(struct udphdr)) {
            return;
        }

        struct udphdr* udp = (struct udphdr*)transport;

        cout << "\n[ UDP Header ]\n";
        cout << "Source Port     : " << ntohs(udp->source) << "\n";
        cout << "Destination Port: " << ntohs(udp->dest) << "\n";
        cout << "UDP Length      : " << ntohs(udp->len) << " bytes\n";
        cout << "UDP Checksum    : 0x"
             << hex << ntohs(udp->check) << dec << "\n";
    }

    else {
        cout << "\nOther IP Protocol\n";
    }

    cout << "\n====================================\n";
}

int main() {

    int rawSocket;

    unsigned char buffer[65536];

    // Create raw socket
    rawSocket = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));

    if (rawSocket < 0) {
        cerr << "Socket creation failed. Run using sudo.\n";
        return 1;
    }

    cout << "====================================\n";
    cout << "      NETWORK PACKET ANALYZER\n";
    cout << "====================================\n";
    cout << "Capturing Ethernet packets...\n";
    cout << "Press Ctrl+C to stop.\n";

    while (true) {

        int packetSize = recvfrom(
            rawSocket,
            buffer,
            sizeof(buffer),
            0,
            nullptr,
            nullptr
        );

        if (packetSize < 0) {
            perror("Packet receiving failed");
            break;
        }

        analyzePacket(buffer, packetSize);
    }

    close(rawSocket);

    return 0;
}
