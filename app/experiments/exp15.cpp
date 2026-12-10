// Exp 15: Subnetting calculator (FLSM + VLSM). Compile: g++ -std=c++17 exp15.cpp -o exp15
// ./exp15 192.168.10.0/24 4       |       ./exp15 vlsm 192.168.10.0/24 100 50 25 10
#include <bits/stdc++.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#include <endian.h>
using namespace std;
uint32_t parseIP(const string&s){in_addr a;inet_pton(AF_INET,s.c_str(),&a);return ntohl(a.s_addr);}
string ipStr(uint32_t x){in_addr a;a.s_addr=htonl(x);char b[16];inet_ntop(AF_INET,&a,b,16);return b;}
void split(const string&cidr,uint32_t&base,int&p){size_t k=cidr.find('/');p=stoi(cidr.substr(k+1));uint32_t m=p?0xFFFFFFFFu<<(32-p):0;base=parseIP(cidr.substr(0,k))&m;}
void flsm(const string&cidr,int n){uint32_t base;int p;split(cidr,base,p);int bits=ceil(log2(n)),np=p+bits;uint32_t size=1u<<(32-np),mask=0xFFFFFFFFu<<(32-np);
  cout<<"Network "<<cidr<<" -> "<<(1<<bits)<<" subnets, new prefix /"<<np<<", mask "<<ipStr(mask)<<"\n";
  printf("%-18s%-16s%-16s%-16s%s\n","Subnet","First host","Last host","Broadcast","Hosts");
  for(int i=0;i<(1<<bits);i++){uint32_t net=base+i*size;printf("%-18s%-16s%-16s%-16s%u\n",(ipStr(net)+"/"+to_string(np)).c_str(),ipStr(net+1).c_str(),ipStr(net+size-2).c_str(),ipStr(net+size-1).c_str(),size-2);}}
void vlsm(const string&cidr,vector<int> h){uint32_t cur;int p;split(cidr,cur,p);sort(h.rbegin(),h.rend());
  for(int need:h){int bits=ceil(log2(need+2));uint32_t size=1u<<bits;int np=32-bits;uint32_t mask=0xFFFFFFFFu<<bits;
    printf("Need %-5d -> %s/%d mask %s range %s - %s bcast %s\n",need,ipStr(cur).c_str(),np,ipStr(mask).c_str(),ipStr(cur+1).c_str(),ipStr(cur+size-2).c_str(),ipStr(cur+size-1).c_str());cur+=size;}}
int main(int argc,char**argv){
  if(argc>1&&string(argv[1])=="vlsm"){vector<int> h;for(int i=3;i<argc;i++)h.push_back(atoi(argv[i]));vlsm(argv[2],h);}
  else flsm(argc>1?argv[1]:"192.168.10.0/24",argc>2?atoi(argv[2]):4);
  cout<<"\nPACKET TRACER STEPS: 1) 2 routers + 2 switches + 4 PCs. 2) Assign one subnet per LAN; router interface = first host.\n"
        "3) PCs: IP from range, mask, gateway = router interface. 4) Static route: ip route <net> <mask> <next-hop>\n5) ping across subnets; 'show ip route'; use Simulation mode.\n";
}
