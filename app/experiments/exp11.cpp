// Exp 11: TCP calculator server (arithmetic + trigonometry). Compile: g++ -std=c++17 -pthread exp11.cpp -o exp11
// ./exp11 server | ./exp11 client [ip]     Commands: add 2 3 | sub | mul | div | mod | pow ; sin 30 | cos | tan | asin | acos | atan (degrees)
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
const int PORT=5011;const double PI=acos(-1.0);
string calc(const string&line){istringstream in(line);string op;double a=0,b=0;in>>op>>a;in>>b;ostringstream o;o<<setprecision(10);
  if(op=="add")o<<a+b;else if(op=="sub")o<<a-b;else if(op=="mul")o<<a*b;else if(op=="div"){if(b==0)return "Error: divide by zero";o<<a/b;}
  else if(op=="mod"){if(b==0)return "Error: divide by zero";o<<fmod(a,b);}else if(op=="pow")o<<pow(a,b);
  else if(op=="sin")o<<sin(a*PI/180);else if(op=="cos")o<<cos(a*PI/180);else if(op=="tan")o<<tan(a*PI/180);
  else if(op=="asin")o<<asin(a)*180/PI;else if(op=="acos")o<<acos(a)*180/PI;else if(op=="atan")o<<atan(a)*180/PI;else return "Unknown command";return o.str();}
void handle(int c){char b[1024];ssize_t n;while((n=recv(c,b,1023,0))>0){b[n]=0;string q=b;while(!q.empty()&&isspace(q.back()))q.pop_back();string r=calc(q);cout<<q<<" => "<<r<<"\n";send(c,r.c_str(),r.size(),0);}close(c);}
int main(int argc,char**argv){if(argc<2)return 1;
  if(string(argv[1])=="server"){int l=tcpListen(PORT);cout<<"Calculator server on "<<PORT<<"\n";while(true){int c=accept(l,0,0);thread(handle,c).detach();}}
  else{int s=tcpConnect(argc>2?argv[2]:"127.0.0.1",PORT);string q;cout<<"Type e.g. 'add 5 3' or 'sin 30'; 'quit' to exit\n> ";
    while(getline(cin,q)&&q!="quit"){send(s,q.c_str(),q.size(),0);char b[256]={};ssize_t n=recv(s,b,255,0);if(n<=0)break;cout<<"Result: "<<b<<"\n> ";}close(s);}
}
