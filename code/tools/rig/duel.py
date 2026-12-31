import sys,random,threading; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from drive import run
from multiprocessing import Process
def swings(seed,n,shots=()):
    r0=random.Random(seed); L=[]
    for i in range(n):
        r=r0.choice([90,-90,60,0]); y=r0.choice([-70,70])
        if r==0: L+=[('to',0,75,0,.35),('wait',.3),('to',0,-50,0,.22)]
        else: L+=[('to',y,r0.uniform(0,30),r,.4),('wait',.25),('to',-y,r0.uniform(-10,10),r,.24)]
        for k,f in shots:
            if k==i: L.append(('shot',f))
        L+=[('wait',.3),('to',10,55,60,.3),('wait',.5+r0.random()*.5)]
        if i%4==3: L.append(('btn','A'))
    return L
fw=[("hold","D_UP",1)]
def press(b): return [('hold',b,1),('wait',.22),('hold',b,0),('wait',.3)]
R=press('D_RIGHT')
# title: down twice to "Two players", both join with A, choose a weapon each (red the axe, blue the spear) and are ready with A
K=[('wait',1.2)]
A=[('wait',2.5)]+press('D_DOWN')*4+press('A')+press('A')+[('shot','b0'),('wait',2.0)]+R+[('wait',1),('shot','b1')]+press('A')+[('wait',4)]+[('shot','b2')]+[('wait',2.6)]+fw+swings(3,15,((1,'b3'),(4,'b4'),(8,'b5')))+press('X')+[('shot','b6')]
B=[('wait',6.2)]+press('A')+[('wait',.6)]+R*3+[('wait',.8)]+press('A')+[('wait',5)]+fw+swings(8,17)
if __name__=='__main__':
    p=[Process(target=run,args=(A,'p1')),Process(target=run,args=(B,'p2'))]
    [x.start() for x in p];[x.join() for x in p]
