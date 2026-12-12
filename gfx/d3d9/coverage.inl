// Included inside acpixel. Only armed for an explicitly selected ACCHAIN pass.
struct Coverage {
    unsigned pass = 0, first = 0, last = 0, changes = 0;
    unsigned begins = 0, ends = 0, zeros = 0, hits = 0, pending = 0, errors = 0;
    IDirect3DQuery9* probe = nullptr;
    HRESULT status = S_FALSE;
    bool running = false, interrupted = false;
    DWORD previous[13]{};

    void stop() {
        if (running) status = probe->Issue(D3DISSUE_END);
        running = false;
    }

    void draw(IDirect3DDevice9* d, unsigned frame, unsigned index, bool guestActive) {
        if (!first) {
            first = index;
            interrupted = guestActive;
            if (!guestActive) {
                status = d->CreateQuery(D3DQUERYTYPE_OCCLUSION,&probe);
                if (status == S_OK && probe) status = probe->Issue(D3DISSUE_BEGIN);
                running = probe && status == S_OK;
            }
        }
        last = index;
        const D3DRENDERSTATETYPE keys[] = { D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_ZFUNC,
            D3DRS_STENCILENABLE,D3DRS_STENCILFUNC,D3DRS_STENCILREF,D3DRS_STENCILMASK,
            D3DRS_STENCILWRITEMASK,D3DRS_STENCILPASS,D3DRS_COLORWRITEENABLE,
            D3DRS_CULLMODE,D3DRS_ALPHATESTENABLE,D3DRS_SCISSORTESTENABLE };
        DWORD v[13]{};
        for (unsigned i=0;i<13;i++)
            if (FAILED(d->GetRenderState(keys[i],&v[i]))) v[i] = ~0u;
        if (changes && !std::memcmp(previous,v,sizeof v)) return;
        std::memcpy(previous,v,sizeof v);
        if (++changes > 16) return;
        Surface ds;
        D3DSURFACE_DESC desc{};
        if (SUCCEEDED(d->GetDepthStencilSurface(&ds.p)) && ds.p) ds.p->GetDesc(&desc);
        acBridgeLog(4,"ACCOVER","ACCOVER f=%u p=%u draw=%u ds=%ux%u/%u z=%u/%u/%u stencil=%u/%u/%u/%x/%x/%u color=%x cull=%u alphaTest=%u scissor=%u",
            frame,pass,index,desc.Width,desc.Height,unsigned(desc.Format),
            v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],v[12]);
    }

    void report(unsigned frame) {
        stop();
        DWORD samples = 0;
        // The existing backbuffer readback normally synchronizes this result.
        // Never wait or flush just for telemetry.
        if (probe && status == S_OK && !interrupted) status = probe->GetData(&samples,4,0);
        acBridgeLog(4,"ACCOVER","ACCOVER f=%u p=%u draws=%u..%u states=%u valid=%u samples=%u hr=%08x overlap=%u guestBegin=%u end=%u zero=%u hit=%u pending=%u errors=%u",
            frame,pass,first,last,changes,unsigned(probe && status==S_OK && !interrupted),
            samples,unsigned(status),unsigned(interrupted),begins,ends,zeros,hits,pending,errors);
    }
};

static std::mutex probeMutex;
static Coverage* armed = nullptr;
static unsigned guestQueries = 0;
static bool enabled() {
    static const char* path = std::getenv("AC_PIXEL_TRIGGER");
    static const char* mode = std::getenv("AC_D3D_TRACE");
    return path && *path && mode && std::atoi(mode)==3;
}
static void guestIssue(DWORD flags) {
    std::lock_guard<std::mutex> lock(probeMutex);
    if (flags & D3DISSUE_BEGIN) {
        ++guestQueries;
        if (armed) {
            ++armed->begins;
            if (armed->running) { armed->interrupted = true; armed->stop(); }
        }
    }
    if (flags & D3DISSUE_END) {
        if (guestQueries) --guestQueries;
        if (armed) ++armed->ends;
    }
}
static void guestResult(HRESULT hr, const void* ptr, unsigned bytes) {
    std::lock_guard<std::mutex> lock(probeMutex);
    if (!armed) return;
    if (hr == S_FALSE) ++armed->pending;
    else if (FAILED(hr)) ++armed->errors;
    else if (ptr && bytes == 4) {
        DWORD count;
        std::memcpy(&count,ptr,4);
        if (count) ++armed->hits; else ++armed->zeros;
    }
}
