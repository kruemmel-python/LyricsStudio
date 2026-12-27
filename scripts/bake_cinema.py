"""Run inside Blender with -- <KR-Blender-Studio> <application assets>."""
from pathlib import Path
import math, sys
import bpy
import numpy as np
from math import sin, cos, pi
root, assets = map(Path, sys.argv[sys.argv.index("--")+1:])
sys.path.insert(0,str(root))
from kr_blender import engine as kr
project=root/"projects"/"KlanggeistCinema220"
project.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
# Bake 32 views each of a curled rose petal and a cupped autumn leaf.
# One orthographic exposure keeps the animated sprites under identical light.
for kind in range(2):
    material=kr.material(("Rose","Copper")[kind],[(.72,.035,.085,1),(.85,.28,.022,1)][kind],0,.44,"noise")
    for frame in range(32):
        v=[]; f=[]
        for i in range(21):
            t=i/20
            for j in range(13):
                a=(j-6)/6
                if kind:
                    r=.48*sin(pi*t)**.82*(1+.07*sin(55*t))
                    p=(a*r,.22*(a*a+.45*sin(pi*t))+.15*t*a,1.56*(t-.5))
                else:
                    r=(.35+.46*t)*sin(pi*t)**.57
                    p=(a*r,.28*a*a+.25*t*t+.11*sin(6*t+2*a),1.2*(t-.5)-.08*cos(4*a)*t)
                v.append(p)
                n=len(v)-1
                if i and j:f.append((n-14,n-13,n,n-1))
        ob=kr.mesh(f"Flight_{kind}_{frame:02d}",v,f)
        for poly in ob.data.polygons:poly.use_smooth=True
        ob.data.materials.append(material)
        ob.modifiers.new("Edge","SOLIDIFY").thickness=.009
        ob.location=((frame%8-3.5)*2,0,(3.5-frame//8-kind*4)*2)
        angle=2*pi*frame/32
        ob.rotation_euler=(.7*sin(angle),.45*cos(2*angle),angle)
bpy.context.view_layer.update()
kr.scene_setup({"view":"front","fps":24,"distance":36,"target":(0,0,0)})
cam=sc.camera
cam.location=(0,-36,0);kr.aim(cam,(0,0,0));cam.data.ortho_scale=16
kr.render_settings(1024)
sc.render.image_settings.color_mode="RGBA";sc.render.film_transparent=True
sc.cycles.samples=6
sc.render.filepath=str(project/"flight.png")
bpy.ops.wm.save_as_mainfile(filepath=str(project/"Flight.blend"))
bpy.ops.render.render(write_still=True)
image=bpy.data.images.load(sc.render.filepath)
rgba=np.empty(1024*1024*4,dtype=np.float32);image.pixels.foreach_get(rgba)
rgba=rgba.reshape(1024,1024,4)[::-1].copy()
rgba[:,:,:3]=np.power(np.clip(rgba[:,:,:3],0,1),1/2.2)
assert (rgba[:,:,3]>.3).sum()>30000
# Periodic 3D flow field. Each channel contains an independent scale of
# turbulence. The editor samples multiple depths with time-dependent advection.
rng=np.random.default_rng(20261227)
def field(n):
    v=rng.random((n,n,n),dtype=np.float32)
    u=np.arange(128,dtype=np.float32)*n/128
    idx=u.astype(int);a=u-idx;a=(a*a*(3-2*a)).astype(np.float32)
    for k in range(3):
        fac=a.reshape([128 if i==k else 1 for i in range(3)])
        v=np.take(v,idx,axis=k)*(1-fac)+np.take(v,(idx+1)%n,axis=k)*fac
    return v
noise=np.stack([field(n) for n in (4,9,19,45)],axis=-1)
with (assets/"Cinema.krfx").open("wb") as stream:
    stream.write(b"KRFX220\0")
    stream.write((rgba*255+.5).astype("uint8").tobytes())
    stream.write((noise*255+.5).astype("uint8").tobytes())
print("Baked KR Blender Studio atlas and 128-cubed field",project)
# Looping 4-second atmospheric animation. 3D particles travel on continuous
# helices in the camera frustum. Ray samples use the same periodic volume
# as the editor so the fine detail can move independently of the baked pass.
from mathutils import Vector
from bpy_extras.object_utils import world_to_camera_view
sc.render.resolution_x=256;sc.render.resolution_y=128
sc.frame_start=1;sc.frame_end=96
cam.data.type="PERSP";cam.data.lens=48;cam.location=(0,-6,0)
bpy.context.view_layer.update()
particles=[]
for k in range(220):
    particles.append((rng.random(),rng.uniform(-4,4),rng.uniform(-2.2,3.8),
                      rng.uniform(.04,.31),rng.random()*2*pi,rng.integers(1,4)))
y,x=np.mgrid[0:128,0:256].astype(np.float32)
x/=256;y=1-y/128
def sample(a,b,c):
    return noise[(c*128).astype(int)%128,(b*128).astype(int)%128,(a*128).astype(int)%128,:]
def volume(u,v,s):
    value=sample(u,v,s)
    return value[:,:,0]*.45+value[:,:,1]*.29+value[:,:,2]*.18+value[:,:,3]*.08
def bake(t):
    fire=np.zeros_like(y)
    smoke=np.zeros_like(y)
    for k in range(5):
        d=.074*k+.04*sin(t*2*pi)
        q=x*1.72+d
        r=y*.56-t
        wobble=volume(q,r,np.full_like(x,d))
        density=volume(q+.31*wobble,r+.1*wobble,wobble*.37+d)
        heat=np.maximum(0,(density-.18)*2.1-y*3.1)
        fire=np.maximum(fire,heat*(1-k*.09))
        h=volume(x+t+d,y*.7+.27*wobble,wobble*.24+d)
        smoke+=np.maximum(0,h-.3)*np.power(1-y,1.35)
    glow=np.zeros_like(y);ash=np.zeros_like(y)
    for n,(offset,a,b,r,phase,speed) in enumerate(particles):
        u=(offset+t*speed)%1
        ang=u*2*pi+phase
        loc=Vector((a+r*cos(ang)+u*.42,b+r*sin(ang),4*u-2))
        point=world_to_camera_view(sc,cam,loc)
        px=point.x*256;py=(1-point.y)*128
        if not(0<=px<256 and 0<=py<128):continue
        X,Y=int(px),int(py)
        region=np.s_[max(Y-4,0):Y+5,max(X-4,0):X+5]
        dx=x[region]*256-px;dy=(1-y[region])*128-py
        rad=4.2/point.z
        strength=sin(pi*u)**.6*(.68+.32*sin(ang*5))
        if n%3:
            glow[region]+=strength*np.exp(-(dx*dx+.39*dy*dy)/rad**2)
        else:
            ash[region]+=strength*np.exp(-((dx*cos(ang)+dy*sin(ang))**2*4+.4*(dx*dx+dy*dy))/rad**2)
    return np.uint8(np.clip(np.stack([fire,smoke,glow,ash],axis=-1),0,1)*255)
with (assets/"Cinema.krfx").open("ab") as stream:
    for frame in range(96):
        sc.frame_set(frame+1)
        stream.write(bake(frame/96).tobytes())
print("96 animated atmosphere frames baked")
