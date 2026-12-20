from pathlib import Path
import math
import json
import cadquery as cq

home = Path(__file__).resolve().parent
out = home / "Print"
laser = home / "Cut"
out.mkdir(exist_ok=True)
laser.mkdir(exist_ok=True)
def P():
    return cq.Workplane('XY')

def block(w,d,h,r):
    return P().box(w,d,h,centered=(True,True,False)).edges('|Z').fillet(r)

def tube(r,inner,h):
    return P().circle(r).circle(inner).extrude(h)

def hole(part,x,y,d):
    return part.cut(P().center(x,y).circle(d/2).extrude(60))

def center_ring(diameter):
    outer = diameter/2
    hub = tube(outer,outer-3.6,17).edges('>Z').chamfer(1.2)
    for y in [-17,17]:
        ear = block(9,outer-13,11,1.5).translate((0,(outer+11)/2 * (1 if y>0 else -1),0))
        hub = hole(hub.union(ear),0,y,2.7)
    return hub

def switch_holder():
    flange = block(46,18,6.4,2)
    neck = block(22,16,5.3,1).translate((0,0,6.4))
    part = flange.union(neck)
    pocket = P().box(16,7.6,16,centered=(True,True,False))
    part = part.cut(pocket.translate((0,0,5.4)))
    part = part.cut(P().rect(16,3.8).extrude(6))
    for x in [-18,18]:
        part = hole(part,x,0,2.7)
    # 台阶承压，正反两个穿线窗允许用绝缘线穿过开关原有的两个安装孔。
    for x in [-3.3,3.3]:
        part=part.cut(cq.Workplane('XZ').center(x,7.6).rect(4,3.6).extrude(11,both=True))
    return part

def stand():
    foot = block(41,23,3,2)
    for x in (-16.5,16.5):
        foot = foot.union(P().center(x,0).circle(4).extrude(9))
        foot = hole(foot,x,0,2.7)
    # 排针朝下，板中央支承，两侧空出接线高度
    stem = block(10,23,37,1.5)
    channel=cq.Workplane('YZ').center(6,32).circle(1.45).extrude(8,both=True)
    stem=stem.cut(channel)
    return foot.union(stem)

def trim_knob(bore):
    knob = tube(8,bore/2,7)
    for a in range(12):
        x = 8.35*math.cos(math.pi*a/6)
        y = 8.35*math.sin(math.pi*a/6)
        knob = knob.cut(P().center(x,y).circle(1.1).extrude(8))
    return knob.cut(P().center(5,0).rect(10,1.2).extrude(8))

pad = block(26,16,6,2).cut(P().slot2D(21.6,4.7).extrude(7))
parts = {
    "hub":center_ring(48),
    "pad":pad,
    "short":tube(9,1.35,7),
    "foot":tube(9,1.35,10).edges(">Z").chamfer(.65),
    "post":tube(6.5,1.35,26),
    "seat":switch_holder(),
    "s2":stand(),
    "spacer":tube(2.65,1.35,4),
    "knob":trim_knob(6.1)
}
layout = {
    "hub":[(0,0)], "pad":[(-16,36),(16,36)],
    "post":[(x,y) for x in (-35,35) for y in (-10,10)],
    "foot":[(x,-37) for x in (-33,-11,11,33)],
    "short":[(-35,58),(35,58)],
    "seat":[(0,58)], "s2":[(0,-63)],
    "spacer":[(45,y) for y in (22,30,38,46)], "knob":[(-47,35)]
}
all_parts = []
models = {}
def export(shape, name):
    assert shape.isValid()
    shape.exportStl(str(out/(name+'.stl')),tolerance=.035,angularTolerance=.11)

for name,item in parts.items():
    obj=item.val()
    assert len(obj.Solids())==1
    export(obj,name)
    pts,faces=obj.tessellate(.04,.14)
    models[name]=[[[round(x,4) for x in v.toTuple()] for v in pts],faces]
    for x,y in layout[name]:
        solid=obj.translate((x,y,0))
        assert solid.BoundingBox().zmin>-.001
        for prev in all_parts:
            assert solid.distance(prev)>1, (name,x,y)
        all_parts.append(solid)
    print(name,len(layout[name]),round(obj.Volume()))
plate = cq.Compound.makeCompound(all_parts)
export(plate,'plate')
cq.exporters.export(plate,str(out/'plate.step'))
print('solids',len(all_parts),'size',plate.BoundingBox().xlen,plate.BoundingBox().ylen,plate.BoundingBox().zlen)


extra = home / "Fit"
extra.mkdir(exist_ok=True)
for d in [44,52,56]:
    center_ring(d).val().exportStl(str(extra/f"hub-{d}.stl"))
for d in [5.8,6.3]:
    trim_knob(d).val().exportStl(str(extra/f"knob-{d}.stl"))
probe = block(48,15,2.2,1.5)
for x,d in zip([-18,-7,6,18],[2.7,3.5,4.6,8.3]):
    probe=hole(probe,x,0,d)
cq.Compound.makeCompound([probe.val(),parts['seat'].val().translate((0,21,0)),parts['pad'].val().translate((0,-20,0)),parts['knob'].val().translate((25,-20,0))]).exportStl(str(extra/'test.stl'))
# Part coordinates are in mm. Y increases toward the front in drawings.
assembly=cq.Assembly(name='YuJuan')
solids=[]
scene=[]
def add(name,part,x,y,z,color,group=0):
    if isinstance(part,cq.Workplane): part=part.val()
    assert part.isValid(),name
    obj=part.translate((x,-y,z))
    assert obj.isValid()
    for label,prev in solids:
        b,c=obj.BoundingBox(),prev.BoundingBox()
        if any(getattr(b,k+'min')>=getattr(c,k+'max')-0.0001 or getattr(c,k+'min')>=getattr(b,k+'max')-0.0001 for k in 'xyz'):continue
        overlap=obj.intersect(prev).Volume()
        assert overlap<0.001,(name,label,overlap)
    solids.append((name,obj))
    rgb=[int(color[i:i+2],16)/255 for i in (0,2,4)]
    assembly.add(obj,name=name,color=cq.Color(*rgb))
    pts,faces=part.tessellate(.045,.16)
    scene.append([name,x,-y,z,color,group,[[round(k,3) for k in v.toTuple()] for v in pts],faces])

# Panel, base and tray cuts share the same coordinates as the assembly.
def circ(x,y,d):return (x,y,d,d,-1)
def slot(x,y,w,h,r=1):return(x,y,w,h,r)
def sheet(w,h):
    global svg
    svg=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}"><g fill="none" stroke="red" stroke-width="0.08">']
def save(name): (laser/name).write_text('\n'.join(svg+['</g></svg>']),encoding='utf8')
def board(name,u,v,outline,holes,x,y,z,color,group):
    def shape(t):
        a,b,w,h,r=t
        if r<0:
            svg.append(f'<circle cx="{u+a}" cy="{v+b}" r="{w/2}"/>')
            return P().center(a,-b).circle(w/2).extrude(3)
        svg.append(f'<rect x="{u+a-w/2:g}" y="{v+b-h/2:g}" width="{w}" height="{h}" rx="{r}"/>')
        if r==h/2 and w>h: return P().center(a,-b).slot2D(w,h).extrude(3)
        return block(w,h,3,r).translate((a,-b,0))
    voids=[shape(t) for t in holes]
    p=shape(outline)
    for void in voids:p=p.cut(void)
    add(name,p,x,y,z,color,group)
wood='DBB98B'
ink='233A43'
teal='168277'
steel='A4B2B7'
orange='EB713C'
green='186960'
cx,cy=109,108
feet=[(x,y) for x in (31,317) for y in (17,260)]
posts=[(x,y) for x in (17,201) for y in (230,264)]
# Keep the left front foot clear of panel fasteners.
aux=[(30,108),(193,108)]
base=[circ(x-170,y-138,3.5) for x,y in feet+posts+aux+[(298.5,120),(331.5,120)]]
for a,b,dx,dy in [(258,141,34,64),(258,26,6,13),(315,232,7,0),(315,105.5,10,0)]:
    for x in (a-dx,a+dx):
        for y in sorted({b-dy,b+dy}):base.append(slot(x-170,y-138,3.6,5))
base.append(slot(-6,-30,29,4.7,2.35))
sheet(600,300)
board('Base',175,148,slot(0,0,340,276,16),base,170,138,10,wood,0)
def tray(top):
    holes=[circ(0,t*17,3.5) for t in (-1,1)]
    holes.append(slot(0,0,27,9,4.5) if top else slot(0,0,21.6,4.7,2.35))
    board('Top' if top else 'Carrier',470 if top else 105,100 if top else 110,circ(0,0,180),holes,cx,cy,40 if top else 37,wood if top else ink,4 if top else 3)
tray(True)
panel=[circ(x-109,y-247,3.5) for x,y in posts]
panel += [slot(-58,0,23,21,.8),circ(-76,0,3.5),circ(-40,0,3.5),circ(58,0,8.3)]
for t in [-1,1]:
    for y in (-11.5,11.5):
        panel.extend([slot(11.5*t,y,3.8,3.6),circ(17*t,y,2.7)])
    for y in (-12,12):panel.append(slot(58+6*t,y,3.6,4))
panel+=[slot(0,-12,15,7)]
board('Panel',460,227,slot(0,0,204,50,9),panel,109,247,39,wood,2)
board('Brace',454,276,slot(0,0,192,32,4),[slot(55,0,29,4.7,2.35),circ(-79,0,3.5),circ(84,0,3.5)],109,108,7,wood,0)
save('wood-600x300.svg')
sheet(210,297)
tray(False)
save('acrylic-A4.svg')
for i,(x,y) in enumerate(feet+aux):add(f'Foot{i}',parts['foot' if i<4 else 'short'],x,y,0,ink)
for i,(x,y) in enumerate(posts):add(f'Post{i}',parts['post'],x,y,13,teal,1)
add('FixedPad',pad,164,108,13,teal,1)
beam=block(75,12,12,.4)
for x in (-32.5,-22.5,22.5,32.5):beam=hole(beam,x,0,4)
for x in [-3,3]:beam=beam.cut(cq.Workplane('XZ').center(x,6).circle(4.2).extrude(9,both=True))
add('LoadCell',beam,136.5,108,19,steel,2)
add('FreePad',pad,109,108,31,teal,3)
add('Hub',parts['hub'],109,108,43,teal,5)
for i,x in enumerate([104,114]):
    add(f'Head{i}',P().circle(3.6).extrude(4),x,108,40,steel,4)
    add(f'Bolt{i}',P().circle(1.95).extrude(16),x,108,24,steel,3)
for i,x in enumerate([159,169]):
    add(f'LowerHead{i}',P().circle(3.6).extrude(4),x,108,3,steel)
    add(f'LowerBolt{i}',P().circle(1.95).extrude(20),x,108,7,steel)
add('KeySeat',parts['seat'],51,247,32.6,teal,2)
add('KeyBody',block(13,6,6.5,.3),51,247,38,ink,2)
add('KeyLever',block(14,3,.5,.3),51,247,44.5,steel,2)
for i,x in enumerate([-5,0,5]):add(f'KeyTab{i}',block(1.5,.6,5,.2),51+x,247,33,steel,2)
for i,(x,y) in enumerate([(x,y) for x in (97.5,120.5) for y in (235.5,258.5)]):add(f'OledTube{i}',parts['spacer'],x,y,42,teal,2)
add('OledPCB',block(27,27,1.6,.8),109,247,46,'1D507A',2)
add('Glass',block(25,16,2,1),109,247,47.6,'102832',2)
add('DisplayHarness',block(11,3,18,.5),109,235,28,ink,2)
add('Pot',P().circle(9).extrude(12),167,247,27,steel,2)
add('PotLugs',block(13,6,6,.5),167,234.8,29,steel,2)
add('Thread',P().circle(3.6).extrude(8),167,247,39,steel,2)
add('Shaft',P().circle(3).extrude(9),167,247,47,steel,2)
add('Knob',parts['knob'],167,247,48,orange,2)
add('Breadboard',block(55,165,8.5,1),258,141,13,'E5ECE9',1)
add('HX711',block(24,16,1.6,1),258,26,13,green,1)
add('HXplug',block(17,11,3,.5),278.5,26,14.6,ink,1)
add('S2Stand',parts['s2'],315,120,13,teal,1)
add('S2Mini',block(25.4,34.3,1.6,1.8),315,120,50,'7A4291',1)
add('Chip',block(8,8,1,.5),315,120,51.6,ink,1)
add('USBPort',block(10,8,3.2,.6),315,134,51.6,steel,1)
add('USBPlug',block(15,30,8,2),315,153,49.2,ink,1)
for i,x in enumerate((304.84,325.16)):add(f'Header{i}',block(5.08,20.32,18,.3),x,121,32,ink,1)
for i,x in enumerate((306,324)):add(f'Button{i}',block(4,4,2,.5),x,134,51.6,'E7E6DE',1)
for i,z in enumerate((43,106)):add(f'ReelFlange{i}',tube(105,26,3),109,108,z,'526875',6)
add('SpoolCore',tube(38,26,60),109,108,46,ink,6)
add('PLA',tube(74,38,60),109,108,46,orange,6)
assembly.save(str(home/'Assembly.step'))
(home/'scene.json').write_text(json.dumps(scene,separators=(',',':')))
print('No volumetric interference:',len(solids),'nominal solids')

