from check import *
import math,itertools,subprocess,random,time,csv,json
os.environ.setdefault('ENDTIME',Path('cutoff').read_text().strip() if Path('cutoff').exists() else '0')
def guard():
 if Path('STOP').exists() or (int(os.environ['ENDTIME']) and time.time()>=int(os.environ['ENDTIME'])):sys.exit()
def readfile(f):return Path(f).read_text().strip()
def parents():return [x.split()[-1]for x in open('parents.tsv')if not x.startswith('id')]
def units(M):return [r for r in range(1,M)if math.gcd(r,M)==1]
def run(tag,iterator):
 guard()
 with open(tag+'.res','x') as f:
  proc=subprocess.Popen(['./engine'],stdin=subprocess.PIPE,stdout=f,text=True)
  try:
   for job in iterator:
    proc.stdin.write(' '.join(map(str,job))+'\n')
   proc.stdin.close()
  except BrokenPipeError:pass
  finally:rc=proc.wait()
  guard();assert rc==0
def inputs(i,u,n,r,L,R,p,steps,seed,opt=1,save=1):return (i,u,n,r,L,R,p,steps,seed,opt,save)
def rows(f):
 with open(f+'.res')as g:
  for l in g:
   a=l.split()
   if len(a)==12:yield (a[0],*map(int,a[1:11]),a[-1])
def word(u,n,r,L,R,p):
 if not r:return u
 M=len(u)+1;c=str(int(max(u))+1)
 v=''.join(u[i*r%M-1]for i in range(1,M))
 h=v+c+v[:L]+c*(n-2*M-L-R)+(v+c+v[:R])[::-1]
 if p:
  t=list(h);t[2*M-1]=t[n-2*M]=v[n-3*M];h=''.join(t)
 return h
def count(w):
 B=[0]*7
 for i,c in enumerate(w,1):B[int(c)]|=1<<i
 return sum(((B[int(c)]&(B[int(c)]>>i))>>i).bit_count() for i,c in enumerate(w,1))
def violations(w):
 w='-'+w
 return [(x,z-x,z,w[z])for z in range(2,len(w))for x in range(1,z//2+1)if w[x]==w[z-x]==w[z]]
