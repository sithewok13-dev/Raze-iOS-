#!/usr/bin/env python3
# mkrun.py <out-script> <shotdir> <spec...>: a rig script for one level's QA
# pass (Duke / Redneck: ios_rigtour_duke). Chain levels with t0= append=1
# noquit=1 (the time the last line ended is written to <out-script>.t).
# spec: key=value: secrets=N keys=N switches=N (crit=1: Critters off first)
#       exit=plate|bubba|sector|use|usebubba|none hud=1 weapons=1 cam=1 cheat=1 save=1
#       next=1 (through the exit, on into the next level) nogod=1
import sys
out, shots = sys.argv[1], sys.argv[2]
spec = dict(a.split('=', 1) for a in sys.argv[3:])
g = lambda k, d=0: int(spec.get(k, d))
L = []
t = [float(spec.get('t0', 1.0))]
def at(cmd, dt=0.5):
    L.append('%.2f %s' % (t[0], cmd)); t[0] += dt
def shot(name, dt=3.0):
    at('xshot %s/%s.png' % (shots, name), dt)
def press(btn, hold=0.15, dt=0.6):
    at('down 9 @%s @%s' % (btn, btn), hold); at('up 9 @%s @%s' % (btn, btn), dt)
def walk(secs):
    at('down 5 150 300', 0.1); at('move 5 150 240', secs); at('up 5 150 240', 0.8)
def state(): at('cmd ios_rigtour_duke state', 0.3)

at('cmd godon') if not g('nogod') else None; at('cmd ios_rigmem'); at('cmd ios_rigpos')
at('cmd ios_riginv_duke')
for k in ('switch', 'secret', 'key', 'exit'): at('cmd ios_rigtour_duke list ' + k, 0.3)
shot('start')
if g('hud'):
    for h in ('strip', 'csplit', 'cstrip', 'classic', 'none', 'split'):
        at('hud ' + h, 0.8); at('dump hud-' + h, 0.3)
        if h != 'split': shot('hud-' + h)
for i in range(g('secrets')):
    at('cmd ios_rigtour_duke go secret 0', 1.5)
if g('secrets'): at('cmd ios_rigtour_duke list secret', 0.3)
for i in range(g('keys')):
    at('cmd ios_rigtour_duke go key 0', 0.5); walk(1.2)
if g('keys'): at('cmd ios_rigtour_duke list key', 0.3); at('cmd ios_riginv_duke'); shot('keys')
if g('weapons'):
    at('cmd give all', 1.5); at('items'); at('cmd ios_riginv_duke')
    for s in range(1, 11):
        at('cmd slot %d' % s, 1.2)
        at('down 8 @FIRE @FIRE', 0.8); at('up 8 @FIRE @FIRE', 0.6)
        state(); shot('wpn%d' % s, 1.4)
    # the weapon wheel: a slide from NEXT WPN
    at('down 7 @NEXTWPN @NEXTWPN', 0.1); at('move 7 500 250', 0.6); shot('wheel', 1.4); at('up 7 500 250', 0.8)
    at('cmd slot 2', 0.8)
if g('save'):
    at('cmd ios_rigpos'); press('QUICKSAVE', 0.5, 1.5); at('cmd ios_rigmem')
if g('crit') and g('switches'):
    # the cheat menu's Critters off, so no one stands between the player and a switch
    at('down 6 @MENU @MENU', 0.6); at('up 6 @MENU @MENU', 0.6)
    press('TRAYCHEAT', 0.15, 1.0); press('CHEAT', 0.1, 1.0); at('cheatrow 2', 0.8); at('cmd ios_rigcheat', 0.3)
    at('down 4 478 400', 0.1); at('up 4 478 400', 1.0); at('cmd ios_riginv_duke')
for i in range(g('switches')):
    at('cmd ios_rigtour_duke go switch %d' % i, 0.6); at('cmd ios_rigtour_duke look switch %d' % i, 0.3)
    press('USE', 0.15, 0.5); at('cmd ios_rigtour_duke look switch %d' % i, 1.5)
if g('switches'): shot('after-switches')
if g('cam'):
    at('cmd ios_rigpos'); state()
    for c in ('photo', 'selfie', 'freeze', 'cinema'):
        at('cmd ioscam_' + c, 4.0)
        if c == 'freeze': shot('freeze'); at('cmd ioscam_status'); at('cmd ioscam_freeze', 3.0)
        if c == 'cinema': at('cmd ioscam_status', 10.0)
        at('cmd ios_rigpos'); state(); at('cmd ioscam_status')
    shot('after-cam')
if g('cheat'):
    at('down 6 @MENU @MENU', 0.6); at('up 6 @MENU @MENU', 0.6); at('buttons')
    press('TRAYCHEAT', 0.15, 1.0); press('CHEAT', 0.1, 1.0); at('cheatrows', 0.3)
    for r in range(8): at('cheatrow %d' % r, 0.8); at('cmd ios_rigcheat', 0.3)
    shot('cheat-on')
    for r in range(8): at('cheatrow %d' % r, 0.6)
    at('cmd ios_rigcheat', 0.3)
    at('down 6 @MENU @MENU', 0.6); at('up 6 @MENU @MENU', 0.6); press('TRAYLEVEL', 0.15, 1.0); shot('levels'); at('cmd ios_rigmenu')
if g('save'):
    press('QUICKLOAD', 0.5, 4.0); at('cmd ios_rigpos'); at('cmd ios_rigmem'); at('cmd ios_riginv_duke'); shot('after-load')
ex = spec.get('exit', 'none')
if ex != 'none' and g('next', 1):
    at('cmd ios_riginv_duke'); at('cmd ios_rigtour_duke list exit', 0.3)
    at('cmd ios_rigtour_duke go exit 0', 1.5)
    if ex in ('plate', 'bubba'):
        at('cmd slot 1', 1.0)
        for k in range(4):
            at('cmd ios_rigtour_duke go exit 0', 0.1); at('down 8 @FIRE @FIRE', 1.2); at('up 8 @FIRE @FIRE', 0.3)
    elif ex == 'usebubba':
        # a switch that brings Bubba (Rides Again's E2L2), then Bubba smacked
        for k in range(2):
            at('cmd ios_rigtour_duke go exit 0', 0.3); press('USE', 0.15, 1.0)
        at('cmd slot 1', 1.0)
        for k in range(4):
            at('cmd ios_rigtour_duke go bubba 0', 0.1); at('down 8 @FIRE @FIRE', 1.2); at('up 8 @FIRE @FIRE', 0.3)
    elif ex == 'use':
        # an exit switch (a wall sprite with lotag -1): USE in front of it
        for k in range(3):
            at('cmd ios_rigtour_duke go exit 0', 0.3); press('USE', 0.15, 1.0)
    else:
        walk(1.0); at('cmd ios_rigpos', 2.0)
    shot('bonus', 2.0)
    at('tap x 0.5 0.5', 3.0); at('tap x 0.5 0.5', 3.0); at('tap x 0.5 0.5', 6.0)
    at('cmd ios_rigpos'); at('cmd ios_rigmem'); at('cmd ios_riginv_duke'); shot('next', 2.0)
at('cmd ios_rigmem')
if not g('noquit'): at('quit')
open(out, 'a' if g('append') else 'w').write('\n'.join(L) + '\n')
open(out + '.t', 'w').write('%.2f' % t[0])
print('%d lines, %.0f s' % (len(L), t[0]))
