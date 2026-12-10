// Exp 7: Selective Repeat over UDP. Compile: g++ -std=c++17 exp07.cpp -o exp07
// ./exp07 receiver      |      ./exp07 sender [ip]       Wireshark: udp.port == 6007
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
const int PORT=6007,N=4;const double LOSS=0.25,RTO=1.0;
bool lost(){return rand()/(double)RAND_MAX<LOSS;}
typedef chrono::steady_clock Clk;
int main(int argc,char**argv){srand(time(0));string mode=argc>1?argv[1]:"receiver";
  if(mode=="sender"){string ip=argc>2?argv[2]:"127.0.0.1";vector<string> msgs;for(int i=0;i<10;i++)msgs.push_back("Packet-"+to_string(i));
    int s=udpSocket(0,0.2);sockaddr_in a=mkaddr(ip.c_str(),PORT);int total=msgs.size(),base=0;set<int> acked;map<int,Clk::time_point> sent;
    while(base<total){for(int i=base;i<min(base+N,total);i++){
        if(!acked.count(i)&&(!sent.count(i)||chrono::duration<double>(Clk::now()-sent[i]).count()>RTO)){
          cout<<(sent.count(i)?"Retransmit ":"Send ")<<i<<"\n";string p=to_string(i)+"|"+msgs[i];
          if(!lost())sendto(s,p.c_str(),p.size(),0,(sockaddr*)&a,sizeof a);else cout<<"  (packet "<<i<<" LOST)\n";sent[i]=Clk::now();}}
      char b[64];ssize_t n=recvfrom(s,b,63,0,0,0);if(n>0){b[n]=0;int ack=atoi(b);acked.insert(ack);cout<<"  ACK "<<ack<<"\n";}
      while(acked.count(base))base++;}
    cout<<"Transfer complete\n";}
  else{int s=udpSocket(PORT,8);int rbase=0;map<int,string> buf;cout<<"Receiver ready\n";
    while(true){char b[1024];sockaddr_in f{};socklen_t fl=sizeof f;ssize_t n=recvfrom(s,b,1023,0,(sockaddr*)&f,&fl);if(n<0)break;b[n]=0;string d=b;size_t k=d.find('|');int seq=stoi(d.substr(0,k));
      if(seq>=rbase-N&&seq<rbase+N){if(!lost()){string a=to_string(seq);sendto(s,a.c_str(),a.size(),0,(sockaddr*)&f,fl);}else cout<<"  ACK "<<seq<<" LOST\n";}
      if(seq>=rbase&&seq<rbase+N){buf[seq]=d.substr(k+1);cout<<"Buffered "<<seq<<"\n";while(buf.count(rbase)){cout<<"Delivered "<<rbase<<": "<<buf[rbase]<<"\n";buf.erase(rbase);rbase++;}}}
    cout<<"Receiver done\n";}
}
