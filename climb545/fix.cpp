#define LIBRARY
#include "engine.cpp"
int main(){
 if(getenv("ENDTIME"))endtime=atol(getenv("ENDTIME"));
 ios::sync_with_stdio(false);cin.tie(nullptr);
 Repair a;int lim,mirror,force,to,seed;double sec;string key,w;
 while(cin>>key>>w>>lim>>mirror>>force>>to>>seed>>sec){
  if(stop())break;
  int n=w.size(),k=*max_element(w.begin(),w.end())-47;
  Timer t;t.limit=sec;int F=0;
  a.setup(w,k);vector<int>V(n+1);vector<array<int,7>>X(n+1);
  for(int i=1;i<=n;i++)for(int j=0;j<k;j++)if(j==a.C[i]||a.costs[i][j]<=lim)V[i]|=1<<j;
  auto A=V;
  for(int i=1;i<=n;i++){
   if(mirror==1)V[i]|=A[n+1-i];
   if(mirror==2)V[i]|=1<<a.C[n+1-i];
   if(mirror==3)V[i]|=1<<(k-1);
  }
  if(force)V[force]=to>=0?1<<to:V[force]&~(1<<a.C[force]);
  CaDiCaL::Solver s;s.set("quiet",1);s.set("seed",seed);s.connect_terminator(&t);
  int v=n;
  for(int i=1;i<=n;i++){
   F+=__builtin_popcount(V[i])>1;vector<int> row;
   for(int j=0;j<k;j++)if(V[i]>>j&1){
    X[i][j]=++v;for(int x:row)s.clause(-x,-v);row.push_back(v);s.phase(j==a.C[i]?v:-v);
   }
   s.clause(row);
  }
  for(int z=2;z<=n;z++)for(int x=1;x*2<=z;x++){
   int y=z-x,m=V[x]&V[y]&V[z];
   while(m){
    int j=__builtin_ctz(m);m&=m-1;
    if(x==y)s.clause(-X[x][j],-X[z][j]);
    else s.clause(-X[x][j],-X[y][j],-X[z][j]);
   }
  }
  int r=t.terminate()?0:s.solve();string u="-";double elapsed=t.sec();
  if(r==10){
   u.clear();for(int i=1;i<=n;i++)for(int j=0;j<k;j++)if(X[i][j]&&s.val(X[i][j])>0){u+='0'+j;break;}
   assert(u.size()==w.size());victory(u,k);
  }
  cout<<key<<' '<<n<<' '<<lim<<' '<<mirror<<' '<<force<<' '<<to<<' '<<seed<<' '<<sec<<' '<<a.val<<' '<<v-n<<' '<<F<<' '<<r<<' '<<elapsed<<' '<<u<<endl;
 }
}
