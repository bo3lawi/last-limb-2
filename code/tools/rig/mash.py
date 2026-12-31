# play.sh <id> tools/rig/mash.py "s0 s1 s2 s3": two remotes that press and swing at random for a minute. SEED chooses how.
import os,random,sys; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from drive import run
from multiprocessing import Process
def mash(seed,secs,shots):
    r=random.Random(seed); L=[('wait',2+seed%2)]; t=0; shots=list(shots)
    if seed%4>1: L+=[('btn','B'),('wait',.3),('btn','A')]          # two players
    else: L+=[('btn','A')]
    while t<secs:
        k=r.random()
        if k<.7: d=r.choice([.05,.12,.25,.5]); L.append(('to',r.uniform(-120,120),r.uniform(-80,80),r.uniform(-180,180),d)); t+=d
        elif k<.8: d=r.uniform(.1,1); L.append(('wait',d)); t+=d
        elif k<.97: L.append(('btn',r.choice('AAAABB'if r.random()<.9 else ['START','X','Z','Y']))); t+=.12
        else: L.append(('hold',r.choice(['D_UP','D_DOWN','D_LEFT','D_RIGHT']),r.randint(0,1)))
        if shots and t>shots[0][0]: L.append(('shot',shots.pop(0)[1]))
    return L
if __name__=='__main__':
    s=int(os.environ.get('SEED','1')); p=[Process(target=run,args=(mash(s*2,55,[(8,'s0'),(20,'s1'),(35,'s2'),(50,'s3')]),'p1')),Process(target=run,args=(mash(s*2+1,55,[]),'p2'))]
    [x.start() for x in p];[x.join() for x in p]
