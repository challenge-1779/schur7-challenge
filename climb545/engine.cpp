#include <iostream>
#include <fstream>
#include <chrono>
#include <numeric>
#include <string>
#include <vector>
#include <algorithm>
#include <array>
#include <random>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <ctime>
#include <cadical.hpp>
using namespace std;
using Clock=chrono::steady_clock;
time_t endtime=0;
bool stop(){return !access("STOP",F_OK)||(endtime&&time(nullptr)>=endtime);}
void victory(string w,int k){
 if((k==6&&w.size()>=546)||(k==7&&w.size()>=1779)){
  int fd=open("STOP",O_WRONLY|O_CREAT|O_EXCL,0644);
  if(fd!=-1){
   string p=string(getenv("OUT")?getenv("OUT"):".")+"/WIN.txt";
   ofstream a(p);a<<w<<endl;a.close();
   write(fd,w.c_str(),w.size());close(fd);
   if(system("python3 -B validate.py"))abort();
  }
  exit(0);
 }
}
struct Timer:CaDiCaL::Terminator{
 Clock::time_point start=Clock::now();double limit;
 double sec(){return chrono::duration<double>(Clock::now()-start).count();}
 bool terminate()override{return sec()>=limit||stop();}
};
struct Repair {
 int n,k,val=0;vector<int>C;
 vector<array<int,7>>costs;
 mt19937 rnd;
 void setup(const string&s,int K){
  k=K;n=s.size();val=0;C.resize(n+1);costs.assign(n+1,{});
  array<vector<int>,7>G;
  for(int x=1;x<=n;x++){C[x]=s[x-1]-48;G[C[x]].push_back(x);}
  for(int x=1;2*x<=n;x++){
   costs[2*x][C[x]]++;costs[x][C[2*x]]++;val+=C[x]==C[2*x];
  }
  for(int c=0;c<k;c++){
   auto &g=G[c];
   for(int j=1;j<(int)g.size();j++){
    int y=g[j];
    for(int p=0;p<j;p++){
     int x=g[p];
     if(x+y<=n){costs[x+y][c]++;val+=C[x+y]==c;}
     if(2*x!=y)costs[y-x][c]++;
    }
   }
  }
 }
 void update(int x,int c,int add){
  auto edge=[&](int a,int b){
   if(C[b]==c)costs[a][c]+=add;
   if(C[a]==c)costs[b][c]+=add;
  };
  if(2*x<=n)costs[2*x][c]+=add;
  if(x%2==0)costs[x/2][c]+=add;
  for(int a=1;a<=n-x;a++)if(a!=x)edge(a,x+a);
  for(int a=1;a*2<x;a++)edge(a,x-a);
 }
 void setc(int x,int c){
  int b=C[x];if(c==b)return;
  val-=costs[x][b];update(x,b,-1);
  C[x]=c;update(x,c,1);val+=costs[x][c];
 }
 string get(){
  string s(n,'0');for(int i=1;i<=n;i++)s[i-1]+=C[i];return s;
 }
 int check(){
  int e=0;for(int i=1;i<=n;i++)for(int j=i;j+i<=n;j++)e+=(C[i]==C[j]&&C[j]==C[j+i]);return e;
 }
 string go(const string&s,int K,int steps,int seed,int opt,int pins,int &before,int &low){
  setup(s,K);rnd.seed(seed);
  low=before=val;string W=s;
  int it=0,stuck=0;vector<int>tab(n+1);
  while(low&&it<steps){
   if(!(it%1024)&&stop())exit(0);
   it++;stuck++;
   int bx=-1,bc=-1,bestD=100000,ways=0;
   bool noisy=(rnd()%100)<(opt?21:9);
   bool unstick=stuck%19==0;
   int pick=1+rnd()%n;
   for(int x=1;x<=n;x++){
    int i=x+pick;if(i>n)i-=n;
    int bad=costs[i][C[i]];
    if((!bad&&!unstick)||(tab[i]>=it&&!noisy))continue;
    int cap=k-(pins&&(i==pins||i==n+1-pins));
    for(int c=0;c<cap;c++)if(c!=C[i]){
     int d=costs[i][c]-bad;
     int price=d*10+(noisy?int(rnd()%(opt?100:51)):0);
     if(price<bestD){ways=0;bestD=price;}
     if(price==bestD&&rnd()%++ways==0){bx=i;bc=c;}
    }
    if(noisy&&bx>0)break;
   }
   if(bx>0){setc(bx,bc);tab[bx]=it+1+rnd()%((opt?10:4)+min(val,10));}
   if(val<low){low=val;W=get();stuck=0;assert(low>=0);}
   if(stuck>250+(opt?1900:0)||val>low+35+(opt?20:0)){
    for(int i=1;i<=n;i++)setc(i,W[i-1]-'0');
    fill(tab.begin(),tab.end(),0);assert(val==low);stuck=0;
    if(rnd()%2==0)for(int z=0;z<3;z++){
     int i=1+rnd()%n,c=rnd()%k;
     if(pins&&(i==pins||i==n+1-pins)&&c==k-1)continue;
     if(costs[i][c]<=6)setc(i,c);
    }
   }
  }
  if(!low){assert(!check());victory(W,k);}
  return W;
 }
};
string pattern(const string&u,int n,int r,int L,int R,int pin){
 int M=u.size()+1;
 string p;for(int i=1;i<M;i++)p+=u[(i*r)%M-1];
 char c=*max_element(p.begin(),p.end())+1;
 string a=p+c+p.substr(0,L),b=p+c+p.substr(0,R);
 reverse(b.begin(),b.end());string h=a+string(n-a.size()-b.size(),c)+b;
 if(pin){
  int q=n+1-3*M;assert(q>0&&q<M);
  h[2*M-1]=h[n-2*M]=p[q-1];
 }
 return h;
}
#ifndef LIBRARY
int main(int argc,char**argv){
 if(getenv("ENDTIME"))endtime=atol(getenv("ENDTIME"));
 ios::sync_with_stdio(false);cin.tie(nullptr);
 string id,u;int n,r,L,R,pin,steps,seed,opt,save;
 Repair a;
 while(cin>>id>>u>>n>>r>>L>>R>>pin>>steps>>seed>>opt>>save){
  if(stop())return 0;
  string h=r?pattern(u,n,r,L,R,pin):u;
  assert((int)h.size()==n);
  int k=*max_element(h.begin(),h.end())-47;
  int st,lo;auto w=a.go(h,k,steps,seed,opt,pin,st,lo);
  cout<<id<<' '<<n<<' '<<r<<' '<<L<<' '<<R<<' '<<pin<<' '<<steps<<' '<<seed<<' '<<opt<<' '<<st<<' '<<lo<<' '<<(lo<=save?w:"-")<<'\n';
 }
}
#endif
