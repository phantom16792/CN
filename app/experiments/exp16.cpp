// Exp 16: DNS lookup (hostname <-> IP). Compile: g++ -std=c++17 exp16.cpp -o exp16   Run: ./exp16 [name_or_ip]
#include <bits/stdc++.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#include <endian.h>
using namespace std;
void lookup(const string&q){in_addr a4;in6_addr a6;char host[NI_MAXHOST];
  if(inet_pton(AF_INET,q.c_str(),&a4)){sockaddr_in sa{};sa.sin_family=AF_INET;sa.sin_addr=a4;
    if(getnameinfo((sockaddr*)&sa,sizeof sa,host,sizeof host,0,0,NI_NAMEREQD)==0)cout<<q<<" -> "<<host<<"\n";else cout<<"No hostname found for "<<q<<"\n";}
  else if(inet_pton(AF_INET6,q.c_str(),&a6)){sockaddr_in6 sa{};sa.sin6_family=AF_INET6;sa.sin6_addr=a6;
    if(getnameinfo((sockaddr*)&sa,sizeof sa,host,sizeof host,0,0,NI_NAMEREQD)==0)cout<<q<<" -> "<<host<<"\n";else cout<<"No hostname found for "<<q<<"\n";}
  else{addrinfo h{},*r;h.ai_socktype=SOCK_STREAM;int e=getaddrinfo(q.c_str(),0,&h,&r);if(e){cout<<"Lookup failed: "<<gai_strerror(e)<<"\n";return;}
    cout<<q<<" ->\n";for(addrinfo*p=r;p;p=p->ai_next){char ip[INET6_ADDRSTRLEN];void*ad=p->ai_family==AF_INET?(void*)&((sockaddr_in*)p->ai_addr)->sin_addr:(void*)&((sockaddr_in6*)p->ai_addr)->sin6_addr;
      inet_ntop(p->ai_family,ad,ip,sizeof ip);cout<<"   "<<(p->ai_family==AF_INET?"IPv4 ":"IPv6 ")<<ip<<"\n";}freeaddrinfo(r);}}
int main(int argc,char**argv){if(argc>1){lookup(argv[1]);return 0;}string q;cout<<"Enter URL/IP (blank to quit): ";while(getline(cin,q)&&!q.empty()){lookup(q);cout<<"Enter URL/IP (blank to quit): ";}}
