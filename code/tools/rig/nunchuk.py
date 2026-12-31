# walks with the stick in the first lesson and pauses, which writes /shared2/lastlimb.nun (see tools/readnun.py)
from drive import run
run([('wait',3),('btn','A'),('wait',1.5),('btn','A'),('wait',2),('hold','D_DOWN',1),('wait',1),('hold','D_DOWN',0),('wait',.5),('hold','D_RIGHT',1),('wait',.5),('hold','D_RIGHT',0),('wait',.3),('btn','X'),('wait',1),('shot','p')],'p1')
