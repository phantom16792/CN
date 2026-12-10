// Exp 5: One-bit sliding window (Stop-and-Wait ARQ) over UDP. Compile: g++ -std=c++17 exp05.cpp -o exp05
// ./exp05 receiver      |      ./exp05 sender [ip]       Wireshark: udp.port == 6005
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
const int PORT=6005;const double LOSS=0.3;
bool lost(){return rand()/(double)RAND_MAX<LOSS;}
int main(int argc,char**argv){srand(time(0));string mode=argc>1?argv[1]:"receiver";
  vector<string> msgs={"Frame-A","Frame-B","Frame-C","Frame-D","Frame-E"};
  if(mode=="sender"){string ip=argc>2?argv[2]:"127.0.0.1";int s=udpSocket(0,1);sockaddr_in a=mkaddr(ip.c_str(),PORT);int seq=0;
    for(auto&m:msgs){while(true){string p=to_string(seq)+"|"+m;
        if(!lost()){sendto(s,p.c_str(),p.size(),0,(sockaddr*)&a,sizeof a);cout<<"Sent seq="<<seq<<" '"<<m<<"'\n";}else cout<<"Frame seq="<<seq<<" LOST in transit\n";
        char b[64];ssize_t n=recvfrom(s,b,63,0,0,0);if(n<0){cout<<"  Timeout -> retransmit\n";continue;}b[n]=0;int ack=atoi(b);cout<<"  ACK "<<ack<<" received\n";if(ack==seq)break;}
      seq^=1;}
    for(int i=0;i<3;i++)sendto(s,"END",3,0,(sockaddr*)&a,sizeof a);cout<<"All frames delivered\n";}
  else{int s=udpSocket(PORT,15);int exp=0;cout<<"Receiver ready\n";
    while(true){char b[1024];sockaddr_in f{};socklen_t fl=sizeof f;ssize_t n=recvfrom(s,b,1023,0,(sockaddr*)&f,&fl);if(n<0)break;b[n]=0;string d=b;if(d=="END")break;
      size_t k=d.find('|');int seq=stoi(d.substr(0,k));string m=d.substr(k+1);
      if(seq==exp){cout<<"Delivered '"<<m<<"' (seq "<<seq<<")\n";exp^=1;}else cout<<"Duplicate seq "<<seq<<" discarded\n";
      if(!lost()){string a=to_string(seq);sendto(s,a.c_str(),a.size(),0,(sockaddr*)&f,fl);}else cout<<"  ACK LOST\n";}
    cout<<"Receiver done\n";}
}
