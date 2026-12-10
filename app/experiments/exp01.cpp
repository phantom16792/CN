// Exp 1: Line coding. Compile: g++ -std=c++17 exp01.cpp -o exp01   Run: ./exp01 10110010
#include <bits/stdc++.h>
using namespace std;
typedef vector<int> V;
V unipolarNRZ(const string&b){V o;for(char c:b)o.push_back(c=='1');return o;}
V polarNRZ(const string&b){V o;for(char c:b)o.push_back(c=='1'?1:-1);return o;}
V nrzI(const string&b){V o;int l=-1;for(char c:b){if(c=='1')l=-l;o.push_back(l);}return o;}          // 1 => transition
V bipolarAMI(const string&b){V o;int last=-1;for(char c:b){if(c=='1'){last=-last;o.push_back(last);}else o.push_back(0);}return o;}
V manchester(const string&b){V o;for(char c:b){if(c=='1'){o.push_back(-1);o.push_back(1);}else{o.push_back(1);o.push_back(-1);}}return o;} // IEEE 802.3
V diffManchester(const string&b){V o;int l=-1;for(char c:b){if(c=='0')l=-l;o.push_back(l);l=-l;o.push_back(l);}return o;}     // 0 => transition at start
void plot(const string&name,const V&lv,bool half){
  V s;for(int l:lv){s.push_back(l);if(!half)s.push_back(l);}
  cout<<"\n"<<name<<"\nLevels: ";for(int l:lv)cout<<l<<' ';cout<<"\n";
  set<int,greater<int>> u(s.begin(),s.end());
  for(int L:u){printf("%+d | ",L);for(int x:s)cout<<(x==L?"##":"  ");cout<<"\n";}
}
int main(int argc,char**argv){
  string b=argc>1?argv[1]:"10110010";cout<<"Input bits: "<<b<<"\n";
  plot("Unipolar NRZ",unipolarNRZ(b),false);plot("Polar NRZ-L",polarNRZ(b),false);
  plot("NRZ-Inverted",nrzI(b),false);plot("Bipolar AMI",bipolarAMI(b),false);
  plot("Manchester",manchester(b),true);plot("Differential Manchester",diffManchester(b),true);
}
