from pathlib import Path
import os,sys
def verify(w,n,k):
 assert len(w)==n and set(w)<=set(str(j) for j in range(k))
 a='-'+w
 for z in range(2,n+1):
  for x in range(1,z//2+1):
   if a[x]==a[z-x]==a[z]:raise AssertionError((x,z-x,z))
 # Independent within-color differences via bit positions.
 for j in range(k):
  X=[x for x,v in enumerate(a) if v==str(j)]
  B=sum(1<<x for x in X)
  for x in X:
   if B&(B>>x):raise AssertionError(('difference',j,x))
 return (n,k,n*n//4,'sums OK','differences OK')
if __name__=='__main__':
 f=Path(os.environ['OUT'])/(sys.argv[1]+'.ans')
 f.with_suffix('.check').write_text(str(verify(f.read_text().strip(),1779,7)))
