// Exp 10: TCP sockets - Hello + File transfer. Compile: g++ -std=c++17 exp10.cpp -o exp10
//  ./exp10 hello server | ./exp10 hello client [ip]
//  ./exp10 file server  | ./exp10 file client [ip] <path>      Wireshark: tcp.port == 5010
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
const int PORT=5010;
int main(int argc,char**argv){if(argc<3){cout<<"usage: exp10 hello|file server|client [ip] [path]\n";return 1;}
  string kind=argv[1],role=argv[2],ip=argc>3?argv[3]:"127.0.0.1";
  if(kind=="hello"){
    if(role=="server"){int c=accept(tcpListen(PORT),0,0);char b[1024]={};recv(c,b,1023,0);cout<<"Client says: "<<b<<"\n";const char*m="Hello Client, this is Server!";send(c,m,strlen(m),0);close(c);}
    else{int s=tcpConnect(ip.c_str(),PORT);const char*m="Hello Server, this is Client!";send(s,m,strlen(m),0);char b[1024]={};recv(s,b,1023,0);cout<<"Server says: "<<b<<"\n";close(s);}}
  else if(role=="server"){int c=accept(tcpListen(PORT),0,0);uint32_t nl;recvAll(c,&nl,4);nl=ntohl(nl);string name(nl,0);recvAll(c,&name[0],nl);uint64_t sz;recvAll(c,&sz,8);sz=be64toh(sz);
    string out="received_"+name.substr(name.find_last_of('/')+1);ofstream f(out,ios::binary);vector<char> buf(4096);uint64_t got=0;
    while(got<sz){ssize_t r=recv(c,buf.data(),min<uint64_t>(buf.size(),sz-got),0);if(r<=0)break;f.write(buf.data(),r);got+=r;}
    cout<<"Saved "<<out<<" ("<<got<<" bytes)\n";send(c,"OK",2,0);close(c);}
  else{string path=argv[argc-1];ifstream f(path,ios::binary);if(!f){cerr<<"cannot open file\n";return 1;}f.seekg(0,ios::end);uint64_t sz=f.tellg();f.seekg(0);
    int s=tcpConnect(ip.c_str(),PORT);string name=path.substr(path.find_last_of('/')+1);uint32_t nl=htonl(name.size());uint64_t bs=htobe64(sz);
    send(s,&nl,4,0);send(s,name.c_str(),name.size(),0);send(s,&bs,8,0);vector<char> buf(4096);
    while(f){f.read(buf.data(),buf.size());if(f.gcount())send(s,buf.data(),f.gcount(),0);}
    char r[4]={};recv(s,r,2,0);cout<<"Server reply: "<<r<<"\n";close(s);}
}
