#include "bands.h"
#include <cadical.hpp>
#include <sstream>
#include <random>
#include <cmath>
struct Timer:CaDiCaL::Terminator{
 Clock::time_point start=Clock::now();double limit;
 double sec(){return chrono::duration<double>(Clock::now()-start).count();}
 bool terminate()override{return sec()>=limit||stop();}
};
using Vec=vector<int>;
int main(int argc,char**av){
 init();
 // n k seed time shrink mode tag hint, then bands
 int n=atoi(av[1]),k=atoi(av[2]),seed=atoi(av[3]),mode=atoi(av[6]);double budget=atof(av[4]),shrink=atof(av[5]);
 string tag=av[7],hint=av[8];
 Timer t;t.limit=budget;
 Plan B(k);for(auto &b:B){assert(cin>>b.u>>b.q>>b.l>>b.r);assert(b.l>=0&&b.l<=b.r&&b.r<=b.q);}
 vector<int>D(n+1);vector<array<int,7>>V(n+1);
 CaDiCaL::Solver s;s.set("quiet",1);s.set("seed",seed);s.connect_terminator(&t);
 int v=n;Vec A;
 for(int i=1;i<=n;i++){
  D[i]=dom(B,i);Vec row;
  for(int j=0;j<k;j++)if(D[i]>>j&1){
   V[i][j]=++v;for(int x:row)s.clause(-x,-v);row.push_back(v);
   if(i<=int(hint.size())&&hint[i-1]!='-')s.phase(hint[i-1]-'0'==j?v:-v);
  }
  if(mode==0){row.push_back(-i);s.freeze(i);A.push_back(i);}
  s.clause(row);
 }
 for(int z=2;z<=n;z++)for(int x=1;x*2<=z;x++){
  int y=z-x,m=D[x]&D[y]&D[z];
  while(m){
   int j=__builtin_ctz(m);m&=m-1;
   if(x==y)s.clause(-V[x][j],-V[z][j]);
   else s.clause(-V[x][j],-V[y][j],-V[z][j]);
  }
 }
 if(mode==2)for(int x=1;2*x<=n;x++)for(int j=0;j<k;j++){
   int y=n+1-x,a=V[x][j],b=V[y][j];
   if(a&&b){s.clause(-a,b);s.clause(-b,a);}else if(a||b)s.clause(-(a+b));
 }
 double build=t.sec();
 auto test=[&](const Vec &u){if(t.terminate())return 0;for(int i:u)s.assume(i);return s.solve();};
 auto fail=[&](const Vec &a){Vec z;for(int i:a)if(s.failed(i))z.push_back(i);return z;};
 int r=test(A);double elapsed=t.sec();string w="-";
 int orig=0,tries=0,timeouts=0,done=0;Vec core;
 if(r==10){
  w.clear();
  for(int i=1;i<=n;i++)for(int c=0;c<k;c++)if(V[i][c]&&s.val(V[i][c])>0){w+='0'+c;break;}
  assert(w.size()==size_t(n));if(n==1779)save(w,tag);
 }
 if(!mode&&r==20){
  core=fail(A);orig=core.size();assert(orig>0);
  t.limit=elapsed+shrink;mt19937 gen(seed);
  Vec order=core;shuffle(order.begin(),order.end(),gen);int checked=0;
  for(int a:order){
   if(t.terminate())break;
   if(find(core.begin(),core.end(),a)==core.end())continue;
   Vec rem;for(int i:core)if(i!=a)rem.push_back(i);
   tries++;int d=test(rem);
   if(d==20){core=fail(rem);assert(!core.empty());}
   else if(d==10)checked++;
   else timeouts++;
  }
  done=checked==int(core.size());
 }
 cout<<r<<" "<<v-n<<" "<<build<<" "<<elapsed<<" "<<t.sec()<<" "<<orig<<" "<<tries<<" "<<timeouts<<" "<<done<<" "<<w<<" ";if(core.empty())cout<<"-";for(int i:core)cout<<i<<",";cout<<endl;
}
