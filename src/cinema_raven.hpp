#pragma once
#include "cinema.hpp"
#include "cinema_flight.hpp"
#include <wincodec.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#pragma comment(lib,"windowscodecs.lib")
#pragma comment(lib,"ole32.lib")

namespace kg {
template<bool Gold> class Medallion {
    struct Point {float x,y;};
    using Polygon=std::vector<Point>;
    struct Piece { Point center; Polygon outline; float direction,speed,vz,spin,roll; };
    struct Vertex {float x,y,z,w,u,v,light,shine;};
    std::vector<Vertex> vertices;
    const std::vector<Piece>* pieces{};
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11Buffer> buffer;
    ComPtr<ID3D11ShaderResourceView> image;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11DepthStencilView> depth;
    ComPtr<ID3D11BlendState> blend;
    ComPtr<ID3D11RasterizerState> raster;
    static constexpr float tau=6.28318530718f;
    static const Polygon& Circle(){
        static const Polygon circle=[]{
            Polygon p;
            for(int i=0;i<256;++i)p.push_back({cosf(tau*i/256),sinf(tau*i/256)});
            return p;
        }();
        return circle;
    }
    // Clip the disc by the perpendicular bisectors of the other seeds.
    // The fixed seed keeps cuts, seeks and exports on identical trajectories.
    static std::vector<Piece> Fracture(const std::vector<BYTE>& pixels,bool stone=false){
        unsigned seed=4711;
        auto random=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)/16777216.f;};
        std::vector<Piece> cells;
        for(int attempts=0;cells.size()<(stone?245u:1000u);++attempts){
            if(attempts>50000)throw std::runtime_error("Emblem: unzureichende Bilddeckung");
            float a=tau*random(),r=sqrtf(random())*.9999f;
            Point center{r*cosf(a),r*sinf(a)};
            if(stone){
                center={2*random()-1,2*random()-1};
                a=atan2f(center.y,center.x);
            }else if constexpr(Gold){
                const int x=int(622+614*center.x),y=int(618+617*center.y);
                if(pixels[4*(y*1254+x)+3]<200)continue;
            }
            cells.push_back({center,{},a+.85f*(random()-.5f),
                             1.25f+4.8f*random(),3.4f-6.8f*random(),5+16*random(),16*random()-8});
        }
        Polygon tmp;
        for(auto& cell:cells){
            auto& p=cell.outline;
            if(stone)p={{-1,-1},{1,-1},{1,1},{-1,1}};else p=Circle();
            const auto o=cell.center;
            for(const auto& other:cells){
                if(&other==&cell)continue;
                const float dx=other.center.x-o.x,dy=other.center.y-o.y;
                auto dist=[&](Point q){return (q.x-o.x)*dx+(q.y-o.y)*dy-.5f*(dx*dx+dy*dy);};
                Point prev=p.back();
                float d=dist(prev);
                tmp.clear();
                for(auto q:p){
                    float next=dist(q);
                    if((next>0)!=(d>0)){
                        float k=d/(d-next);
                        tmp.push_back({prev.x+(q.x-prev.x)*k,prev.y+(q.y-prev.y)*k});
                    }
                    if(next<=0)tmp.push_back(q);
                    prev=q;d=next;
                }
                p.swap(tmp);
            }
        }
        return cells;
    }
    static void Check(HRESULT hr){
        if(FAILED(hr))throw std::runtime_error("3D-Emblem: "+std::to_string(hr));
    }
    void Init(ID3D11Device* dev,ID3D11DeviceContext* ctx,ID3D11Texture2D* output,UINT width,UINT height){
        ComPtr<IWICImagingFactory> factory;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> convert;
        Check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
        const auto path=fs::path(ExeDirectory())/L"assets"/(Gold?L"KR-Emblem.png":L"Rabenbund.png");
        Check(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder));
        Check(decoder->GetFrame(0,&frame));Check(factory->CreateFormatConverter(&convert));
        Check(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        UINT w{},h{};Check(convert->GetSize(&w,&h));
        if(w!=1254||h!=1254)throw std::runtime_error("3D-Emblem: falsche Bildgroesse");
        std::vector<BYTE> pixels(w*h*4);
        Check(convert->CopyPixels(nullptr,w*4,w*h*4,pixels.data()));
        static const auto cells=Fracture(pixels);
        pieces=&cells;
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=w;desc.Height=h;desc.ArraySize=desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> tex,ds;
        Check(dev->CreateTexture2D(&desc,nullptr,&tex));
        Check(dev->CreateShaderResourceView(tex.Get(),nullptr,&image));
        ctx->UpdateSubresource(tex.Get(),0,nullptr,pixels.data(),w*4,0);
        ctx->GenerateMips(image.Get());
        desc.Width=width;desc.Height=height;desc.MipLevels=1;desc.MiscFlags=0;
        desc.Format=DXGI_FORMAT_D32_FLOAT;desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        Check(dev->CreateTexture2D(&desc,nullptr,&ds));
        Check(dev->CreateDepthStencilView(ds.Get(),nullptr,&depth));
        Check(dev->CreateRenderTargetView(output,nullptr,&target));
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
        Check(dev->CreateRasterizerState(&rd,&raster));
        D3D11_BLEND_DESC bd{};
        auto& rt=bd.RenderTarget[0];rt.BlendEnable=TRUE;
        rt.SrcBlend=D3D11_BLEND_BLEND_FACTOR;rt.DestBlend=D3D11_BLEND_INV_BLEND_FACTOR;
        rt.BlendOp=rt.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        rt.SrcBlendAlpha=D3D11_BLEND_ONE;rt.DestBlendAlpha=D3D11_BLEND_ZERO;
        rt.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        Check(dev->CreateBlendState(&bd,&blend));
        const auto shader=fs::path(ExeDirectory())/L"assets"/L"medallion.hlsl";
        auto compile=[&](const char* entry,const char* profile){
            ComPtr<ID3DBlob> code,errors;
            const D3D_SHADER_MACRO flags[]={{"GOLD",Gold?"1":"0"},{nullptr,nullptr}};
            HRESULT hr=D3DCompileFromFile(shader.c_str(),flags,nullptr,entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL2,0,&code,&errors);
            if(FAILED(hr)&&errors)throw std::runtime_error(static_cast<const char*>(errors->GetBufferPointer()));
            Check(hr);return code;
        };
        auto v=compile("vert","vs_5_0"),p=compile("frag","ps_5_0");
        Check(dev->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
        Check(dev->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC fields[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0}};
        Check(dev->CreateInputLayout(fields,2,v->GetBufferPointer(),v->GetBufferSize(),&layout));
        D3D11_BUFFER_DESC b{};b.ByteWidth=140000*sizeof(Vertex);b.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        b.Usage=D3D11_USAGE_DYNAMIC;b.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        Check(dev->CreateBuffer(&b,nullptr,&buffer));
    }
    // Extrude the convex face. Clip space w is the distance from the lens.
    void Solid(const Polygon& outline,Point origin,float x,float y,float z,float yaw,float roll,
               float sx,float sy,bool broken,float flash,bool stone=false){
        const float c=cosf(yaw),s=sinf(yaw),cr=cosf(roll),sr=sinf(roll);
        const float front=c>=0?-1.f:1.f,half=stone?.058f:broken?.012f:.044f;
        const float light=.48f+.52f*fabsf(c)+flash;
        auto project=[&](Point q,float side){
            float dx=q.x-origin.x,dy=q.y-origin.y;
            if(stone){dx*=.968f;dy*=.968f;}
            float u=dx*c+side*half*s;
            float distance=z-dx*s+side*half*c;
            return Vertex{(x+cr*u-sr*dy)*sx,-(y+sr*u+cr*dy)*sy,distance-.25f,distance,
                          !broken&&c<0?-q.x:q.x,q.y,light,stone?-5.f:s};
        };
        auto center=project(origin,front);
        Point prev=outline.back();
        auto a=project(prev,front),b=project(prev,-front);
        for(auto q:outline){
            auto next=project(q,front),back=project(q,-front);
            vertices.insert(vertices.end(),{center,a,next});
            auto edge=a,farEdge=next;
            float angle=atan2f(q.y-prev.y,q.x-prev.x)+roll;
            float sheen=.24f+.32f*fabsf(cosf(angle))+.46f*powf(fabsf(sinf(angle+.5f)),10.f);
            if(!broken)sheen*=.8f+.2f*cosf(angle*128);
            edge.light=farEdge.light=b.light=back.light=-sheen-flash;
            vertices.insert(vertices.end(),{edge,b,back,edge,back,farEdge});
            a=next;b=back;prev=q;
        }
    }
public:
    void Draw(ID3D11Device* dev,ID3D11DeviceContext* ctx,ID3D11Texture2D* output,int width,int height,
              int bars,double age,const Layer& layer,float alpha){
        if(!buffer)Init(dev,ctx,output,UINT(width),UINT(height));
        const float diameter=(layer.style==EmblemStyle::Runes?.67f:.87f)*float(std::min(width,height-2*bars))*layer.scale;
        const float sx=diameter*5.f/float(width),sy=diameter*5.f/float(height);
        const double flight=3./layer.speed;
        const float elapsed=float((age-flight-3.)*layer.speed);
        vertices.clear();
        const auto style=layer.style;
        const float u=Clamp01(float(age/flight)),smooth=u*u*(3-2*u);
        auto disc=[&](float size,float turn=0,float roll=0){
            if(size>.001f)Solid(Circle(),{},0,0,5.f/size+.044f,turn,roll,sx,sy,false,0);
        };
        auto scatter=[&](float t){
            for(const auto& part:*pieces){
                const float travel=part.speed*t;
                const float x=part.center.x+travel*cosf(part.direction);
                const float y=part.center.y+travel*sinf(part.direction)+1.55f*t*t;
                const float z=5.f+part.vz*t;
                if(z<.36f)continue;
                Solid(part.outline,part.center,x,y,z,t*part.spin,t*part.roll,sx,sy,true,.92f*expf(-t*11));
            }
        };
        if(style==EmblemStyle::Assemble){
            if(u<1){
                alpha*=Clamp01(u*5);
                scatter(1.9f*(1-smooth));
            }else{
                disc(1);
                alpha*=Clamp01(1-elapsed*.5f);
            }
        }else if(elapsed>=0){
            alpha*=Clamp01((2-elapsed)*2);
            scatter(elapsed+.008f);
        }else if(style==EmblemStyle::Coin){
            disc(.085f+.915f*smooth,tau*(1-smooth),-.17f*sinf(tau*u)*(1-u));
        }else if(style==EmblemStyle::Ravens){
            float k=Clamp01((u-.34f)/.48f);
            disc(k*k*(3-2*k));
            if(u<1)CorvusFlight::Model().Append(vertices,u,sx,sy);
        }else if(style==EmblemStyle::Wall){
            static const auto stones=Fracture({},true);
            float k=Clamp01((u-.14f)/.62f);
            disc(k*k*(3-2*k));
            if(u<1)for(const auto& part:stones){
                float r=hypotf(part.center.x,part.center.y);
                float t=std::max(0.f,(u-.26f-.16f*r)*1.94f);
                float travel=part.speed*t*.62f;
                float x=part.center.x+travel*cosf(part.direction);
                float y=part.center.y+travel*sinf(part.direction)+2.75f*t*t;
                float z=4.5f-(3.7f+part.speed*.26f)*t;
                if(z>.4f)Solid(part.outline,part.center,x,y,z,t*part.spin,t*part.roll,
                    4.58f,4.58f,true,.065f*part.roll,true);
            }
        }else if(style==EmblemStyle::Runes){
            float k=Clamp01((u-.2f)/.8f);
            disc(k*k*(3-2*k),1.25f*(1-k)*(1-k),-.7f*(1-k));
        }else if(style==EmblemStyle::Forge){
            float blow=u<1?expf(-11.f*fmodf(u*3,1.f))*(1-u):0;
            disc(.72f+.28f*smooth+.084f*blow,0,blow*.048f);
        }else disc(1);
        if(vertices.empty())return;
        if(vertices.size()>140000)throw std::runtime_error("3D-Emblem: zu viele Dreiecke");
        D3D11_MAPPED_SUBRESOURCE map{};
        Check(ctx->Map(buffer.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));
        memcpy(map.pData,vertices.data(),vertices.size()*sizeof(Vertex));
        ctx->Unmap(buffer.Get(),0);
        ctx->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,1,0);
        ctx->OMSetRenderTargets(1,target.GetAddressOf(),depth.Get());
        FLOAT factor[]={alpha,alpha,alpha,1};
        ctx->OMSetBlendState(blend.Get(),factor,~0u);
        D3D11_VIEWPORT viewport{0,0,float(width),float(height),0,1};
        ctx->RSSetViewports(1,&viewport);ctx->RSSetState(raster.Get());
        UINT stride=sizeof(Vertex),offset=0;
        ctx->IASetVertexBuffers(0,1,buffer.GetAddressOf(),&stride,&offset);
        ctx->IASetInputLayout(layout.Get());
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->PSSetShaderResources(0,1,image.GetAddressOf());
        ComPtr<ID3D11SamplerState> sampler;
        ctx->CSGetSamplers(0,1,&sampler);
        ctx->PSSetSamplers(0,1,sampler.GetAddressOf());
        ctx->Draw(UINT(vertices.size()),0);
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
    }
};
}
