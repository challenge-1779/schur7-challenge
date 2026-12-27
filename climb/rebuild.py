from fit import *
from hashlib import sha256
def stage(t,w,B=None):
 with open(t+'.seq','x')as f:print(w,file=f)
 if B:
  with open(t+'.band','x')as f:print(flat(B),file=f)
 print(t,len(w),conflicts(w),sha256(w.encode('ascii')).hexdigest(),flush=True)
 return w
def sat(t,h,B,seed):
 z=run(B,len(h),t,45,0,1,h,seed)
 assert z['code']==10
 return stage(t,z['word'],B)
def local(t,exe,h,it,seed,tune):
 k=int(max(h))+1
 B=[(1,1000003,0,1000002)]*k
 cmd=['./'+exe,str(k),h,str(it),str(seed),t,str(tune)]
 s=subprocess.run(cmd,input=flat(B),capture_output=True,text=True,check=True).stdout.split()
 assert int(s[2])==it and int(s[1])==conflicts(s[4])
 return stage(t,s[4],B)
w=stage('start',loadw('own_500_k6.txt'));verify(w,500,6)
h=mid(w,502)
B=fitted(h,1.2)
for t,d in [('first3_1',.085),('first3_2',.072),('first3_4',.04),('first3_6',.021)]:
 h=sat(t,h,wide(B,d),22)
h=mid(h,506)
w=sat('first3_11',h,wide(fitted(h,1.2),.085),22)
h=mid(w,516)
w=sat('match6_1',h,wide(fitted(h,.6),.115),41)
p=stage('prefix',w[:145]);verify(p,145,5)
h=stage('insert',mid(p,160))
v=local('pre_144','walk',h,16510,4272,0)
F=fitted(v,.6)
R=decode(subprocess.run(['./slide',v,'5','.072','.052'],input=flat(F),text=True,capture_output=True,check=True).stdout)
u=sat('pre_145',v,R,19)
p=stage('times39',''.join(u[(39*i)%161-1] for i in range(1,161)))
a=p+'5'+p[:28]
h=stage('template',a+'5'*158+a[::-1]);assert len(h)==536
v=local('rot0_647','near',h,5097,17735,1)
C=subprocess.run(['./matrix',v],text=True,capture_output=True,check=True).stdout.splitlines()
M=[sum(1<<j for j,n in enumerate(map(int,row.split())) if n<=2)for row in C]
M=[x|y for x,y in zip(M,M[::-1])];M[77-1]=1<<2
with open('cost6_4.mask','x')as f:print(*M,file=f)
cmd=['./domain','536','6','79','30','0','1','cost6_4',v]
a=subprocess.run(cmd,input=' '.join(map(str,M)),text=True,capture_output=True,check=True).stdout.split()
assert a[0]=='10'
w=stage('cost6_4',a[9]);verify(w,536,6)
stage('base1609',base(w));verify(base(w),1609,7)
