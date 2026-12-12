// Inside acpixel. Shader Model 2/3: only texture-fetch operands, never DCLs.
// A conditional fetch is a possible dependency, not a per-fragment assertion.
static int fetchMask(const uint32_t* code, unsigned words) {
    if (!words || (code[0] >> 16) != 0xffff || (code[0] & 0xff00) < 0x200) return -1;
    int mask = 0;
    for (unsigned i = 1; i < words;) {
        unsigned token = code[i++], op = token & 0xffff;
        if (op == D3DSIO_END) return mask;
        unsigned count = op == D3DSIO_COMMENT ? (token >> 16) & 0x7fff : (token >> 24) & 15;
        if (count > words - i) return -1;
        if (op == D3DSIO_TEX || op == D3DSIO_TEXLDD || op == D3DSIO_TEXLDL) {
            for (unsigned j = 0; j < count; ++j) {
                unsigned arg = code[i+j], slot = arg & 2047;
                if ((((arg >> 28) & 7) | ((arg >> 8) & 24)) == D3DSPR_SAMPLER && slot < 16)
                    mask |= 1 << slot;
            }
        }
        i += count;
    }
    return -1;
}

struct Chain {
    ColorDelta delta;
    struct Target {
        IDirect3DSurface9* surface = nullptr;
        D3DSURFACE_DESC desc{};
        unsigned version = 0, sampled = ~0u;
    } targets[96];
    struct Inputs {
        unsigned slot[16]{};
        int mask = -1;
    };
    unsigned seen[96]{};
    unsigned colorWrites = 0, unknown = 0, post = 0;
    unsigned frame = 0, used = 0, pass = 0, draw = 0, first = 0, bulk = 0;
    unsigned out = 0, copies = 0, sourceCopies = 0, dropped = 0;
    uint64_t primitives = 0;
    IDirect3DPixelShader9* bound = nullptr;
    int mask = -1;

    unsigned target(IDirect3DSurface9* p) {
        if (!p) return 0;
        for (unsigned i = 1; i <= used; i++) if (targets[i].surface == p) return i;
        if (used + 1 >= 96) { ++dropped; return 0; }
        auto& t = targets[used+1];
        if (FAILED(p->GetDesc(&t.desc))) return 0;
        p->AddRef();
        t.surface = p;
        return ++used;
    }

    Inputs reads(IDirect3DDevice9* d) {
        Inputs result;
        IDirect3DPixelShader9* ps = nullptr;
        if (FAILED(d->GetPixelShader(&ps))) return result;
        if (bound != ps) {
            if (bound) bound->Release();
            bound = ps;
            mask = -1;
            UINT bytes = 0;
            if (ps && SUCCEEDED(ps->GetFunction(nullptr,&bytes)) && bytes && !(bytes%4) && bytes <= 65536) {
                std::vector<uint32_t> tokens(bytes/4);
                if (SUCCEEDED(ps->GetFunction(tokens.data(),&bytes))) mask = fetchMask(tokens.data(),bytes/4);
            }
        } else if (ps) ps->Release();
        result.mask = mask;
        for (unsigned i = 0; mask > 0 && i < 16; ++i) {
            if (!(mask & (1 << i))) continue;
            IDirect3DBaseTexture9* tex = nullptr;
            if (FAILED(d->GetTexture(i,&tex)) || !tex) continue;
            if (tex->GetType() == D3DRTYPE_TEXTURE) {
                auto* t = static_cast<IDirect3DTexture9*>(tex);
                D3DSURFACE_DESC desc{};
                if (SUCCEEDED(t->GetLevelDesc(0,&desc)) && (desc.Usage & D3DUSAGE_RENDERTARGET)) {
                    Surface level;
                    if (SUCCEEDED(t->GetSurfaceLevel(0,&level.p))) result.slot[i] = target(level.p);
                }
            }
            tex->Release();
        }
        return result;
    }

    void measureTarget(IDirect3DDevice9* d, unsigned id, const char* role, bool force = false) {
        if (!id) return;
        auto& t = targets[id];
        auto& desc = t.desc;
        if (!force) {
            if (t.sampled == t.version || desc.Width < 480 || desc.Height < 300 ||
                desc.Width > 3*desc.Height || desc.Width <= desc.Height ||
                desc.Format == D3DFMT_R32F) return;
            if (*role == 's') { if (sourceCopies >= 6) return; ++sourceCopies; }
            else if (bulk >= 16) { if (copies >= 5) return; ++copies; }
            else { if (post >= 5) return; ++post; }
        }
        t.sampled = t.version;
        Stats s;
        HRESULT hr = sample(d,t.surface,desc,s);
        acBridgeLog(4,"ACCHAIN","ACCHAIN f=%u p=%u %s=%u.%u %ux%u fmt=%u usage=%x hr=%08x valid=%u bad=%u mean=%.5g range=%.5g..%.5g edges=%u center=%u hash=%08x",
            frame,pass,role,id,t.version,desc.Width,desc.Height,unsigned(desc.Format),unsigned(desc.Usage),
            unsigned(hr),s.valid,s.bad,s.valid?s.sum/s.valid:0,s.valid?s.lo:0,s.valid?s.hi:0,s.edges,s.centerEdges,s.hash);
    }

    void flush(IDirect3DDevice9* d) {
        if (!first) return;
        auto& t = targets[out];
        if (pass==delta.pass && delta.count)
            delta.snapshot(d,t.surface,t.desc,frame,draw);
        ++t.version;
        if (pass <= 120) {
            acBridgeLog(4,"ACCHAIN","ACCHAIN f=%u p=%u out=%u.%u %ux%u fmt=%u usage=%x draws=%u..%u bulk=%u prims=%llu rgbWrites=%u unknownPS=%u",
                frame,pass,out,t.version,t.desc.Width,t.desc.Height,unsigned(t.desc.Format),unsigned(t.desc.Usage),
                first,draw,bulk,(unsigned long long)primitives,colorWrites,unknown);
            if (bulk >= 16 || !bulk) measureTarget(d,out,"out");
        }
        first = bulk = 0;
        primitives = colorWrites = unknown = 0;
        std::memset(seen,0,sizeof seen);
    }

    void before(IDirect3DDevice9* d, unsigned m, const uint32_t* a) {
        if (m == 107) return;
        if (m == 37 && a[1]) return;
        if (m == 43 && !(a[3]&1)) return;
        if (m == 34 || m == 35 || m == 37 || m == 43) {
            flush(d);
            if (m == 37) return;
            Surface current;
            if (m == 43) d->GetRenderTarget(0,&current.p);
            unsigned src = m == 34 ? target(nativeObject<IDirect3DSurface9>(a[1])) : 0;
            unsigned dst = m == 43 ? target(current.p) : target(nativeObject<IDirect3DSurface9>(a[m==34?3:1]));
            if (++pass <= 120)
                acBridgeLog(4,"ACCHAIN","ACCHAIN f=%u p=%u op=%u src=%u.%u dst=%u.%u",
                    frame,pass,m,src,targets[src].version,dst,targets[dst].version+1);
            measureTarget(d,src,"src");
            ++targets[dst].version;
            return;
        }
        unsigned n = a[m==81?3:m==82?6:m==83?2:4];
        Inputs next = reads(d);
        bool composite = false;
        for (unsigned id : next.slot) {
            const auto& desc = targets[id].desc;
            if (id && n <= 2 && desc.Format != D3DFMT_R32F && desc.Width <= 3*desc.Height)
                composite = true;
        }
        if (first && composite) flush(d);
        if (!first) {
            Surface current;
            d->GetRenderTarget(0,&current.p);
            out = target(current.p);
            first = draw+1;
            ++pass;
        }
        DWORD writes = 0;
        if (FAILED(d->GetRenderState(D3DRS_COLORWRITEENABLE,&writes))) writes=~0u;
        else if (writes & 7) ++colorWrites;
        if (next.mask < 0) ++unknown;
        if (pass <= 120) {
            for (unsigned i = 0; i < 16; i++) {
                unsigned id = next.slot[i];
                if (!id || (seen[id] & (1u << i))) continue;
                seen[id] |= 1u << i;
                auto& t = targets[id];
                acBridgeLog(4,"ACCHAIN","ACCHAIN f=%u p=%u sampler=%u src=%u.%u %ux%u fmt=%u usage=%x firstRead=%u",
                    frame,pass,i,id,t.version,t.desc.Width,t.desc.Height,unsigned(t.desc.Format),unsigned(t.desc.Usage),draw+1);
                measureTarget(d,id,"src");
            }
        }
        if (pass==delta.pass && draw+1-first>=delta.skip && delta.count<=12) {
            auto& t=targets[out];
            delta.snapshot(d,t.surface,t.desc,frame,draw);
        }
        delta.lastMask=writes;
        ++draw;
        primitives += n;
        if (n > 2) ++bulk;
    }

    void finish(IDirect3DDevice9* d, IDirect3DSurface9* back) {
        flush(d);
        measureTarget(d,target(back),"final",true);
        acBridgeLog(4,"ACCHAIN","ACCHAIN f=%u passes=%u draws=%u overflow=%u",frame,pass,draw,dropped);
        release();
    }

    void release() {
        for (unsigned i=1; i<=used; ++i) targets[i].surface->Release();
        if (bound) bound->Release();
        *this = Chain{};
    }
};
