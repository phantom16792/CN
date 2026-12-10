// Exp 18: TCP multithreaded chat. Compile: g++ -std=c++17 -pthread exp18.cpp -o exp18
// ./exp18 server | ./exp18 client <ip> <nickname>      Wireshark: tcp.port == 5018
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
const int PORT=5018;map<int,string> clients;mutex mu;
void broadcast(const string&m,int skip=-1){lock_guard<mutex> g(mu);for(auto&c:clients)if(c.first!=skip)send(c.first,m.c_str(),m.size(),MSG_NOSIGNAL);}
void handle(int c){char b[1024];ssize_t n=recv(c,b,1023,0);if(n<=0){close(c);return;}string name(b,n);{lock_guard<mutex> g(mu);clients[c]=name;}
  cout<<name<<" joined\n";broadcast("* "+name+" joined",c);
  while((n=recv(c,b,1023,0))>0)broadcast(name+": "+string(b,n),c);
  {lock_guard<mutex> g(mu);clients.erase(c);}broadcast("* "+name+" left");cout<<name<<" left\n";close(c);}
int main(int argc,char**argv){if(argc<2)return 1;
  if(string(argv[1])=="server"){int l=tcpListen(PORT);cout<<"Chat server on "<<PORT<<"\n";while(true){int c=accept(l,0,0);thread(handle,c).detach();}}
  else{int s=tcpConnect(argv[2],PORT);string nick=argc>3?argv[3]:"user";send(s,nick.c_str(),nick.size(),0);
    thread([s]{char b[1024];ssize_t n;while((n=recv(s,b,1023,0))>0){cout<<"\r"<<string(b,n)<<"\n> "<<flush;}exit(0);}).detach();
    string m;cout<<"> ";while(getline(cin,m)&&m!="quit"){send(s,m.c_str(),m.size(),0);cout<<"> ";}close(s);}
}
