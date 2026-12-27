// Linear intermediates are used for halo energy. Source and display use sRGB.
Texture2D<float4> picture:register(t0);
Texture2D<float4> atlas:register(t1);
Texture3D<float4> flow:register(t2);
Texture3D<float4> atmosphere:register(t3);
SamplerState edgeSampler:register(s0);
SamplerState repeatSampler:register(s1);
RWTexture2D<float4> result:register(u0);
cbuffer Frame:register(b0){
    float4 screen; // width, height, output time, duration
    float4 camera; // stabilization offset, focus position
    float4 music;  // drop envelope, build, bass transient, kick
    float4 param[35]; // strength, local clock, spatial scale, speed
    float4 tint[35];
}
#define FX(i) param[i].x
#define TM(i) param[i].y
#define SZ(i) param[i].z
#define COL(i) tint[i].xyz
#define TAU 6.28318530718
float hash(float2 p){
    float3 q=frac(p.xyx*float3(.1031,.11369,.13787));
    q+=dot(q,q.yzx+19.19);
    return frac((q.x+q.y)*q.z);
}
float stroke(float2 p,float2 a,float2 b){
    float2 v=b-a;
    return length(p-a-v*saturate(dot(p-a,v)/dot(v,v)));
}
float glyph(float2 p,int k){
    // Angular staves and branches in a slowly rotating inscription.
    int masks[12]={21,73,109,66,25,118,37,42,82,13,121,103};
    int m=masks[k%12];
    float d=2;
    if(m&1)d=min(d,stroke(p,float2(0,-.8),float2(0,.8)));
    if(m&2)d=min(d,stroke(p,float2(-.54,-.74),float2(.54,.74)));
    if(m&4)d=min(d,stroke(p,float2(0,0),float2(.54,-.74)));
    if(m&8)d=min(d,stroke(p,float2(0,0),float2(-.54,-.74)));
    if(m&16)d=min(d,stroke(p,float2(0,.6),float2(.54,-.12)));
    if(m&32)d=min(d,stroke(p,float2(0,-.74),float2(.54,0)));
    if(m&64)d=min(d,stroke(p,float2(-.54,.74),float2(.54,-.74)));
    return exp(-d*16)+.68*exp(-d*d*135);
}
float3 source(float2 uv){return picture.SampleLevel(edgeSampler,uv,0).rgb;}
float lum(float3 c){return dot(c,float3(.2126,.7152,.0722));}
float noise(float3 p){return dot(flow.SampleLevel(repeatSampler,p,0),float4(.48,.28,.16,.08));}
float halo(float2 v,float width){return 1/(1+dot(v,v)*width);}
float3 blur(float2 uv,float radius){
    float3 c=0;
    [unroll] for(int j=0;j<12;j++){
        float a=j*2.399963;
        float2 offset=float2(cos(a),sin(a))*sqrt(j+.6)*.31*radius;
        c+=source(uv+offset*float2(screen.y/screen.x,1));
    }
    return c/12;
}
// Three independent parallax planes. Sparse cell IDs keep particles stable during playback.
float particles(float2 p,int id,float2 velocity,float density,float radius){
    float sum=0;
    [unroll] for(int k=0;k<3;k++){
        float z=1+k*.62, t=TM(id);
        float2 xy=(p*density/SZ(id)-velocity*t)/z+float2(12.1*k+id,71.3*k);
        float2 cell=floor(xy);
        float rnd=hash(cell);
        float2 d=frac(xy)-.5-.56*(float2(rnd,hash(cell+14.21))-.5);
        d.x+=.105*sin(2.2*t+TAU*rnd+cell.y);
        float r=radius*(.37+.63*hash(cell+32));
        float a=dot(d,d)/(r*r);
        float energy=exp(-a)+.15*exp(-a*.07);
        if(id==22) energy+=.7*exp(-abs(d.x*d.y)*4500-length(d)*12);
        if(id==20 || id==15 || id==22) energy*=pow(saturate(.52+.48*sin(t*(1.8+rnd)+rnd*42)),3);
        sum+=energy*(.47+.24*k);
    }
    return sum;
}
float3 foliage(float3 c,float2 p,int id){
    [unroll] for(int k=0;k<3;k++){
        float z=.72+.58*k,t=TM(id);
        float2 grid=(p*4.8/SZ(id)-float2(.21,.93)*t)/z+float2(k*15.3,id);
        float2 cell=floor(grid);
        float r=hash(cell+5.7);
        float2 local=frac(grid)-.5;
        local+=float2(.13*sin(t*2+36*r)+.1*(r-.5),.22*(hash(cell)-.5));
        float size=(.07+.18*r)*(1+.12*k);
        float a=r*TAU+t*(.4+r);
        float2 q=float2(local.x*cos(a)+local.y*sin(a),local.y*cos(a)-local.x*sin(a))/size+.5;
        if(all(q>=0)&&all(q<1)){
            float n=floor(frac(.12*t*(r+1)+r*5)*32);
            float2 st=(float2(fmod(n,8),floor(n/8)+(id==32?4:0))+q)/8;
            float4 tex=atlas.SampleLevel(edgeSampler,st,0);
            c=lerp(c,tex.rgb*COL(id),tex.a*FX(id));
        }
    }
    return c;
}
[numthreads(8,8,1)]
void main(uint3 tid:SV_DispatchThreadID){
    if(any(tid.xy>=uint2(screen.xy)))return;
    float2 uv=(tid.xy+.5)/screen.xy;
    float2 aspect=float2(screen.x/screen.y,1);
    float2 p=(uv-.5)*aspect;
    float t=screen.z;
    float2 q=uv;
    float zoom=1+FX(29)*(.058+.046*sin(TM(29)*.87))*SZ(29)+.046*music.w;
    float shake=FX(28)*.012*SZ(28)+.009*music.z;
    float2 jitter=shake*float2(sin(TM(28)*43+3),sin(TM(28)*58));
    q=(q-.5)/(zoom+.075*FX(8)+shake*3)+.5+jitter+camera.xy;
    if(FX(30)>0){
        float glitchTime=floor(TM(30)*15);
        float band=hash(float2(floor(q.y*32/SZ(30)),glitchTime));
        q.x+=FX(30)*step(.81,band)*.08*(hash(float2(glitchTime,1))-.5);
    }
    float wave=0;
    if(FX(19)>0 || music.x>0){
        float age=music.x>0?1-music.x:frac(TM(19)*.36);
        float r=length(p);
        float d=r-age*1.35*SZ(19);
        wave=exp(-abs(d)*28)*(1-age)*max(music.x,FX(19));
        q+=p/max(.01,r)*sin(d*82)*wave*.038;
    }
    float3 c=lerp(source(q),source(float2(1-q.x,q.y)),FX(26));
    if(FX(7)>0){
        float f=smoothstep(.12,.48,length((uv-camera.zw)*aspect)/SZ(7));
        c=lerp(c,blur(float2(lerp(q.x,1-q.x,FX(26)),q.y),.016*f),FX(7)*f);
    }
    float l=lum(c);
    c=lerp(c,(c-.5)*1.12+.5+lerp(float3(-.064,.028,.054),float3(.1,.025,-.054),l)*COL(0),FX(0));
    c=lerp(c,c*float3(1.11,1.016,.86)+float3(.28,.136,.045)*COL(1)*halo((uv-float2(.18,.22))/SZ(1),5),FX(1));
    c=lerp(c,pow(saturate(c),1.46)*float3(.34,.52,.78)*COL(2)+float3(.014,.02,.062),FX(2));
    c=lerp(c,lerp(lum(c).xxx,c,1.46)*1.08-.025,FX(25));
    if(FX(3)>0 || FX(31)>0){
        float3 b=blur(q,.021*SZ(3))*.67+blur(q,.052*SZ(3))*.33;
        c+=smoothstep(.42,.95,lum(b))*b*FX(3)*.74*COL(3);
        c+=FX(31)*COL(31)*(abs(lum(c)-lum(b))+.28*lum(b))*lerp(float3(0,1,1.4),float3(1.5,0,.85),q.x);
    }
    if(FX(4)>0){
        float2 pos=float2(-.33+.13*sin(.37*TM(4)),-.24+.05*cos(.47*TM(4)));
        float2 v=(p-pos)/SZ(4);
        float3 glare=float3(1,.72,.44)*halo(v,152)+float3(.42,.63,1)*halo(v*float2(.15,6),530);
        glare+=float3(.26,.64,.64)*halo(p+pos*.67,285)+float3(.57,.21,.07)*halo(p+pos*1.44,90);
        glare+=.14*exp(-100*abs(length(v)-.31));
        c+=FX(4)*COL(4)*glare+FX(4)*(.33+FX(6))*COL(4)*float3(.16,.3,.46)*halo(v*float2(.12,12),350);
    }
    if(FX(18)>0){
        float3 xyz=float3(p/SZ(18)*.65,.018*TM(18));
        float g=noise(xyz+noise(xyz*1.8));
        float core=exp(-4*abs(p.y-p.x*.28+.19*sin(6*g)));
        c+=FX(18)*COL(18)*(core*pow(g,2)*lerp(float3(.14,.43,1.35),float3(1.5,.18,.61),g)
            +particles(p,18,float2(.08,-.05),38,.032)*float3(.82,.9,1));
    }
    if(FX(17)>0){
        float2 v=uv-float2(.23,-.24);
        float a=atan2(v.x,v.y)/SZ(17);
        float s=noise(float3(a,.036*TM(17),.2));
        c+=FX(17)*COL(17)*float3(1,.93,.73)*pow(s,2.4)*1.84*exp(-length(v)*1.16);
    }
    if(FX(10)>0){
        float h=1-uv.y;
        float3 f=float3(p.x*.91/SZ(10),h+.28*sin(p.x*3)*.08,.14*TM(10));
        f.y-=TM(10)*.24;
        float n=noise(f);
        f.x+=(n-.5)*.24;
        float4 animated=atmosphere.SampleLevel(repeatSampler,float3(uv.x,min(.995,1-h/SZ(10)),TM(10)*.25),0);
        float heat=saturate(.6*(noise(f*float3(2.7,.74,1))-.18-h*1.52/SZ(10))+
            animated.r*saturate(1-h/SZ(10))*.91);
        float3 flame=lerp(float3(.92,.095,.006),float3(1.2,.92,.35),pow(heat,1.83));
        c=lerp(c,flame*COL(10),FX(10)*smoothstep(.01,.46,heat));
        c+=FX(10)*COL(10)*float3(1,.34,.06)*(particles(p,10,float2(1,-4),14,.025)+heat*.4+animated.b*.6)*uv.y;
    }
    if(FX(11)>0){
        float depth=0;
        [unroll] for(int j=0;j<6;j++){
            float3 xyz=float3(p*float2(.44,1.24)/SZ(11)*(1+j*.077),.16*j);
            xyz.x-=.034*TM(11);xyz.z+=.023*TM(11);
            xyz.y+=noise(xyz*.72)*.32;
            depth+=max(0,noise(xyz)-.31);
        }
        float billows=atmosphere.SampleLevel(repeatSampler,float3(uv,TM(11)*.065),0).g;
        float mist=1-exp(-depth*(.09+.61*uv.y*uv.y)-billows*.58);
        c=lerp(c,COL(11)*float3(.74,.82,.9),mist*FX(11));
    }
    if(FX(12)>0){
        float rain=0;
        [unroll] for(int k=1;k<=3;k++){
            float2 d=float2(p.x+p.y*.19,p.y)*float2(68,6)/SZ(12)/k;
            d.y-=TM(12)*(3+k*.68);
            float seed=hash(floor(d));
            float2 v=frac(d)-float2(.16+seed*.68,.5);
            rain+=step(.57,seed)*exp(-abs(v.x)*21-abs(v.y)*7);
        }
        float wet=pow(saturate(uv.y),7);
        c+=FX(12)*COL(12)*(.68*rain+.28*wet*source(float2(q.x,1.38-q.y)));
    }
    if(FX(13)>0)c+=COL(13)*FX(13)*particles(p,13,float2(1.4,2.4),17,.068);
    if(FX(14)>0){
        float cycle=TM(14)/5.7;
        float age=frac(cycle);
        float flash=exp(-age*48)+.45*exp(-abs(age-.041)*148);
        float x=.15+.7*hash(float2(floor(cycle),3));
        float branch=noise(float3(uv.y*1.2,floor(cycle)*.16,.5))-.5;
        float d=abs(uv.x-x-branch*.57-.02*(hash(float2(floor(uv.y*155),floor(cycle)))-.5));
        c+=COL(14)*FX(14)*flash*float3(.74,.84,1)*(.36+2.6*exp(-250*d/SZ(14))*(1-uv.y));
    }
    if(FX(15)>0)c+=FX(15)*COL(15)*float3(1,.77,.44)*particles(p,15,float2(.4,-1.23),27,.049);
    if(FX(16)>0){
        float4 embers=atmosphere.SampleLevel(repeatSampler,float3(uv,TM(16)*.25),0);
        c=lerp(c,float3(.14,.11,.08),embers.a*FX(16));
        c+=FX(16)*COL(16)*float3(1,.32,.067)*(particles(p,16,float2(2.3,-4.87),16,.055)+embers.b);
    }
    if(FX(20)>0)c+=FX(20)*COL(20)*float3(.86,1,.29)*particles(p,20,float2(.44,-.38),6,.062);
    if(FX(21)>0)c=foliage(c,p,21);
    if(FX(32)>0)c=foliage(c,p,32);
    if(FX(22)>0)c+=FX(22)*COL(22)*float3(1,.81,.56)*particles(p,22,float2(.07,-.18),10,.047);
    c+=wave*COL(19)*.45+.16*music.x;
    c=lerp(c,lum(c).xxx*COL(24),FX(24));
    c*=1-FX(23)*smoothstep(.18,.79,length(uv-.5)/SZ(23));
    c+=FX(5)*.135*(hash(floor(uv*screen.xy/SZ(5))+floor(TM(5)*30))-.5);
    // Roll off bright overlapping light layers without changing ungraded frames.
    float3 shoulder=max(0,c-.73);
    float light=saturate(FX(3)+FX(4)+FX(14)+FX(17)+FX(18)+FX(31)+music.x);
    c=lerp(c,min(.73,c)+.27*shoulder/(shoulder+.27),light);
    // Matching metal light behind each fractured emblem.
    [unroll] for(int emblem=33;emblem<=34;++emblem){
        float age=TM(emblem);
        float4 cfg=tint[emblem];
        int mode=int(cfg.x);
        if(FX(emblem)>0 && mode>0 && age<0){
            float2 q=(float2(tid.xy)+.5-.5*screen.xy)/cfg.z;
            float t=cfg.y,r=length(q),clock=cfg.w;
            float3 glow=0;
            float fadeIn=smoothstep(0,.18,t);
            float fadeOut=1-smoothstep(.72,1,t);
            float3 amber=float3(1,.44,.055);
            if(mode==6){
                float angle=atan2(q.y,q.x+.00001)/TAU;
                float2 polar=float2(frac(angle+.055*clock)*32,r);
                if(r>.88 && r<1.46){
                    float rune=glyph(float2(frac(polar.x)-.5,r-1.11)*float2(1.46,10.4),int(polar.x));
                    glow+=float3(1,.76,.25)*rune;
                }
                float rim=min(abs(r-1),abs(r-1.22));
                float fire=noise(float3(q*.55,clock*.52))+.24*noise(float3(q*1.4,clock*.8));
                float flame=exp(-max(0,r-1.22)*8)*smoothstep(.42,.82,fire)*smoothstep(1.17,1.24,r);
                glow+=amber*(1.55*exp(-rim*100)+.38*exp(-rim*14)+2.4*flame);
                glow*=fadeIn*(1-smoothstep(-.4,0,age));
            }else if(mode==2 || mode==1){
                float pulse=frac(3*t);
                float strike=mode==2?exp(-pulse*5):.23;
                float a=atan2(q.y,q.x+.00001);
                float n=hash(float2(floor(a*58),floor(t*3)));
                float spark=exp(-abs(r-.78-pulse*(.35+1.65*n))*32)*step(.78,n);
                glow=amber*(exp(-abs(r-.87)*3)*(.37+strike)+spark*1.6)*fadeIn*fadeOut;
                if(mode==1){
                    float level=q.y-1.6+3.2*t+.16*sin(8*q.x+11*t);
                    glow=amber*(.4*exp(-abs(level)*4)+.26*smoothstep(-.2,.3,level))*exp(-r*r)*fadeIn*fadeOut;
                }
            }else if(mode==3){
                glow=float3(.24,.44,.7)*fadeIn*fadeOut*exp(-r*r*.74);
            }else if(mode==4){
                float dust=noise(float3(q*.45,clock*.14));
                glow=float3(.76,.55,.31)*smoothstep(.23,.52,t)*fadeOut*dust*exp(-abs(r-1.6*t)*2);
            }
            c+=glow*FX(emblem);
        }
        if(mode!=5 && FX(emblem)>0 && age>=0 && age<.65){
            float2 delta=(float2(tid.xy)+.5-.5*screen.xy)/(min(screen.x,screen.y)*SZ(emblem));
            float r=length(delta);
            float ring=(r-.14-age*2.7)/(.038+age*.18);
            float energy=.97*exp(-age*10-r*r*5)+.37*exp(-ring*ring-age*6);
            float3 metal=emblem==33?float3(.65,.85,1):float3(1,.62,.18);
            c+=metal*energy*FX(emblem);
        }
    }
    c*=1-FX(27);
    result[tid.xy]=float4(saturate(c.bgr),1);
}
