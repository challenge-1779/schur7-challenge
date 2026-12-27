from fit import *
from hashlib import sha256
u=loadw('cost6_4.seq')
for recipe in Path('recipe.tsv').read_text().splitlines()[1:]:
 n,r,it,seed,style,tol,solver_seed=map(int,recipe.split())
 q=n-1610;x=n-1073;y=1074
 p=''.join(u[i*r%537-1] for i in range(1,537))
 a=p+'6'+p[:q//2];h=a+'6'*(n-2*len(a))+a[::-1]
 h=h[:x-1]+p[q-1]+h[x:y-1]+p[q-1]+h[y:]
 k=str(n)
 B=[(1,1000003,0,1000002)]*7
 cmd=['./pins','7',h,str(it),str(seed),'extra'+k,str(style)]
 s=subprocess.run(cmd,input=flat(B),capture_output=True,text=True,check=True).stdout.split()
 assert int(s[2])==it
 v=s[4]
 if tol>=0:
  assert conflicts(v)==1
  C=subprocess.run(['./matrix',v],text=True,capture_output=True,check=True).stdout.splitlines()
  M=[sum(1<<j for j,count in enumerate(map(int,row.split())) if count<=tol)for row in C]
  M=[x|y for x,y in zip(M,M[::-1])]
  cmd=['./domain',k,'7',str(solver_seed),'30','0','1','final'+k,v]
  a=subprocess.run(cmd,input=' '.join(map(str,M)),text=True,capture_output=True,check=True).stdout.split()
  assert a[0]=='10'
  v=a[9]
 verify(v,n,7)
 with open('n'+k+'.seq','x')as f:print(v,file=f)
 print('n'+k,len(v),conflicts(v),sha256(v.encode('ascii')).hexdigest())
