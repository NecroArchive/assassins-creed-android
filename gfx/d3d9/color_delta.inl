// One selected pass. Adjacent snapshots bracket one draw. A later snapshot
// at pass end brackets the unsampled tail as a whole. Never export pixels.
struct ColorDelta {
    unsigned pass=0, skip=0, count=0, previous=0, lastMask=0;
    std::vector<uint32_t> rgb;
    bool failed=false;

    void snapshot(IDirect3DDevice9* d, IDirect3DSurface9* target,
                  const D3DSURFACE_DESC& desc, unsigned frame, unsigned index) {
        if (failed || (count && previous==index)) return;
        Surface sys;
        HRESULT hr=D3DERR_INVALIDCALL;
        if (target && desc.Width && desc.Height && desc.Width<=1920 && desc.Height<=1080 &&
            (desc.Format==D3DFMT_A8R8G8B8 || desc.Format==D3DFMT_X8R8G8B8) &&
            desc.MultiSampleType==D3DMULTISAMPLE_NONE) {
            hr=d->CreateOffscreenPlainSurface(desc.Width,desc.Height,desc.Format,D3DPOOL_SYSTEMMEM,&sys.p,nullptr);
            if (SUCCEEDED(hr)) hr=d->GetRenderTargetData(target,sys.p);
        }
        D3DLOCKED_RECT lock{};
        if (SUCCEEDED(hr)) hr=sys.p->LockRect(&lock,nullptr,D3DLOCK_READONLY);
        unsigned changed=0, lit=0, erased=0;
        if (SUCCEEDED(hr)) {
            if (!lock.pBits || lock.Pitch<int(desc.Width*4)) hr=D3DERR_INVALIDCALL;
            else {
                if (!count) rgb.resize(desc.Width*desc.Height);
                for (unsigned y=0;y<desc.Height;++y) {
                    auto row=static_cast<const uint8_t*>(lock.pBits)+y*lock.Pitch;
                    for (unsigned x=0;x<desc.Width;++x) {
                        uint32_t value;
                        std::memcpy(&value,row+x*4,4);
                        value &= 0xffffff;
                        auto& old=rgb[y*desc.Width+x];
                        lit+=value!=0;
                        changed+=value!=old;
                        erased+=old && !value;
                        old=value;
                    }
                }
            }
            HRESULT unlock=sys.p->UnlockRect();
            if (FAILED(unlock)) hr=unlock;
        }
        if (FAILED(hr)) {
            failed=true;
            acBridgeLog(4,"ACDELTA","ACDELTA f=%u p=%u failed=%08x",frame,pass,unsigned(hr));
            return;
        }
        if (!count)
            acBridgeLog(4,"ACDELTA","ACDELTA f=%u p=%u baseline=%u pixels=%u nonblack=%u",
                        frame,pass,index,desc.Width*desc.Height,lit);
        else
            acBridgeLog(4,"ACDELTA","ACDELTA f=%u p=%u draws=%u..%u mask=%x changed=%u erased=%u nonblack=%u",
                        frame,pass,previous+1,index,index==previous+1?lastMask:~0u,changed,erased,lit);
        previous=index;
        ++count;
    }
};
