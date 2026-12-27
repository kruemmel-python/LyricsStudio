"""Blender background job: -- <KR-Blender-Studio> <assets> <blend output>."""
import bpy, sys, struct
from math import sin,cos,pi,sqrt
from mathutils import Vector
from pathlib import Path
root,assets,project=map(Path,sys.argv[sys.argv.index('--')+1:])
sys.path.insert(0,str(root))
from kr_blender import engine as kr
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.frame_end=20
sc.render.fps=60
ink=kr.material("Obsidian",(.012,.019,.034,1),.18,.38,"noise")
out=bytearray(b'KRFLY001')
for step in range(20):
    phase=step*2*pi/20
    verts=[];faces=[];tones=[]
    def grid(rows,tone=1):
        for i,row in enumerate(rows):
            j=len(verts)
            verts.extend(row)
            if i:
                for k in range(j,j+len(row)-1):
                    faces.append((k-len(row),k-len(row)+1,k+1,k))
                    tones.append(tone)
    def oval(center,r,tone=1,tilt=0):
        rows=[]
        for i in range(9):
            b=pi*(i/8-.5)
            row=[]
            for j in range(15):
                a=j*pi/7
                x=r[0]*cos(a)*cos(b)
                row.append((center[0]+x,center[1]+r[1]*sin(a)*cos(b),center[2]+r[2]*sin(b)+x*tilt))
            rows.append(row)
        grid(rows,tone)
    oval((0,0,0),(.46,.164,.18),1,.13)
    oval((.32,0,.088),(.22,.139,.149),1.1,.24)
    oval((.49,0,.15),(.168,.131,.142),1.12)
    # Thick, slightly hooked upper mandible and tapered lower mandible.
    grid([[(.56+.295*t,.085*(1-t)*cos(a*pi/6),.139-.075*t*t+.078*(1-t)*sin(a*pi/6))
           for a in range(13)] for t in (0,.25,.5,.75,.93,1)],.65)
    for side in (-1,1):
        oval((.542,side*.12,.177),(.017,.011,.016),-1)
        for layer in range(3):
            for k in range(17):
                v=(k+.5)/17
                primary=max(0,(v-.5)*2)
                length=(.48+.38*primary)*(1-.29*layer)
                rows=[]
                for i in range(9):
                    u=i/8
                    row=[]
                    for j in range(4):
                        w=j/1.5-1
                        span=.09+.91*v+length*u*(.25+.8*primary)+w*(.056+.044*primary)*(.06+.94*sin(pi*u)**.55)
                        chord=.24+.11*sin(pi*v)-.09*v-length*u*(1-.49*primary)
                        # Shoulder leads the wrist. The primaries trail on the upstroke.
                        angle=.24+.79*sin(phase-.37*span)
                        tip=angle-.12+.51*sin(phase-.88-.68*u)
                        y=min(span,.72)*cos(angle)+max(0,span-.72)*cos(tip)
                        z=min(span,.72)*sin(angle)+max(0,span-.72)*sin(tip)
                        z+=.06+.022*layer+.032*sin(u*pi)-.024*w*w-.012*u
                        row.append((chord,side*y,z))
                    rows.append(row)
                grid(rows,.76+.12*layer+.18*sin(15*k))
    for k in range(-5,6):
        grid([[(-.24-u*(.68-.038*abs(k)),k*.047*u+w*.065*(.2+.8*sin(pi*u)**.45),-.038-.036*u-.009*abs(k)-.01*w*w)
            for w in (-1,0,1)] for u in (0,.3,.6,.85,1)],.83)
    bird=kr.mesh('Corvus_%02d'%step,verts,faces)
    bird.data.materials.append(ink)
    bird.data.calc_loop_triangles()
    for f,hidden in [(step,True),(step+1,False),(step+2,True)]:
        for attr in ('hide_render','hide_viewport'):
            setattr(bird,attr,hidden)
            bird.keyframe_insert(data_path=attr,frame=f)
    tris=bird.data.loop_triangles
    if step==0:
        count=len(tris)*3
        out.extend(struct.pack('<I',count))
    assert count==len(tris)*3
    for tri in tris:
        n=tri.normal
        tone=tones[tri.polygon_index]
        c=tone*(.15+.68*abs(n.dot(Vector((-.23,.42,.88))))**4+.23*abs(n.y))
        for idx in tri.vertices:
            out.extend(struct.pack('<4f',*bird.data.vertices[idx].co,c if tone>0 else -1))
sc.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(project))
(assets/'Ravens.krfx').write_bytes(out)
print('Ravens',count,len(out))
