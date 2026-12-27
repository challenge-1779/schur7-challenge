#include "bands.h"
int main(int argc,char**argv){
 init();string w="-"+string(argv[1]);int n=w.size()-1;
 int k=*max_element(w.begin(),w.end())-'0'+1;
 vector<array<int,7>> C(n+1);
 for(int i=1;i*2<=n;i++){
  C[i][w[i*2]-'0']++;C[i*2][w[i]-'0']++;
  for(int j=i+1;j+i<=n;j++){
   int l=i+j;
   if(w[i]==w[j])C[l][w[i]-'0']++;
   if(w[i]==w[l])C[j][w[i]-'0']++;
   if(w[j]==w[l])C[i][w[j]-'0']++;
  }
 }
 for(int i=1;i<=n;i++){
  C[i][w[i]-'0']=0;
  for(int j=0;j<k;j++)cout<<C[i][j]<<' ';
  cout<<'\n';
 }
}
