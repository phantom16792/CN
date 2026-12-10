// Exp 12: TCP audio/video file transfer with CRC32 integrity check. Compile: g++ -std=c++17 exp12.cpp -o exp12
// ./exp12 server | ./exp12 client <ip> song.mp3 | ./exp12 client <ip> movie.mp4      Wireshark: tcp.port == 5012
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
const int PORT=5012;
uint32_t crcUpdate(uint32_t c,const char*d,size_t n){for(size_t i=0;i<n;i++){c^=(unsigned char)d[i];for(int k=0;k<8;k++)c=(c>>1)^(0xEDB88320u&-(c&1));}return c;}
int main(int argc,char**argv){if(argc<2)return 1;
  if(string(argv[1])=="server"){int c=accept(tcpListen(PORT),0,0);uint32_t nl;recvAll(c,&nl,4);nl=ntohl(nl);string name(nl,0);recvAll(c,&name[0],nl);
    uint64_t sz;recvAll(c,&sz,8);sz=be64toh(sz);uint32_t crc;recvAll(c,&crc,4);crc=ntohl(crc);
    string out="received_"+name.substr(name.find_last_of('/')+1);ofstream f(out,ios::binary);vector<char> buf(65536);uint64_t got=0;uint32_t h=0xFFFFFFFF;
    while(got<sz){ssize_t r=recv(c,buf.data(),min<uint64_t>(buf.size(),sz-got),0);if(r<=0)break;f.write(buf.data(),r);h=crcUpdate(h,buf.data(),r);got+=r;cout<<"\r"<<got*100/sz<<"%"<<flush;}
    h=~h;cout<<"\nSaved "<<out<<"; integrity "<<(h==crc?"OK":"FAILED")<<"\n";send(c,"DONE",4,0);close(c);}
  else{string ip=argv[2],path=argv[3];ifstream f(path,ios::binary);if(!f){cerr<<"cannot open file\n";return 1;}
    vector<char> buf(65536);uint32_t h=0xFFFFFFFF;uint64_t sz=0;while(f){f.read(buf.data(),buf.size());h=crcUpdate(h,buf.data(),f.gcount());sz+=f.gcount();}h=~h;f.clear();f.seekg(0);
    int s=tcpConnect(ip.c_str(),PORT);string name=path.substr(path.find_last_of('/')+1);uint32_t nl=htonl(name.size()),cr=htonl(h);uint64_t bs=htobe64(sz);
    send(s,&nl,4,0);send(s,name.c_str(),name.size(),0);send(s,&bs,8,0);send(s,&cr,4,0);
    while(f){f.read(buf.data(),buf.size());size_t n=f.gcount(),o=0;while(o<n){ssize_t r=send(s,buf.data()+o,n-o,0);if(r<=0)return 1;o+=r;}}
    char r[8]={};recv(s,r,4,0);cout<<"Server: "<<r<<"\n";close(s);}
}
