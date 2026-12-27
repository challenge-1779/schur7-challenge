#include "bands.h"
#include <random>
struct Repair {
 int n,k;vector<int> C;vector<array<int,7>> costs;vector<int> mask;
 int val=0;mt19937 rnd;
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
  if(b>=0){val-=costs[x][b];update(x,b,-1);}
  C[x]=c;update(x,c,1);val+=costs[x][c];
 }
 string get(){
  string s;for(int i=1;i<=n;i++)s+='0'+C[i];return s;
 }
 int check(){
  int e=0;for(int i=1;i<=n;i++)for(int j=i;j+i<=n;j++)e+=(C[i]==C[j]&&C[j]==C[j+i]);return e;
 }
 void solve(string s,Plan B,double sec,int seed,string tag,int tune){
  rnd.seed(seed);n=s.size();k=B.size();C.assign(n+1,-1);mask.resize(n+1);costs.resize(n+1);
  for(int i=1;i<=n;i++){
   mask[i]=dom(B,i);if(i==1074||i==n-1073)mask[i]&=63;assert(mask[i]);int c=s[i-1]-'0';if(!(mask[i]>>c&1))c=__builtin_ctz(mask[i]);setc(i,c);
  }
  assert(val==check());int best=val;string W=get();int start=best;string restart=W;int hold=val;
  auto begin=Clock::now();int it=0,stuck=0;vector<int>tab(n+1);
  auto time=[&](){return chrono::duration<double>(Clock::now()-begin).count();};
  while(best&&it<sec&&!stop()){
   it++;stuck++;
   int bx=-1,bc=-1,bestD=100000,ways=0;
   bool noisy=(rnd()%100)<(tune?17:10);
   bool unstick=stuck%19==0;
   int pick=1+rnd()%n;
   for(int x=1;x<=n;x++){
    int i=x+pick;if(i>n)i-=n;
    int bad=costs[i][C[i]];
    if(!bad&&!unstick)continue;
    if(tab[i]>=it&&!noisy)continue;
    for(int m=mask[i]&~(1<<C[i]);m;m&=m-1){
     int c=__builtin_ctz(m);
     int d=costs[i][c]-bad;
     int price=d*10+(noisy?int(rnd()%(tune?115:47)):0);
     if(price<bestD){ways=0;bestD=price;}
     if(price==bestD&&rnd()%++ways==0){bx=i;bc=c;}
    }
    if(noisy&&bx>0)break;
   }
   if(bx>0){setc(bx,bc);tab[bx]=it+1+rnd()%((tune?10:4)+min(val,10));}
   if(val<best){best=val;W=restart=get();stuck=0;hold=best;assert(best==check());}
   if(val<=best+1&&(rnd()%40==0)){restart=get();hold=val;}
   if(stuck>1250+(tune?7500:0)||val>best+35+(tune?20:0)){
    if(rnd()%41==0){restart=W;hold=best;}for(int i=1;i<=n;i++)setc(i,restart[i-1]-'0');
    fill(tab.begin(),tab.end(),0);assert(val==hold);stuck=0;
    if(rnd()%2==0)for(int z=0;z<9;z++){
     int i=1+rnd()%n,c=rnd()%k;
     if(mask[i]>>c&1&&costs[i][c]<=10)setc(i,c);
    }
   }
  }
  if(!best&&!stop())save(W,tag);
  cout<<start<<" "<<best<<" "<<it<<" "<<time()<<" "<<W<<endl;
 }
};
int main(int argc,char**av){
 init();int k=atoi(av[1]);Plan B(k);for(auto &b:B)assert(cin>>b.u>>b.q>>b.l>>b.r);
 Repair r;r.solve(av[2],B,atof(av[3]),atoi(av[4]),av[5],atoi(av[6]));
}
