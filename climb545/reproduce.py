import os,pathlib,shutil,sys,subprocess
from check import verify
from lib import readfile,word,violations,count
def rot(w,r):return "".join(w[i*r%(len(w)+1)-1]for i in range(1,len(w)+1))
from pathlib import Path
home=Path(__file__).resolve().parent
p=home/'matches'
p.mkdir();os.chdir(p)
def solve(exe,arg):
 return subprocess.run([home/exe],text=True,input=' '.join(map(str,arg))+'\n',capture_output=True,check=True).stdout.split()
def local(w,n,r,L,pin,it,s,opt):
 a=solve('engine',['test',w,n,r,L,L,pin,it,s,opt,6]);u=a[-1]
 print(n,'local',a[9:11],violations(u));assert len(u)==n
 return u
def save(u):
 n=len(u);print(verify(u,n,6 if n==545 else 7))
 assert u==readfile(home/f'k{6 if n==545 else 7}_{n}.txt')
 with open('match'+str(n)+'.txt','x')as f:print(u,file=f)
u=readfile(home/'b545')
u0=local(readfile(home/"parent14.txt"),545,5,32,0,350,2909406,0);assert u0==u
assert violations(u)==[(158,194,352,'0')]
v=local(rot(u,85),545,0,0,0,2100,11680,0)
assert violations(v)==[(178,184,362,'0')]
w=solve('fix',['test',v,6,0,0,-1,11,5])[-1];save(w)
z=local(w,1727,59,45,1092,552,125797,1)
assert violations(z)==[(191,364,555,'2')]
y=local(rot(z,23),1727,0,0,0,970,2440,1)
save(y)
# Rebuild via the first 160 positions of the earlier 1771.
s=readfile(home/'b1771')[:160];verify(s,160,5)
a=local(s,545,4,28,0,1875,1272,0)
b=local(rot(a,11),545,0,0,0,1780,1480,1)
q=solve('fix',['test2',b,6,0,0,-1,11,5])[-1]
print(verify(q,545,6))
assert q==readfile(home/'via545.txt')
t=local(q,1727,239,45,1092,630,2030,1)
z=local(rot(t,23),1727,0,0,0,940,2893,1)
print(verify(z,1727,7))
assert z==readfile(home/'via1727.txt')
# The self-generated 546 with one conflict.
p=rot(w,59)
p=local(p[:412]+'3'+p[412:],546,0,0,0,330,256167,0)
p=local(p,546,0,0,0,13100,3062668,0)
assert p==readfile(home/'near546.txt') and violations(p)==[(7,7,14,'5')]
print('all matched')
