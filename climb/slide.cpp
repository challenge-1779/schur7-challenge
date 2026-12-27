#include "bands.h"
#include <cmath>
int main(int argc,char**argv){
 init();string w=argv[1];int n=w.size(),k=atoi(argv[2]);double d=atof(argv[3]),step=atof(argv[4]);
 for(int j=0;j<k;j++){
  Band x;cin>>x.u>>x.q>>x.l>>x.r;
  int q=1000000007+100*j;
  double top=1e10;Band best;
  for(int z=-100;z<=100;z++){
   long long u=llround(q*(double(x.u)/x.q+step*z/(100*n)));
   if(u<1||u>=q)continue;
   int l=q,r=0;
   for(int i=1;i<=n;i++)if(w[i-1]-'0'==j){
    int a=(u*i)%q;l=min(a,l);r=max(a,r);
   }
   int D=llround(q*d);
   l=max(0,l-D);r=min(q-1,r+D);
   int m=0;for(int i=1;i<=n;i++){
    int v=(u*i)%q;m+=(l<=v&&v<=r);
   }
   double score=m+.17*n*double(r-l)/q+.045*n*abs(l+r-q)/q+.01*abs(z);
   if(score<top){top=score;best={int(u),q,l,r};}
  }
  cout<<best.u<<' '<<best.q<<' '<<best.l<<' '<<best.r<<endl;
 }
}
