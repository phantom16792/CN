// Exp 17: Parse Wireshark .pcap (classic pcap, not pcapng): Ethernet, IP, TCP, UDP.
// Compile: g++ -std=c++17 exp17.cpp -o exp17   Run: ./exp17 capture.pcap [max_packets]
#include <bits/stdc++.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#include <endian.h>
using namespace std;
uint32_t r32(const uint8_t*p,bool le){return le?(p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24):(p[3]|p[2]<<8|p[1]<<16|(uint32_t)p[0]<<24);}
uint16_t be16(const uint8_t*p){return p[0]<<8|p[1];}
uint32_t be32(const uint8_t*p){return (uint32_t)p[0]<<24|p[1]<<16|p[2]<<8|p[3];}
string mac(const uint8_t*p){char b[18];snprintf(b,18,"%02x:%02x:%02x:%02x:%02x:%02x",p[0],p[1],p[2],p[3],p[4],p[5]);return b;}
string ip(const uint8_t*p){char b[16];snprintf(b,16,"%d.%d.%d.%d",p[0],p[1],p[2],p[3]);return b;}
int main(int argc,char**argv){if(argc<2){cout<<"usage: exp17 file.pcap [max]\n";return 1;}
  ifstream f(argv[1],ios::binary);vector<uint8_t> d((istreambuf_iterator<char>(f)),{});int limit=argc>2?atoi(argv[2]):20;
  if(d.size()<24){cerr<<"bad file\n";return 1;}uint32_t m=r32(d.data(),false);bool le;
  if(m==0xa1b2c3d4||m==0xa1b23c4d)le=false;else if(m==0xd4c3b2a1||m==0x4d3cb2a1)le=true;else{cerr<<"Not a classic pcap (re-save as pcap, not pcapng)\n";return 1;}
  size_t off=24;int n=0;
  while(off+16<=d.size()&&n<limit){uint32_t incl=r32(&d[off+8],le);const uint8_t*p=&d[off+16];off+=16+incl;n++;if(incl<14)continue;
    printf("\n=== Packet %d (%u bytes) ===\n",n,incl);uint16_t et=be16(p+12);printf("[Ethernet] dst=%s src=%s type=0x%04x\n",mac(p).c_str(),mac(p+6).c_str(),et);
    if(et!=0x0800){cout<<"  (non-IPv4 payload: ARP/IPv6/other)\n";continue;}
    const uint8_t*q=p+14;int ihl=(q[0]&0xF)*4;uint16_t ff=be16(q+6);
    printf("[IPv4] ver=%d ihl=%d tos=%d len=%d id=%d flags=%d frag=%d ttl=%d proto=%d cksum=0x%04x %s -> %s\n",q[0]>>4,ihl,q[1],be16(q+2),be16(q+4),ff>>13,ff&0x1FFF,q[8],q[9],be16(q+10),ip(q+12).c_str(),ip(q+16).c_str());
    const uint8_t*t=q+ihl;
    if(q[9]==6){uint16_t of=be16(t+12);string fl;const char*nm[]={"FIN","SYN","RST","PSH","ACK","URG"};for(int i=0;i<6;i++)if(of&(1<<i))fl+=string(nm[i])+" ";
      printf("[TCP] %d -> %d seq=%u ack=%u hdrlen=%d flags=%swin=%d cksum=0x%04x\n",be16(t),be16(t+2),be32(t+4),be32(t+8),(of>>12)*4,fl.c_str(),be16(t+14),be16(t+16));}
    else if(q[9]==17)printf("[UDP] %d -> %d len=%d cksum=0x%04x\n",be16(t),be16(t+2),be16(t+4),be16(t+6));
    else printf("[Other protocol %d] (1 = ICMP)\n",q[9]);}
}
