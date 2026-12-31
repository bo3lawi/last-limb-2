# Plays the whole tutorial with real motions, each until the game counts it (no save file: the title starts on Tutorial).
# FROM=n skips to lesson n first. Prints how often each move was needed.
import sys,os,re; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from drive import run
from menus import press,shot,A
def log(): return open(os.environ['RIG']+'/emu/Logs/dolphin.log',errors='ignore').read()
def begun(n): return 'LL lesson %d begins'%n in log()
rest=[('to',0,20,0,.4),('wait',.9)]
chop=[('to',0,110,0,.4),('wait',.3),('to',0,-45,0,.25),('wait',.3)]+rest
side=[('to',-95,10,90,.4),('wait',.3),('to',70,-5,90,.25),('wait',.35)]+rest
near=[('hold','D_UP',1),('wait',1),('hold','D_UP',0)]
move={1:A,2:[('hold','D_DOWN',1),('wait',1.5),('hold','D_DOWN',0)]+near+near,3:chop,4:side,
 5:[('to',60,0,0,.12),('to',-60,0,0,.12)]*12+rest+[('wait',5)],
 6:[('to',85,25,0,.4),('wait',2)],7:[('to',0,-75,0,.4),('wait',2)],
 8:None,
 9:[('to',0,5,0,.3)]+near+[('wait',.1),('wait',.5),('push',.3,float(os.environ.get('PUSH','17'))),('wait',.8)],10:side+chop,11:side}
late=[.1,.15,.2,.05,.25]
def parry(): # waits for his wind-up, then beats his blade away and cuts
    n=log().count('LL now'); yield ('to',0,30,0,.3)
    for i in range(400):
        if log().count('LL now')>n: break
        yield ('wait',.01)
    yield from [('wait',late.pop(0)),('to',80,15,60,.17),('wait',.25),('to',-60,0,90,.25),('wait',.6)]
def play():
    yield from [('wait',2.5)]+shot('t0')+A+[('wait',1)]
    f=int(os.environ.get('FROM','1'))
    for n in range(1,f):
        while not begun(n+1): yield from press('Z')
    for n in range(f,int(os.environ.get('TO','11'))+1):
        k=0
        while not begun(n+1) and k<int(os.environ.get('MAX','9')):
            if 'LL lesson %d, '%n in log() and re.search(r'LL lesson %d, (\d+) of \1\b'%n,log()): yield ('wait',.3); continue
            for i,m in enumerate(move[n] or parry()):
                yield m
                if k==0 and i==(len(move[n])*2//3 if move[n] else 3): yield ('shot','t%d'%n)
            k+=1
        print('lesson %d: %d tries%s'%(n,k,'' if begun(n+1) else ', NOT done'),flush=True)
        if not begun(n+1): yield from press('Z')+[('wait',.5)]
    yield from shot('t12')+A+[('wait',.5)]+shot('t13')
if __name__=='__main__': run(play(),'p1')
