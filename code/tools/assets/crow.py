"""The crows of alive_draw.cpp: item/crow, item/crow_wing_l, _r. z is up, the beak points along -y, the feet stand at 0. /tmp/bl/v/bin/python tools/assets/crow.py"""
from props_parts import *
BLACK = (.075, .070, .095); SHEEN = (.115, .115, .165); BEAK = (.16, .15, .15); LEG = (.13, .11, .11)
def crow():
    def ring(y, z, w, h, n=7): return [(w * cos(2 * pi * i / n + .2), y, z + h * sin(2 * pi * i / n + .2)) for i in range(n)]
    b = loft([ring(.105, .088, .012, .010), ring(.065, .090, .034, .030), ring(.005, .095, .046, .043), ring(-.050, .112, .038, .040), ring(-.082, .142, .025, .026)], 'p_soft', BLACK, sharp=50)
    b + ball(.030, 'p_soft', SHEEN, 8, 6, sx=.92, sy=1.12).move(0, -.098, .160)
    b + loft([ring(-.118, .160, .011, .011, 5), ring(-.150, .156, .007, .007, 5), ring(-.170, .149, .002, .002, 5)], 'p_soft', BEAK, sharp=40)
    b + plate([(-.012, .09), (.012, .09), (.034, .200), (.012, .212), (-.012, .212), (-.034, .200)], .080, .087, 'p_soft', BLACK, 30)
    for s in (-1, 1): b + tube([(s * .016, .004, .062), (s * .018, .0, .030), (s * .018, -.006, .002)], [.0055, .0042, .0042], 4, 'p_soft', LEG) + tube([(s * .018, .010, .003), (s * .018, -.030, .003)], [.003, .002], 3, 'p_soft', LEG)
    return b
def wing(s):          # spread out to the side, the joint at 0
    p = [(0, -.040), (.090, -.052), (.170, -.036), (.232, .002), (.205, .022), (.196, .052), (.160, .046), (.146, .078), (.108, .064), (.090, .090), (.050, .068), (0, .062)]
    q = [(s * x, y) for x, y in p]; q = q if s > 0 else q[::-1]
    return plate(q, -.004, .004, 'p_soft', BLACK, 30) + tube([(0, -.030, .003), (s * .090, -.043, .005), (s * .168, -.030, .003)], [.012, .010, .004], 5, 'p_soft', SHEEN)
if __name__ == '__main__':
    ship('item/crow', crow(), ao=.05, strength=.6, ground=0); ship('item/crow_wing_l', wing(1), ao=.03, strength=.3); ship('item/crow_wing_r', wing(-1), ao=.03, strength=.3)
    sheet('crow.png', cols=3, size=(900, 380), angle=(60, 30))
