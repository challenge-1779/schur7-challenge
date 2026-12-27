// 違反1〜3組の平原を歩く局所探索。始点の一覧を順に試す。
#include <cstdio>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <fstream>
#include <set>
#include <array>
#include <cmath>
using namespace std;
int main(int a,char**v){int seed=atoi(v[2]),C=atoi(v[3]);double each=atof(v[4]);ifstream f(v[1]);string s;mt19937 g(seed);int id=0;long tot1=0;size_t mx=0;set<string>all;
 while(f>>s){id++;int n=s.size();vector<int>c(n+1);for(int i=1;i<=n;i++)c[i]=s[i-1]-'0';vector<vector<int>>K(n+1,vector<int>(C)),tb(n+1,vector<int>(C));long V=0;
 for(int x=1;x<=n;x++)for(int y=x;x+y<=n;y++){int z=x+y;if(x==y){K[x][c[z]]++;K[z][c[x]]++;V+=c[x]==c[z];}else{if(c[y]==c[z])K[x][c[y]]++;if(c[x]==c[z])K[y][c[x]]++;if(c[x]==c[y])K[z][c[x]]++;V+=c[x]==c[y]&&c[y]==c[z];}}
 auto pr=[&](int p,int q,int o,int k){if(c[q]==o)K[p][o]--;if(c[q]==k)K[p][k]++;if(c[p]==o)K[q][o]--;if(c[p]==k)K[q][k]++;};
 auto mv=[&](int t,int k){int o=c[t];for(int x=1;2*x<t;x++)pr(x,t-x,o,k);if(t%2==0){K[t/2][o]--;K[t/2][k]++;}for(int x=1;x+t<=n;x++)if(x!=t)pr(x,x+t,o,k);if(2*t<=n){K[2*t][o]--;K[2*t][k]++;}c[t]=k;};
 set<string>seen;auto T0=chrono::steady_clock::now();long it=0;double T=0.35;uniform_real_distribution<double>U(0,1);
 while(true){it++;if(it%64==0&&chrono::duration<double>(chrono::steady_clock::now()-T0).count()>each)break;
  // 違反に入っている点は強い勾配、入っていない点は費用0の入れ替えだけ許す
  vector<array<int,3>>M;double W=0;vector<double>w;int cap=V<=1?3:V<=3?1:0;for(int x=1;x<=n;x++)for(int k=0;k<C;k++)if(k!=c[x]&&tb[x][k]<it){int d=K[x][k]-K[x][c[x]];if(d<=cap){double q=exp(-d/T)*(K[x][c[x]]?1:0.01);M.push_back({x,k,d});W+=q;w.push_back(q);}}
  if(M.empty()){for(auto&r:tb)r.assign(C,0);int x=1+g()%n;int k=g()%C;if(k!=c[x]){V+=K[x][k]-K[x][c[x]];mv(x,k);}continue;}
  double r=U(g)*W;size_t i=0;while(i+1<M.size()&&(r-=w[i])>0)i++;auto[x,k,d]=M[i];tb[x][c[x]]=it+5+g()%15;V+=d;mv(x,k);
  if(V==1){tot1++;if(seen.size()<100000){string q;for(int j=1;j<=n;j++)q+=char('0'+c[j]);seen.insert(q);}}
  if(V==0){string fn="zero_"+to_string(n)+"_"+to_string(seed)+"_"+to_string(id)+".txt";FILE*o=fopen(fn.c_str(),"w");for(int j=1;j<=n;j++)fputc('0'+c[j],o);fputc('\n',o);fclose(o);printf("違反0 %s\n",fn.c_str());return 0;}}
 mx=max(mx,seen.size());}
 printf("始点%d 違反1に居た回数%ld 1つの始点から見た違う塗り方の最多%zu\n",id,tot1,mx);}
