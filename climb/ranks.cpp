#include "bands.h"
struct Result{double metric=1e100;int cost=1000000,lo=0,hi=0,u=0,q=0;};
int main(int argc,char**av){
 init();assert(argc==5);auto t=Clock::now();string s;ifstream(av[1])>>s;
 int n=stoi(av[2]),h=stoi(av[3]);double pen=stod(av[4]);assert(h<=n&&h<=int(s.size()));s.resize(h);
 int K=*max_element(s.begin(),s.end())-'0'+1;
 vector<int>C(h+1);for(int i=1;i<=h;i++)C[i]=s[i-1]-'0';
 Result best[7];int a=0,b=1,c=1,d=n,calls=0;
 while(2*a<b){
  int u=a+c,q=b+d,iv=b;
  if(q==n+1){if(b<d){u+=a;q+=b;}else{u+=c;q+=d;iv=q-d;}}
  assert(u*iv%q==1);
  int count=K*2,x=0,top=0,bot=0,L[7]={},H[7]={},cost[7]={};
  for(int r=1;count;r++){
   x+=iv;if(x>=q)x-=q;int y=q-x;
   if(x<=n){
    if(x<=h&&!L[C[x]]){L[C[x]]=r;cost[C[x]]+=bot;count--;}
    bot++;
   }
   if(y<=n){
    if(y<=h&&!H[C[y]]){H[C[y]]=q-r;cost[C[y]]+=top;count--;}
    top++;
   }
  }
  for(int j=0;j<K;j++){
   int l=L[j],r=H[j],total=n-cost[j];double sc=total+pen*n*abs(l+r-q)/q;
   auto &v=best[j];if(sc<v.metric||(sc==v.metric&&min(l,q-r)*v.q>min(v.lo,v.q-v.hi)*q))v={sc,total,l,r,u,q};
  }
  int t0=(n+b)/d,e=t0*c-a,f=t0*d-b;a=c;b=d;c=e;d=f;calls++;
 }
 double elapsed=chrono::duration<double>(Clock::now()-t).count();
 for(int j=0;j<K;j++){
  auto z=best[j];int cnt=0;for(int i=1;i<=n;i++){
   int t=i*z.u%z.q;bool ok=z.lo<=t&&t<=z.hi;
   cnt+=ok;assert(ok||i>h||C[i]!=j);
  }
  assert(cnt==z.cost);
  cout<<z.u<<" "<<z.q<<" "<<z.lo<<" "<<z.hi<<" "<<z.cost<<endl;
 }
 cerr<<n<<" "<<h<<" "<<pen<<" "<<calls<<" "<<elapsed<<endl;
}
