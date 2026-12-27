// c-1色の土台(長さm-1)をu倍で読み替え、両端に置いてc色・長さNへ直接飛ぶ。左右対称。局所探索のあとSAT。
// 標準入力の1行: 土台 c u N 秒 局所探索の回数 方式(T:時計なし S:強い3色に時計) 種 出力ファイル
#include <cadical.hpp>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <array>
#include <random>
#include <chrono>
#include <algorithm>
#include <unistd.h>
using namespace std;typedef chrono::steady_clock Cl;struct T:CaDiCaL::Terminator{Cl::time_point e;bool terminate()override{return Cl::now()>e;}};
static double el(Cl::time_point a){return chrono::duration<double>(Cl::now()-a).count();}
int main(){char fn[4000],md[9],of[4000];int C,u,N,IT,seed;double sec;
 while(scanf("%3999s %d %d %d %lf %d %8s %d %3999s",fn,&C,&u,&N,&sec,&IT,md,&seed,of)==9){auto t0=Cl::now();mt19937_64 g(seed*1000003ull+u*7919+N);
  static char buf[9999];FILE*f=fopen(fn,"r");if(!f||fscanf(f,"%9998s",buf)!=1)return 1;fclose(f);string b=buf;int m=b.size()+1,M=N+1;string a;for(int x=1;x<m;x++)a+=b[(long)u*x%m-1];
  auto rep=[&](int x){return x<=M/2||(M%3==0&&x==2*(M/3))?x:M-x;};vector<int>id(N+1),R;for(int x=1;x<=N;x++)if(rep(x)==x){id[x]=R.size();R.push_back(x);}for(int x=1;x<=N;x++)id[x]=id[rep(x)];int n=R.size();
  vector<int>c(n);for(int i=0;i<n;i++){int h=min(R[i],M-R[i]);c[i]=h<m&&h<=m-1?a[h-1]-'0':C-1;}
  vector<array<int,3>>A;A.reserve((long)N*N/8);for(int x=1;x<=M/2;x++)for(int y=x;x+y<=N;y++){array<int,3>q={id[x],id[y],id[x+y]};if(q[0]>q[1])swap(q[0],q[1]);if(q[1]>q[2])swap(q[1],q[2]);if(q[0]>q[1])swap(q[0],q[1]);A.push_back(q);}
  sort(A.begin(),A.end());A.erase(unique(A.begin(),A.end()),A.end());
  // 時計: 新しい色は歩幅1、土台の色のうち先頭400個までのずれが小さい2色
  vector<vector<char>>ok(n,vector<char>(C,1));string ks;if(md[0]=='S'){int L=min(400,m-1);auto ds=[&](long k,int x){double p=double(k*x%M)/M;return fabs(p-.5);};vector<array<double,3>>l;for(int k0=0;k0<C-1;k0++){double be=9;int bk=0;for(int k=2;k<=M/2;k++){double w=0;for(int x=1;x<=L&&w<be;x++)if(a[x-1]-'0'==k0)w=max(w,ds(k,x));if(w<be){be=w;bk=k;}}l.push_back({be,double(bk),double(k0)});}
   sort(l.begin(),l.end());l.resize(2);for(auto&q:l)q[0]=min(.49,q[0]+.035);l.push_back({.21,1,double(C-1)});for(auto&q:l){ks+=" "+to_string(int(q[1]))+":"+to_string(q[0]).substr(0,5);for(int i=0;i<n;i++)if(ds(int(q[1]),R[i])>q[0])ok[i][int(q[2])]=0;}}
  vector<vector<array<int,2>>>at(n);for(auto&q:A){int x=q[0],y=q[1],z=q[2];if(x==y&&y==z)continue;if(x==y){at[x].push_back({z,z});at[z].push_back({x,x});}else if(y==z){at[x].push_back({y,y});at[y].push_back({x,x});}else{at[x].push_back({y,z});at[y].push_back({x,z});at[z].push_back({x,y});}}
  vector<array<int,8>>K(n,array<int,8>{}),tb(n,array<int,8>{});for(int v=0;v<n;v++)for(auto&p:at[v])if(c[p[0]]==c[p[1]])K[v][c[p[0]]]++;
  long V=0;for(auto&q:A)V+=c[q[0]]==c[q[1]]&&c[q[1]]==c[q[2]];long v0=V,bv=1e9;vector<int>best=c;int pen=0;for(int i=0;i<n;i++)if(!ok[i][c[i]])pen++;
  if(pen==0)bv=V;const int BIG=50;auto co=[&](int v,int k){return K[v][k]+(ok[v][k]?0:BIG);};long F=V+(long)pen*BIG;bv=F;
  auto mv=[&](int v,int k){int o=c[v];for(auto&p:at[v]){int x=p[0],y=p[1];if(x==y){K[x][o]--;K[x][k]++;}else{if(c[y]==o)K[x][o]--;else if(c[y]==k)K[x][k]++;if(c[x]==o)K[y][o]--;else if(c[x]==k)K[y][k]++;}}c[v]=k;};
  int it=0;for(it=1;it<=IT&&bv>0;it++){int bd=1e9,bx=-1,bk=0,ct=0;for(int v=0;v<n;v++){int o=co(v,c[v]);if(o>0)for(int k=0;k<C;k++)if(k!=c[v]){int d=co(v,k)-o;if(tb[v][k]>it&&F+d>=bv)continue;if(d<bd){bd=d;bx=v;bk=k;ct=1;}else if(d==bd&&g()%++ct==0){bx=v;bk=k;}}}if(bx<0)break;tb[bx][c[bx]]=it+8+g()%12;F+=bd;mv(bx,bk);if(F<bv){bv=F;best=c;}}
  double t1=el(t0);int r=0;string z;if(bv==0){r=10;}else if(sec<=0){}else{CaDiCaL::Solver s;s.set("quiet",1);s.set("seed",seed);auto Q=[&](int i,int k){return i*C+k+1;};
   for(int i=0;i<n;i++){for(int k=0;k<C;k++)s.add(Q(i,k));s.add(0);bool any=false;for(int k=0;k<C;k++)any|=ok[i][k];for(int k=0;k<C;k++)if(!ok[i][k]&&any){s.add(-Q(i,k));s.add(0);}}
   for(auto&q:A)for(int k=0;k<C;k++){s.add(-Q(q[0],k));if(q[1]!=q[0])s.add(-Q(q[1],k));if(q[2]!=q[1])s.add(-Q(q[2],k));s.add(0);}
   for(int i=0;i<n;i++)for(int k=0;k<C;k++)s.phase(k==best[i]?Q(i,k):-Q(i,k));T t;t.e=Cl::now()+chrono::milliseconds((long)(sec*1000));s.connect_terminator(&t);r=s.solve();s.disconnect_terminator();
   if(r==10)for(int i=0;i<n;i++)for(int k=0;k<C;k++)if(s.val(Q(i,k))>0){best[i]=k;break;}}
  long bad=0;if(r==10){for(int x=1;x<=N;x++)z+=char('0'+best[id[x]]);for(int x=1;x<=N;x++)for(int y=x;x+y<=N;y++)bad+=z[x-1]==z[y-1]&&z[x-1]==z[x+y-1];if(!bad){string tm=string(of)+".tmp";FILE*o=fopen(tm.c_str(),"w");fprintf(o,"%s\n",z.c_str());fflush(o);fsync(fileno(o));fclose(o);rename(tm.c_str(),of);}}
  string bn=fn;bn=bn.substr(bn.rfind('/')+1);printf("%s c=%d N=%d u=%d %s %s 種%d 違反%ld>%ld 局所%.2f秒 計%.2f秒%s%s\n",r==10?(bad?"検算NG":"解あり"):r==20?"解なし":"時間切れ",C,N,u,md,bn.c_str(),seed,v0,bv,t1,el(t0),ks.c_str(),r==10?(string(" ")+of).c_str():"");fflush(stdout);}}
