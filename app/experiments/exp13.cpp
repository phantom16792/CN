// Exp 13: UDP file transfer (script/text/audio/video) with stop-and-wait. Compile: g++ -std=c++17 exp13.cpp -o exp13
// ./exp13 receiver | ./exp13 sender <ip> <file>   (run once per file)      Wireshark: udp.port == 6013
#include <bits/stdc++.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#include <endian.h>
using namespace std;
static sockaddr_in mkaddr(const char*ip,int port){sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);inet_pton(AF_INET,ip,&a.sin_addr);return a;}
static int tcpListen(int port){int s=socket(AF_INET,SOCK_STREAM,0),o=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&o,sizeof o);sockaddr_in a=mkaddr("0.0.0.0",port);if(bind(s,(sockaddr*)&a,sizeof a)<0){perror("bind");exit(1);}listen(s,10);return s;}
static int tcpConnect(const char*ip,int port){int s=socket(AF_INET,SOCK_STREAM,0);sockaddr_in a=mkaddr(ip,port);if(connect(s,(sockaddr*)&a,sizeof a)<0){perror("connect");exit(1);}return s;}
static int udpSocket(int port,double timeoutSec){int s=socket(AF_INET,SOCK_DGRAM,0);if(port){sockaddr_in a=mkaddr("0.0.0.0",port);if(bind(s,(sockaddr*)&a,sizeof a)<0){perror("bind");exit(1);}}if(timeoutSec>0){timeval tv{(time_t)timeoutSec,(suseconds_t)((timeoutSec-(int)timeoutSec)*1e6)};setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);}return s;}
static bool recvAll(int s,void*buf,size_t n){char*p=(char*)buf;while(n){ssize_t r=recv(s,p,n,0);if(r<=0)return false;p+=r;n-=r;}return true;}
const int PORT=6013,CHUNK=1024;
int main(int argc,char**argv){if(argc<2)return 1;
  if(string(argv[1])=="sender"){string ip=argv[2],path=argv[3];ifstream f(path,ios::binary);if(!f){cerr<<"cannot open file\n";return 1;}
    int s=udpSocket(0,1);sockaddr_in a=mkaddr(ip.c_str(),PORT);
    auto send1=[&](char t,uint32_t seq,const char*p,size_t n){string pkt(1,t);uint32_t q=htonl(seq);pkt.append((char*)&q,4);pkt.append(p,n);
      while(true){sendto(s,pkt.data(),pkt.size(),0,(sockaddr*)&a,sizeof a);uint32_t ack;ssize_t r=recvfrom(s,&ack,4,0,0,0);if(r==4&&ntohl(ack)==seq)return;cout<<"timeout, resend "<<seq<<"\n";}};
    string name=path.substr(path.find_last_of('/')+1);send1('N',0,name.c_str(),name.size());uint32_t seq=1;char buf[CHUNK];
    while(f){f.read(buf,CHUNK);if(f.gcount())send1('D',seq++,buf,f.gcount());}send1('E',seq,"",0);cout<<"Sent "<<path<<" in "<<seq<<" packets\n";}
  else{int s=udpSocket(PORT,0);ofstream f;long last=-1;cout<<"Receiver ready\n";
    while(true){char b[CHUNK+16];sockaddr_in from{};socklen_t fl=sizeof from;ssize_t n=recvfrom(s,b,sizeof b,0,(sockaddr*)&from,&fl);if(n<5)continue;
      char t=b[0];uint32_t q;memcpy(&q,b+1,4);uint32_t seq=ntohl(q);
      if((long)seq!=last){if(t=='N'){string nm(b+5,n-5);f.open("received_"+nm,ios::binary);cout<<"Receiving "<<nm<<"\n";}
        else if(t=='D')f.write(b+5,n-5);else if(t=='E'){f.close();cout<<"File complete\n";sendto(s,&q,4,0,(sockaddr*)&from,fl);last=-1;continue;}last=seq;}
      sendto(s,&q,4,0,(sockaddr*)&from,fl);}}
}
