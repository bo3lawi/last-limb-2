# Plays the brawl through the menu with real presses: cuts, kick (C), quick step (C and stick), bash (Z), heavy blow, throw (B held), pick up (B).
import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from drive import run
def press(b): return [('hold',b,1),('wait',.22),('hold',b,0),('wait',.3)]
def tap(b): return [('hold',b,1),('wait',.10),('hold',b,0),('wait',.12)]
def shot(n): return [('shot',n),('wait',.1)]
A=press('A'); fwd=[('hold','D_UP',1),('wait',1.0),('hold','D_UP',0)]
cut=[('to',-95,12,90,.3),('to',75,-4,90,.22),('wait',.12),('to',0,30,0,.3)]
down=[('to',0,100,0,.35),('to',0,-45,0,.2),('wait',.12),('to',0,30,0,.3)]
if __name__=='__main__':
    run([('wait',3)]+shot('b1')+press('D_DOWN')*2+shot('b2')+A+[('wait',.6)]+shot('b3')+A+[('wait',.8)]+A+[('wait',2)]+fwd
        +(cut+down+fwd)*2+shot('b4')+tap('R')+shot('b5')+cut                                            # kick
        +[('hold','R',1),('hold','D_LEFT',1),('wait',.12),('hold','R',0),('hold','D_LEFT',0),('wait',.1)]+shot('b6')+cut+down   # quick step
        +tap('Y')+cut+[('to',0,115,0,.4),('wait',1.1)]+shot('b7')+[('to',0,-45,0,.2),('wait',.2)]+(cut+down)*2+fwd   # bash, heavy blow
        +(cut+down+fwd)*3+[('to',0,100,0,.35),('hold','B',1),('wait',.1),('to',0,-40,0,.18)]+shot('b8')+[('wait',.4),('hold','B',0),('wait',.5)]+tap('B')+[('wait',.8)]+shot('b9')+fwd+tap('B')+[('wait',.6)]+shot('b10'),'p1')
