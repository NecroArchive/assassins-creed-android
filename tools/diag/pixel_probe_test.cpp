// Synthetic host test. Real DXVK surfaces and readbacks, no game or guest memory.
#include <d3d9.h>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
extern "C" IDirect3D9* Direct3DCreate9(UINT);
extern "C" void* dxvkCreateTestWindow();
extern "C" void dxvkAndroidSetWindow(void*);
extern "C" HWND dxvkAndroidGetWindowHandle();
static std::string logLines;
static int acBridgeLog(int, const char*, const char* fmt, ...) {
    char line[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line,sizeof line,fmt,args);
    va_end(args);
    puts(line);
    logLines += line;
    return 0;
}
template<class T> T* nativeObject(uint32_t) { std::abort(); }
#include "../../gfx/d3d9/pixel_probe.inl"

int main() {
    using namespace acpixel;
    Probe trigger;
    for (unsigned i = 1; i <= 7; ++i) {
        FILE* f = std::fopen("probe.request","w");
        assert(f);
        std::fprintf(f,"%u 3\n",i);
        std::fclose(f);
        trigger.arm(6*i,"probe.request");
        assert(trigger.attempts == (i > 6 ? 6 : i));
        trigger.arm(6*i,"probe.request");
        assert(trigger.attempts == (i > 6 ? 6 : i));
    }
    assert(trigger.id == 6 && trigger.frame == 36 && trigger.start == 3);
    FILE* room = std::fopen("probe.request","w");
    assert(room);
    std::fprintf(room,"100 0\n");
    std::fclose(room);
    trigger.arm(48,"probe.request");
    assert(trigger.chain.frame == 48 && trigger.lab == 1 && trigger.attempts == 6);
    trigger.chain.frame = 0;
    trigger.start = 3;
    std::remove("probe.request");
    uint8_t lum[H][W+4]{};
    lum[10][20] = 255;
    auto l = measure(lum,sizeof lum[0],Layout::L8);
    assert(l.valid == W*H && l.hi == 1 && l.centerEdges == 2);
    uint16_t data[H][W+1][4]{};
    data[1][3][2] = 0x7e00;
    data[2][3][3] = 0x7c00;
    data[3][3][0] = 0x4000;
    auto s = measure(data,sizeof data[0],Layout::Half);
    assert(s.bad == 1 && s.valid == W*H-1 && s.hi > 0.66 && s.edges == 2);
    auto window = dxvkCreateTestWindow();
    assert(window);
    dxvkAndroidSetWindow(window);
    auto api = Direct3DCreate9(D3D_SDK_VERSION);
    assert(api);
    D3DPRESENT_PARAMETERS pp{};
    pp.hDeviceWindow = dxvkAndroidGetWindowHandle();
    pp.Windowed = TRUE;
    pp.BackBufferWidth = 640;
    pp.BackBufferHeight = 360;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferCount = 1;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    IDirect3DDevice9* d = nullptr;
    assert(SUCCEEDED(api->CreateDevice(0,D3DDEVTYPE_HAL,pp.hDeviceWindow,D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&d)));
    {
        Surface bb, hdr;
        assert(SUCCEEDED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb.p)));
        assert(SUCCEEDED(d->CreateRenderTarget(640,360,D3DFMT_A16B16G16R16F,D3DMULTISAMPLE_NONE,0,FALSE,&hdr.p,nullptr)));
        assert(SUCCEEDED(d->BeginScene()));
        assert(SUCCEEDED(d->Clear(0,nullptr,D3DCLEAR_TARGET,0xff808080,1,0)));
        assert(SUCCEEDED(d->SetRenderTarget(0,hdr.p)));
        assert(SUCCEEDED(d->Clear(0,nullptr,D3DCLEAR_TARGET,0xff000000,1,0)));
        D3DRECT halfRect{0,0,320,360};
        assert(SUCCEEDED(d->Clear(1,&halfRect,D3DCLEAR_TARGET,0xffffffff,1,0)));
        Probe p;
        p.frame = 1;
        p.start = 33;
        uint32_t a[7] = {0,D3DPT_TRIANGLELIST,0,100};
        for (int i = 0; i < 32; ++i) p.before(d,81,a);
        a[3] = 2;
        p.before(d,81,a);
        assert(logLines.find("preTiny draw=32") != std::string::npos);
        assert(logLines.find("edges=36 center=18") != std::string::npos);
        logLines.clear();
        p.capture(d,"final",true);
        assert(logLines.find("valid=2304 bad=0 mean=0.50196") != std::string::npos);
        assert(logLines.find("edges=0 center=0") != std::string::npos);
        for (int i = 0; i < 10; ++i) trigger.before(d,81,a);
        assert(trigger.copies == 6 && logLines.find("preTiny draw=2 ") != std::string::npos);
        Surface bound;
        assert(SUCCEEDED(d->GetRenderTarget(0,&bound.p)) && bound.p == hdr.p);
        assert(SUCCEEDED(d->SetRenderTarget(0,bb.p)));
        // Synthetic ps_2_0: sample slot 0, ignore a second bound texture.
        const DWORD shader[] = {0xffff0200, 0x0200001f,0x80000000,0xb0030000,
            0x0200001f,0x90000000,0xa00f0800, 0x03000042,0x800f0000,0xb0e40000,
            0xa0e40800, 0x02000001,0x800f0800,0x80e40000,0x0000ffff};
        assert(fetchMask(shader,15) == 1 && fetchMask(shader,9) == -1);
        IDirect3DPixelShader9* ps = nullptr;
        assert(SUCCEEDED(d->CreatePixelShader(shader,&ps)));
        IDirect3DTexture9* tex = nullptr;
        assert(SUCCEEDED(d->CreateTexture(640,360,1,D3DUSAGE_RENDERTARGET,
            D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&tex,nullptr)));
        Surface scene;
        assert(SUCCEEDED(tex->GetSurfaceLevel(0,&scene.p)));
        assert(SUCCEEDED(d->SetRenderTarget(0,scene.p)));
        assert(SUCCEEDED(d->Clear(0,nullptr,D3DCLEAR_TARGET,0xff000000,1,0)));
        assert(SUCCEEDED(d->Clear(1,&halfRect,D3DCLEAR_TARGET,0xffffffff,1,0)));
        Chain chain;
        chain.frame = 99;
        a[3] = 100;
        for (int i = 0; i < 35; ++i) chain.before(d,81,a);
        a[1] = 0;
        chain.before(d,37,a);
        assert(SUCCEEDED(d->SetRenderTarget(0,bb.p)));
        assert(SUCCEEDED(d->SetPixelShader(ps)));
        assert(SUCCEEDED(d->SetTexture(0,tex)));
        assert(SUCCEEDED(d->SetTexture(1,tex)));
        a[3] = 2;
        chain.before(d,81,a);
        chain.finish(d,bb.p);
        assert(logLines.find("sampler=0 src=1.1") != std::string::npos);
        assert(logLines.find("sampler=1 ") == std::string::npos);
        assert(logLines.find("final=2.1") != std::string::npos);
        d->SetTexture(0,nullptr);
        d->SetTexture(1,nullptr);
        d->SetPixelShader(nullptr);
        tex->Release();
        ps->Release();
        // A single pixel outside the grid, a visible triangle, a masked draw,
        // then a black overwrite. Compare the complete RGB plane at each step.
        assert(SUCCEEDED(d->Clear(0,nullptr,D3DCLEAR_TARGET,0,1,0)));
        d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
        d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
        d->SetRenderState(D3DRS_ZENABLE,FALSE);
        struct Vertex { float x,y,z,w; DWORD color; };
        Vertex tri[]={{10,10,.5f,1,~0u},{300,10,.5f,1,~0u},{10,300,.5f,1,~0u}};
        RECT rect{21,21,22,22};
        d->SetScissorRect(&rect);
        Probe test;
        FILE* file=std::fopen("probe.request","w");
        assert(file);
        std::fprintf(file,"100 0 1 0");
        std::fclose(file);
        test.arm(6,"probe.request");
        logLines.clear();
        for (unsigned i=0;i<4;++i) {
            d->SetRenderState(D3DRS_SCISSORTESTENABLE,i==0);
            d->SetRenderState(D3DRS_COLORWRITEENABLE,i==2 ? 8 : 15);
            if (i==2) for (auto& v:tri) v.color=0;
            uint32_t args[]={0,D3DPT_TRIANGLELIST,1};
            test.before(d,83,args);
            assert(SUCCEEDED(d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,1,tri,sizeof(Vertex))));
            if (!i) {
                D3DSURFACE_DESC desc{};
                bb.p->GetDesc(&desc);
                Stats grid{};
                assert(sample(d,bb.p,desc,grid)==S_OK && grid.hi==0);
            }
        }
        test.capture(d,"final",true);
        assert(logLines.find("draws=1..1 mask=f changed=1 erased=0 nonblack=1")!=std::string::npos);
        assert(logLines.find("draws=2..2 mask=f changed=42194")!=std::string::npos);
        assert(logLines.find("draws=3..3 mask=8 changed=0")!=std::string::npos);
        assert(logLines.find("draws=4..4 mask=f changed=42195 erased=42195 nonblack=0")!=std::string::npos);
        // More than twelve draws: the remaining draws get a single range.
        logLines.clear();
        Chain tail;
        tail.frame=12;
        tail.delta.pass=1;
        tail.delta.skip=2;
        for (unsigned i=0;i<17;++i) {
            for (auto& v:tri) v.color=i==16 ? 0 : ~0u;
            uint32_t args[]={0,D3DPT_TRIANGLELIST,1};
            tail.before(d,83,args);
            assert(SUCCEEDED(d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,1,tri,sizeof(Vertex))));
        }
        tail.finish(d,bb.p);
        assert(logLines.find("baseline=2 pixels=230400 nonblack=42195")!=std::string::npos);
        assert(logLines.find("draws=14..14 mask=f changed=0")!=std::string::npos);
        assert(logLines.find("draws=15..17 mask=ffffffff changed=42195 erased=42195 nonblack=0")!=std::string::npos);
        assert(SUCCEEDED(d->EndScene()));
        assert(SUCCEEDED(d->Present(nullptr,nullptr,nullptr,nullptr)));
    }
    d->Release();
    api->Release();
}
