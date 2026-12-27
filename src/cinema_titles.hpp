#pragma once
#include "lyrics_compositor.hpp"
#include <wincodec.h>

namespace kg {
// Composite on top of the graded frame. Never distort or flip the type.
class CinemaTitles {
    ComPtr<IWICBitmap> bitmap;
    ComPtr<ID2D1RenderTarget> target;
    ComPtr<IDWriteFactory> write;
    const VideoExportJob& job;
    const LyricsDocument* doc;
    static void Check(HRESULT hr){
        if(FAILED(hr))throw std::runtime_error("Cinema-Textebene: "+std::to_string(hr));
    }
public:
    CinemaTitles(const VideoExportJob& source,const LyricsDocument* lyrics):job(source),doc(lyrics){}
    void Apply(std::vector<BYTE>& frame,int width,int height,double time,int bars){
        if(!doc||doc->Segments().empty()||!LyricsTimeline(doc->Segments()).Active(time))return;
        if(!target){
            ComPtr<IWICImagingFactory> wic;
            ComPtr<ID2D1Factory> factory;
            Check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
            Check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()));
            Check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
                                      reinterpret_cast<IUnknown**>(write.GetAddressOf())));
            Check(wic->CreateBitmap(width,height,GUID_WICPixelFormat32bppPBGRA,WICBitmapCacheOnLoad,&bitmap));
            const auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
            Check(factory->CreateWicBitmapRenderTarget(bitmap.Get(),props,&target));
            target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        }
        WICRect rect{0,0,width,height};
        {
            ComPtr<IWICBitmapLock> lock;
            Check(bitmap->Lock(&rect,WICBitmapLockWrite,&lock));
            UINT bytes{},stride{};BYTE* data{};
            Check(lock->GetDataPointer(&bytes,&data));Check(lock->GetStride(&stride));
            for(int y=0;y<height;y++)memcpy(data+y*stride,frame.data()+y*width*4,width*4);
        }
        auto preset=job.preset;
        if(auto* clip=job.visualTimeline.ClipAt(time))preset.lyricsScale*=clip->style.lyricsScale;
        if(bars){
            const float visible=1.f-2.f*float(bars)/float(height);
            preset.lyricsPosition=.5f+(preset.lyricsPosition-.5f)*visible;
            preset.lyricsScale*=std::max(.68f,visible);
            const float safe=.5f-.5f*visible;
            const float margin=.11f+.119f*preset.lyricsScale;
            if(preset.lyricsPosition-safe<margin)preset.showPreviousLine=false;
            if(1-preset.lyricsPosition-safe<margin)preset.showNextLine=false;
            preset.lyricsPosition=std::clamp(preset.lyricsPosition,std::min(.5f,safe+.125f),std::max(.5f,1-safe-.125f));
        }
        target->BeginDraw();
        std::wstring error;
        bool ok=LyricsCompositor().Draw(target.Get(),write.Get(),doc->Segments(),time,preset,error);
        Check(target->EndDraw());
        if(!ok)throw std::runtime_error(WideToUtf8(error));
        Check(bitmap->CopyPixels(&rect,width*4,UINT(frame.size()),frame.data()));
    }
};
}
