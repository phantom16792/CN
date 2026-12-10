// Exp 4: CRC-16-CCITT. Compile: g++ -std=c++17 exp04.cpp -o exp04
// Local: ./exp04    Wireshark (TCP 5004): ./exp04 server | ./exp04 client [ip] [corrupt]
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
const string POLY="10001000000100001";
string xorS(const string&a,const string&b){string r;for(size_t i=0;i<a.size();i++)r+=(a[i]==b[i]?'0':'1');return r;}
string mod2div(const string&d,const string&p){size_t n=p.size();string tmp=d.substr(0,n);
  for(size_t i=n;i<=d.size();i++){tmp=(tmp[0]=='1')?xorS(tmp,p):xorS(tmp,string(n,'0'));tmp=tmp.substr(1);if(i<d.size())tmp+=d[i];}return tmp;}
string crcEncode(const string&d){return d+mod2div(d+string(POLY.size()-1,'0'),POLY);}
bool crcOK(const string&f){return mod2div(f,POLY).find('1')==string::npos;}
string toBits(const string&t){string s;for(unsigned char c:t)s+=bitset<8>(c).to_string();return s;}
string toText(const string&b){string t;for(size_t i=0;i+8<=b.size();i+=8)t+=char(bitset<8>(b.substr(i,8)).to_ulong());return t;}
int main(int argc,char**argv){string mode=argc>1?argv[1]:"local";
  if(mode=="server"){int l=tcpListen(5004);int c=accept(l,0,0);char buf[65536];ssize_t n=recv(c,buf,sizeof buf-1,0);string f(buf,n);cout<<"Frame: "<<f<<"\n";
    bool ok=crcOK(f);cout<<(ok?"CRC OK":"ERROR DETECTED - frame discarded")<<"\n";if(ok)cout<<"Data: "<<toText(f.substr(0,f.size()-(POLY.size()-1)))<<"\n";
    const char*r=ok?"ACK":"NAK";send(c,r,3,0);close(c);}
  else if(mode=="client"){string ip=argc>2?argv[2]:"127.0.0.1",m;cout<<"Message: ";getline(cin,m);string fr=crcEncode(toBits(m));
    if(argc>3){fr[3]=fr[3]=='0'?'1':'0';cout<<"Corrupted a bit\n";}int s=tcpConnect(ip.c_str(),5004);send(s,fr.c_str(),fr.size(),0);char r[8]={};recv(s,r,7,0);cout<<"Reply: "<<r<<"\n";}
  else{string d;cout<<"Enter binary data [1101011011]: ";getline(cin,d);if(d.empty())d="1101011011";string fr=crcEncode(d);
    cout<<"Transmitted frame: "<<fr<<" | check: "<<crcOK(fr)<<"\n";string bad=fr;bad[2]=bad[2]=='0'?'1':'0';cout<<"Corrupted frame  : "<<bad<<" | check: "<<crcOK(bad)<<"\n";}
}
