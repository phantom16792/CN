// Exp 19: UDP multithreaded chat. Compile: g++ -std=c++17 -pthread exp19.cpp -o exp19
// ./exp19 server | ./exp19 client <ip> <nickname>      Wireshark: udp.port == 6019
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
const int PORT=6019;
struct Cmp{bool operator()(const sockaddr_in&a,const sockaddr_in&b)const{return make_pair(a.sin_addr.s_addr,a.sin_port)<make_pair(b.sin_addr.s_addr,b.sin_port);}};
map<sockaddr_in,string,Cmp> users;mutex mu;
void work(int s,string msg,sockaddr_in a){string out;{lock_guard<mutex> g(mu);
    if(msg.rfind("JOIN|",0)==0){users[a]=msg.substr(5);out="* "+users[a]+" joined";}
    else if(msg=="LEAVE"){out="* "+users[a]+" left";users.erase(a);}
    else out=(users.count(a)?users[a]:"?")+": "+msg;
    cout<<out<<"\n";for(auto&u:users)if(Cmp()(u.first,a)||Cmp()(a,u.first)){sockaddr_in t=u.first;sendto(s,out.c_str(),out.size(),0,(sockaddr*)&t,sizeof t);}}}
int main(int argc,char**argv){if(argc<2)return 1;
  if(string(argv[1])=="server"){int s=udpSocket(PORT,0);cout<<"UDP chat server on "<<PORT<<"\n";
    while(true){char b[2048];sockaddr_in f{};socklen_t fl=sizeof f;ssize_t n=recvfrom(s,b,2047,0,(sockaddr*)&f,&fl);if(n>0)thread(work,s,string(b,n),f).detach();}}
  else{int s=udpSocket(0,0);sockaddr_in srv=mkaddr(argv[2],PORT);string nick=argc>3?argv[3]:"user",j="JOIN|"+nick;sendto(s,j.c_str(),j.size(),0,(sockaddr*)&srv,sizeof srv);
    thread([s]{char b[2048];ssize_t n;while((n=recvfrom(s,b,2047,0,0,0))>0)cout<<"\r"<<string(b,n)<<"\n> "<<flush;}).detach();
    string m;cout<<"> ";while(getline(cin,m)&&m!="quit"){sendto(s,m.c_str(),m.size(),0,(sockaddr*)&srv,sizeof srv);cout<<"> ";}
    sendto(s,"LEAVE",5,0,(sockaddr*)&srv,sizeof srv);}
}
