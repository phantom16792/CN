// Exp 3: Hamming(7,4) for 8-bit ASCII. Compile: g++ -std=c++17 exp03.cpp -o exp03
// Local demo: ./exp03     Wireshark (TCP 5003): ./exp03 server   |   ./exp03 client [ip] [flip]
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
string enc4(int d1,int d2,int d3,int d4){int c[7]={d1^d2^d4,d1^d3^d4,d1,d2^d3^d4,d2,d3,d4};string s;for(int x:c)s+=char('0'+x);return s;}
string dec7(const string&c,int&pos){int b[7];for(int i=0;i<7;i++)b[i]=c[i]-'0';
  int s1=b[0]^b[2]^b[4]^b[6],s2=b[1]^b[2]^b[5]^b[6],s3=b[3]^b[4]^b[5]^b[6];pos=s1+2*s2+4*s3;if(pos)b[pos-1]^=1;
  string d;for(int i:{2,4,5,6})d+=char('0'+b[i]);return d;}
string encodeText(const string&t){string o;for(unsigned char ch:t){string bits=bitset<8>(ch).to_string();for(int h=0;h<2;h++){string n=bits.substr(h*4,4);o+=enc4(n[0]-'0',n[1]-'0',n[2]-'0',n[3]-'0');}}return o;}
string decodeBits(const string&s,vector<pair<int,int>>&errs){string t;for(size_t i=0;i+14<=s.size();i+=14){int p1,p2;string hi=dec7(s.substr(i,7),p1),lo=dec7(s.substr(i+7,7),p2);
  if(p1)errs.push_back({(int)i/14,p1});if(p2)errs.push_back({(int)i/14,p2+7});t+=char(bitset<8>(hi+lo).to_ulong());}return t;}
string flipBit(string s,int k=5){s[k]=s[k]=='0'?'1':'0';return s;}
int main(int argc,char**argv){
  string mode=argc>1?argv[1]:"local";
  if(mode=="server"){int l=tcpListen(5003);cout<<"Waiting...\n";int c=accept(l,0,0);char buf[65536];ssize_t n=recv(c,buf,sizeof buf-1,0);string d(buf,n);
    cout<<"Received: "<<d<<"\n";vector<pair<int,int>> e;cout<<"Corrected text: "<<decodeBits(d,e)<<"\nErrors (char,bit): ";for(auto&p:e)cout<<"("<<p.first<<","<<p.second<<") ";cout<<"\n";close(c);}
  else if(mode=="client"){string ip=argc>2?argv[2]:"127.0.0.1",msg;cout<<"Message: ";getline(cin,msg);string code=encodeText(msg);
    if(argc>3&&string(argv[3])=="flip"){code=flipBit(code);cout<<"Injected 1-bit error\n";}
    int s=tcpConnect(ip.c_str(),5003);send(s,code.c_str(),code.size(),0);cout<<"Sent: "<<code<<"\n";close(s);}
  else{string t;cout<<"Enter text: ";getline(cin,t);if(t.empty())t="Hi";string code=encodeText(t);cout<<"Codeword: "<<code<<"\n";
    string bad=flipBit(code);cout<<"Corrupted: "<<bad<<"\n";vector<pair<int,int>> e;cout<<"Decoded: "<<decodeBits(bad,e)<<"\nErrors (char,bit): ";for(auto&p:e)cout<<"("<<p.first<<","<<p.second<<") ";cout<<"\n";}
}
