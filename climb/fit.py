from common import *
from functools import lru_cache
def loadw(name):return Path(name).read_text().strip()
def base(w):return w+str(int(max(w))+1)*(len(w)+1)+w[::-1]
def mid(w,n,kind=0):
 d=len(w)//2
 s=w[:d]+max(w)*(n-len(w))+w[d:]
 if kind==1:s=s[:n//2]+max(w)*(n%2)+s[:n//2][::-1]
 if kind==2:s=s[-(n//2):][::-1]+max(w)*(n%2)+s[-(n//2):]
 return s
def conflicts(w,limit=0):
 B=[0]*7
 for x,c in enumerate(w,1):B[int(c)]|=1<<x
 v=0
 for i,c in enumerate(w,1):
  b=B[int(c)];v+=((b&(b>>i))>>(i)).bit_count()
 return v
@lru_cache(None)
def fitted(w,p=.6):
 n=len(w)
 r=subprocess.run(['./ranks','/dev/stdin',str(n),str(n),str(p)],text=True,input=w,capture_output=True,check=True)
 A=[]
 for j,line in enumerate(r.stdout.splitlines()):
  u,q,l,h=map(int,line.split()[:4])
  v=n*2+39+j*3
  while math.gcd(u*v+1,q*v)>1 or any(a[1]==v*q for a in A):v+=1
  z=(u*v+1,q*v,l*v,min(h*v+n,q*v-1))
  assert all(avail(z,t)==avail((u,q,l,h),t) for t in range(1,n+1))
  A.append(z)
 return A
def wide(B,a):
 return [(u,q,max(0,l-round(q*a)),min(q-1,r+round(q*a))) for u,q,l,r in B]
