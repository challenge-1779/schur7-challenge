from fit import *
from hashlib import sha256
def save(t,w):
 with open(t+'.seq','x') as f:print(w,file=f)
 print(t,len(w),conflicts(w),sha256(w.encode('ascii')).hexdigest(),flush=True)
 verify(w,len(w),7)
def local(t,exe,h,it,seed,tune):
 B=[(1,1000003,0,1000002)]*7
 cmd=['./'+exe,'7',h,str(it),str(seed),t,str(tune)]
 s=subprocess.run(cmd,input=flat(B),capture_output=True,text=True,check=True).stdout.split()
 assert int(s[2])==it and int(s[1])==0
 save(t,s[4]);return s[4]
u=loadw('cost6_4.seq')
def rotate(n,r):
 p=''.join(u[i*r%537-1] for i in range(1,537))
 a=p+'6'+p[:(n-1610)//2]
 return a+'6'*(n-2*len(a))+a[::-1]
w=base(u);i=len(w)//3
z=local('base7_536_0_11','near',w[:i]+'6'*26+w[i:],442,1706,0)
for j,d in enumerate([.046,.006]):
 B=fitted(w[:i]+'6'*26+w[i:],.6) if not j else A
 A=decode(subprocess.run(['./slide',z,'7',str(d),'.052'],input=flat(B),text=True,capture_output=True,check=True).stdout)
 r=run(A,1635,'warm',30,0,1,z,31);assert r['code']==10;z=r['word']
 save('base7_536_0_'+str(12+j),z)
local('base7_536_0_15','near',mid(z,1641),47,1712,1)
local('boost0_25','near',rotate(1680,38),4775,1718,0)
local('target0_359','walk',rotate(1698,4),62,2150,0)
