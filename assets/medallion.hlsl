// BGRA output matches the CPU encoder. Constant layout shared with cinema.hlsl.
Texture2D logo:register(t0);
SamplerState smp:register(s0);
cbuffer Frame:register(b0){
    float4 screen,camera,music,param[35],tint[35];
}
struct V {float4 pos:SV_POSITION; float4 data:TEXCOORD;};
V vert(float4 p:POSITION,float4 d:TEXCOORD){V o;o.pos=p;o.data=d;return o;}
float rand2(float2 p){
    float3 q=frac(p.xyx*float3(.1031,.11369,.13787));
    q+=dot(q,q.yzx+19.19);
    return frac((q.x+q.y)*q.z);
}
float value(float2 p){
    float2 g=floor(p),f=frac(p); f=f*f*(3-2*f);
    return lerp(lerp(rand2(g),rand2(g+float2(1,0)),f.x),
                lerp(rand2(g+float2(0,1)),rand2(g+1),f.x),f.y);
}
float rough(float2 p){
    return .52*value(p)+.27*value(p*2.13)+.14*value(p*4.4)+.07*value(p*9);
}
float3 gilt(float f){
    float3 c=lerp(float3(.012,.065,.24),float3(.08,.58,1),saturate(f));
    return c+float3(.83,.45,.19)*pow(saturate(f),6);
}
float4 frag(V i):SV_TARGET{
    float4 d=i.data;
    if(d.w < -9)return float4(d.xyz,1); // articulated raven
    float2 q=d.xy;
    if(d.w < -3){
        float grit=rough(q*19)+.17*value(q*170);
        float shade=d.z<0?.21:.27+.65*d.z;
        return float4(float3(.54,.55,.57)*shade*(grit+.09),1);
    }
    const int id=33+GOLD;
    float t=tint[id].y;
    int mode=int(tint[id].x);
    float3 gold=float3(.1,.62,1);
    #if GOLD
    float2 uv=(float2(622,618)+float2(614,617)*q)/1254;
    float4 texel=logo.Sample(smp,uv);
    if(d.z>=0 || dot(q,q)<.99)clip(texel.a-.38);
    float3 base=texel.rgb/max(texel.a,.38);
    float3 metal=gold;
    #else
    float2 uv=(float2(617,627)+float2(611,618)*q)/1254;
    float3 base=logo.Sample(smp,uv).rgb;
    float3 metal=float3(1,.93,.84);
    #endif
    float band=q.x+.38*q.y+.68*d.w;
    float shine=exp(-band*band*30)*abs(d.w);
    float3 c=d.z<0?metal*(-d.z):base*d.z+metal*(.06+base*.85)*shine;
    if(t<1 && mode==1){
        // A viscous, moving meniscus. Its height gradient reflects a strip light.
        float2 flow=q*3.1+float2(0,t*3);
        float v=rough(flow+2.3*rough(flow-t*4));
        float fill=q.y-1.6+3.2*t+.82*(v-.5)+.1*sin(9*q.x+16*t);
        clip(fill);
        float slope=ddx(v)*tint[id].z;
        float reflection=.48+.43*cos(15*v+q.y*5+slope*.32);
        float3 hot=gilt(reflection)+float3(.65,.92,1)*exp(-fill*32);
        c=lerp(hot,c,smoothstep(.03,.72,fill+.7*smoothstep(.82,1,t)));
    }
    if(t<1 && mode==2){
        float r=length(q);
        float n=rough(q*4+t*.9);
        float vein=abs(rough(q*10+2*n)-.48);
        float cracks=exp(-vein*32);
        float pulse=frac(t*3);
        float strike=exp(-abs(r-pulse*1.6)*11);
        float heat=saturate(.17+cracks*.7+strike*.67+n*.4-t*.37);
        float3 lava=float3(.03,.035,.065)*n+float3(pow(heat,8),pow(heat,3),heat)*1.6;
        c=lerp(lava,c+gold*strike*.45,smoothstep(.16,.76,t-r*.18+.22*(n-.5)));
        c=lerp(c,base,smoothstep(.93,1,t));
    }
    if(mode==5 && t<1){
        c=lerp(gilt(saturate(dot(c,float3(.14,.66,.2))+.12))*d.z,c,smoothstep(.74,1,t));
        if(d.z<0)c=gold*(-d.z);
    }
    return float4(c,1);
}
