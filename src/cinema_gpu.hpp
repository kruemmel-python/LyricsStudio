#pragma once
#include "cinema.hpp"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <mutex>
#include "cinema_raven.hpp"
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"d3dcompiler.lib")

namespace kg {
struct V4 { float x{},y{},z{},w{}; };
static_assert(Leaves==32 && Raven==33 && KrEmblem==34 && Eq==35);
struct Uniforms {
    V4 screen,camera,music;
    V4 param[Eq],tint[Eq];
};
class CinemaGpu {
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> ctx_;
    ComPtr<ID3D11Texture2D> input_,output_,read_;
    ComPtr<ID3D11Buffer> constants_;
    Medallion<false> raven;
    Medallion<true> kr;
    ComPtr<ID3D11UnorderedAccessView> dest;
    int w_{},h_{};
    std::array<int,128*72> previous_{};
    float dx_{},dy_{};
    bool first_{true};
    // Global translation from robust matching on a reduced luminance grid.
    void TrackMovement(const BYTE* rgba,Uniforms& u,float amount){
        std::array<int,128*72> now{};
        for(int y=0;y<72;y++) for(int x=0;x<128;x++){
            const BYTE* p=rgba+4*((y*h_/72)*w_+x*w_/128);
            now[y*128+x]=(int(p[0])+2*p[1]+p[2])/4;
        }
        if(!first_){
            int best=INT_MAX,bx=0,by=0;
            for(int y=-3;y<=3;y++) for(int x=-5;x<=5;x++){
                int score=(abs(x)+abs(y))*130;
                for(int i=6;i<66;i+=2) for(int j=8;j<120;j+=2)
                    score+=std::min(48,abs(now[(i+y)*128+j+x]-previous_[i*128+j]));
                if(score<best){best=score;bx=x;by=y;}
            }
            if(best<45000){
                dx_=std::clamp(.8f*dx_+float(bx)/128,-.032f,.032f);
                dy_=std::clamp(.8f*dy_+float(by)/72,-.032f,.032f);
            }else dx_=dy_=0;
            u.camera.x=dx_*amount;u.camera.y=dy_*amount;
        }
        previous_=now;first_=false;
    }

    static void Check(HRESULT hr){
        if(FAILED(hr))throw std::runtime_error("Direct3D 11: "+std::to_string(hr));
    }
public:
    void Init(int w,int h,bool software=false){
        w_=w;h_=h;
        const auto dir=fs::path(ExeDirectory())/L"assets";
        static std::mutex guard;
        std::lock_guard lock(guard);
        static ComPtr<ID3DBlob> code;
        if(!code){
            ComPtr<ID3DBlob> errors;
            HRESULT hr=D3DCompileFromFile((dir/L"cinema.hlsl").c_str(),nullptr,nullptr,"main","cs_5_0",
                D3DCOMPILE_OPTIMIZATION_LEVEL2,0,&code,&errors);
            if(FAILED(hr)&&errors) throw std::runtime_error(static_cast<const char*>(errors->GetBufferPointer()));
            Check(hr);
        }
        const D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        auto create=[&](D3D_DRIVER_TYPE type){
            return D3D11CreateDevice(nullptr,type,nullptr,0,&level,1,D3D11_SDK_VERSION,&device_,nullptr,&ctx_);
        };
        if(software||FAILED(create(D3D_DRIVER_TYPE_HARDWARE)))Check(create(D3D_DRIVER_TYPE_WARP));
        ComPtr<ID3D11ComputeShader> shader;
        Check(device_->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&shader));
        ctx_->CSSetShader(shader.Get(),nullptr,0);
        D3D11_BUFFER_DESC b{};b.ByteWidth=sizeof(Uniforms);b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        Check(device_->CreateBuffer(&b,nullptr,&constants_));
        ctx_->CSSetConstantBuffers(0,1,constants_.GetAddressOf());
        auto bind=[&](ID3D11Resource* texture,UINT slot){
            ComPtr<ID3D11ShaderResourceView> view;
            Check(device_->CreateShaderResourceView(texture,nullptr,&view));
            ctx_->CSSetShaderResources(slot,1,view.GetAddressOf());
        };
        D3D11_TEXTURE2D_DESC desc{};
        desc.MipLevels=desc.ArraySize=desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.Width=w;desc.Height=h;
        desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        Check(device_->CreateTexture2D(&desc,nullptr,&input_));bind(input_.Get(),0);
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.BindFlags=D3D11_BIND_UNORDERED_ACCESS|D3D11_BIND_RENDER_TARGET;
        Check(device_->CreateTexture2D(&desc,nullptr,&output_));
        Check(device_->CreateUnorderedAccessView(output_.Get(),nullptr,&dest));
        ctx_->CSSetUnorderedAccessViews(0,1,dest.GetAddressOf(),nullptr);
        desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        Check(device_->CreateTexture2D(&desc,nullptr,&read_));
        static const std::string baked=ReadUtf8File(dir/L"Cinema.krfx");
        if(baked.size()!=8+1024*1024*4+128*128*128*4+256*128*96*4 || !baked.starts_with("KRFX220"))
            throw std::runtime_error("Cinema.krfx ist unvollstaendig.");
        desc.Width=desc.Height=1024;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        desc.Usage=D3D11_USAGE_IMMUTABLE;desc.CPUAccessFlags=0;
        D3D11_SUBRESOURCE_DATA data{baked.data()+8,4096,0};
        ComPtr<ID3D11Texture2D> atlas;
        Check(device_->CreateTexture2D(&desc,&data,&atlas));bind(atlas.Get(),1);
        D3D11_TEXTURE3D_DESC vol{};
        vol.Width=vol.Height=vol.Depth=128;vol.MipLevels=1;vol.Format=desc.Format;
        vol.BindFlags=desc.BindFlags;vol.Usage=desc.Usage;
        data={baked.data()+8+4194304,512,65536};
        ComPtr<ID3D11Texture3D> noise;
        Check(device_->CreateTexture3D(&vol,&data,&noise));bind(noise.Get(),2);
        vol.Width=256;vol.Height=128;vol.Depth=96;
        data={baked.data()+8+4194304+8388608,1024,131072};
        ComPtr<ID3D11Texture3D> atmosphere;
        Check(device_->CreateTexture3D(&vol,&data,&atmosphere));bind(atmosphere.Get(),3);
        for(UINT i=0;i<2;++i){
            D3D11_SAMPLER_DESC sd{};
            sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
            sd.AddressU=sd.AddressV=sd.AddressW=i?D3D11_TEXTURE_ADDRESS_WRAP:D3D11_TEXTURE_ADDRESS_CLAMP;
            sd.ComparisonFunc=D3D11_COMPARISON_NEVER;sd.MaxLOD=D3D11_FLOAT32_MAX;
            ComPtr<ID3D11SamplerState> sample;
            Check(device_->CreateSamplerState(&sd,&sample));
            ctx_->CSSetSamplers(i,1,sample.GetAddressOf());
        }
    }

    void Render(const Cinema& c,double t,double duration,const MusicFrame& beat,const BYTE* src,BYTE* dst){
        Uniforms u{};
        u.screen={float(w_),float(h_),float(t),float(duration)};
        u.camera={0,0,c.focusX,c.focusY};
        for(size_t i=0;i<Raven;++i){
            const auto& l=c.layers[i];
            u.param[i]={l.Weight(t,duration,beat.power),float(t-l.start)*l.speed,l.scale,l.speed};
            u.tint[i]={GetRValue(l.color)/255.f,GetGValue(l.color)/255.f,GetBValue(l.color)/255.f,1};
        }
        auto boost=[&](Fx i,float value){u.param[i].x=Clamp01(u.param[i].x+value);};
        if(c.cues[BassHit])u.music.z=beat.bass;
        if(c.cues[Kick])u.music.w=beat.kick;
        if(c.cues[Chorus]){boost(Vivid,.44f*beat.chorus);boost(Rays,.48f*beat.chorus);}
        if(c.cues[Quiet]){boost(Zoom,.32f*beat.quiet);boost(Fog,.31f*beat.quiet);}
        if(c.cues[Solo]){boost(Ash,.64f*beat.solo);boost(Shake,.24f*beat.solo);}
        if(c.cues[Drop])u.music.x=beat.drop;
        if(c.cues[Build]){boost(Dust,.84f*beat.build);u.music.y=beat.build;}
        if(c.cues[Outro])for(size_t i=Fire;i<=Glitter;++i)u.param[i].x*=1-beat.outro;
        const auto& fade=c.layers[Fade];
        const double finish=fade.end>0?fade.end:duration;
        u.param[Fade].x*=1-Clamp01(float(std::min(t-fade.start,finish-t))/fade.scale);
        const Layer* coins[]={c.EmblemAt(Raven,t),c.EmblemAt(KrEmblem,t)};
        for(auto id:{Raven,KrEmblem}){
            if(!coins[id-Raven])continue;
            const auto& coin=*coins[id-Raven];
            const double until=std::min(duration,coin.start+3.+5./coin.speed);
            u.param[id]={coin.Weight(t,until,beat.power),float((t-coin.start-3.-3./coin.speed)*coin.speed),
                         coin.scale,coin.speed};
            const float size=float(std::min(w_,h_-2*MatteHeight(c,w_,h_,t,duration,beat.power)));
            u.tint[id]={float(coin.style),Clamp01(float((t-coin.start)*coin.speed/3.)),
                        (coin.style==EmblemStyle::Runes?.335f:.435f)*coin.scale*size,float(t-coin.start)};
        }
        if(u.param[Stabilize].x>0)TrackMovement(src,u,u.param[Stabilize].x);
        ctx_->UpdateSubresource(constants_.Get(),0,nullptr,&u,0,0);
        ctx_->UpdateSubresource(input_.Get(),0,nullptr,src,w_*4,0);
        ctx_->Dispatch((w_+7)/8,(h_+7)/8,1);
        auto drawCoin=[&](Fx id,auto& model){
            if(!coins[id-Raven])return;
            const auto& coin=*coins[id-Raven];
            const float alpha=u.param[id].x*(1-u.param[Fade].x);
            const double age=t-coin.start;
            if(alpha<=0 || age>=3.+5./coin.speed)return;
            ID3D11UnorderedAccessView* none=nullptr;
            ctx_->CSSetUnorderedAccessViews(0,1,&none,nullptr);
            ctx_->PSSetConstantBuffers(0,1,constants_.GetAddressOf());
            model.Draw(device_.Get(),ctx_.Get(),output_.Get(),w_,h_,MatteHeight(c,w_,h_,t,duration,beat.power),
                       age,coin,alpha);
            ctx_->CSSetUnorderedAccessViews(0,1,dest.GetAddressOf(),nullptr);
        };
        drawCoin(Raven,raven);
        drawCoin(KrEmblem,kr);
        ctx_->CopyResource(read_.Get(),output_.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        Check(ctx_->Map(read_.Get(),0,D3D11_MAP_READ,0,&mapped));
        for(int y=0;y<h_;y++)memcpy(dst+w_*4*y,static_cast<BYTE*>(mapped.pData)+mapped.RowPitch*y,w_*4);
        ctx_->Unmap(read_.Get(),0);
    }
};
}
