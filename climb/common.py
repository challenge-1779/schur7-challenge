import sys,os,math,random,json,subprocess,itertools,statistics
from pathlib import Path
from time import monotonic
from check import verify
def band(t,a,b,j):
 q=10000019+100*j
 u=round(t*q)
 while math.gcd(u,q)!=1:u+=1
 return (u,q,max(0,round(a*q)),min(q-1,round(b*q)))
def avail(b,i):
 u,q,l,h=b
 return l<=i*u%q<=h
def width(b):return (b[3]-b[2])/b[1]
def flat(B):return ' '.join(str(t) for b in B for t in b)
def decode(b):
 z=list(map(int,b.split()));return [tuple(z[i:i+4]) for i in range(0,len(z),4)]
def summary(B,n):
 return [round(sum(width(b) for b in B)/len(B),6),round(max(map(width,B)),6),sum(avail(b,i) for i in range(1,n+1) for b in B)]
def check(B,s):
 verify(s,len(s),len(B))
 assert all(avail(B[int(c)],i) for i,c in enumerate(s,1))
def run(B,n,tag,sec=1,cut=.08,mode=0,hint='',seed=17):
 if Path('STOP').exists():sys.exit()
 assert n<=1779 and (n!=1779 or len(B)==7)
 p=subprocess.run(['./probe',str(n),str(len(B)),str(seed),str(sec),str(cut),str(mode),tag,hint],input=flat(B),text=True,capture_output=True,check=True)
 if Path('STOP').exists():sys.exit()
 r,m,c,t,end,orig,num,to,complete,s,core=p.stdout.split()
 core=[] if core=='-' else list(map(int,core.rstrip(',').split(',')))
 if r=='10':check(B,s)
 avg,mx,lits=summary(B,n);assert lits==int(m)
 return dict(tag=tag,n=n,mode=mode,seed=seed,budget=sec,shrink=cut,code=int(r),mean=avg,maximum=mx,count=lits,build=float(c),elapsed=float(t),total=float(end),original=int(orig),attempts=int(num),over=int(to),minimal=int(complete),core=core,word=s,B=B)
def start(k,N,style):
 # geometric interpolation from slow to fast with central window
 h=(N+1)**(1/k)
 f=[1,h,h*h,h**3,h**4,h**5,h**6][:k]
 if style==1:f=[3**j for j in range(k)]
 if style==2:f=[round(z) for z in f]
 if style==3:f=[(N+1)/3**(k-j) for j in range(k)];f[0]=1
 return [band(z/(N+1),.32-.013*j, .68+.013*j,j) for j,z in enumerate(f)]
