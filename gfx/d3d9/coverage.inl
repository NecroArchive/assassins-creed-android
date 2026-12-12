// Passive observer. Never retain COM references or request query data.
static std::mutex probeMutex;
static bool enabled() {
    static const char* path = std::getenv("AC_PIXEL_TRIGGER");
    static const char* mode = std::getenv("AC_D3D_TRACE");
    return path && *path && mode && std::atoi(mode)==3;
}
struct Interval {
    const void* key;
    unsigned generation, first=0, last=0, rgb=0, group=0;
    bool ended=false, invalid=false;
};
struct Coverage {
    unsigned frame=0, serial=0;
    std::vector<Interval> intervals;
    void discard(Interval* q) {
        *q=intervals.back();
        intervals.pop_back();
    }
    Interval* find(const void* key) {
        for (auto& q: intervals) if (q.key==key) return &q;
        return nullptr;
    }
    void draw(unsigned group, unsigned index, bool known, DWORD writes) {
        for (auto& q: intervals) {
            if (!q.key || q.ended) continue;
            if (!q.first) q.group=group;
            if (group!=q.group || !known) q.invalid=true;
            if (!q.first) q.first=index;
            q.last=index;
            if (writes&7) ++q.rgb;
        }
    }
};
static Coverage trace;
static Coverage* armed=nullptr;
static void guestIssue(const void* key, DWORD flags, HRESULT hr) {
    std::lock_guard<std::mutex> lock(probeMutex);
    auto* q=trace.find(key);
    if (flags==D3DISSUE_BEGIN && armed && hr==S_OK) {
        if (!q) {
            if (trace.intervals.size()>=2048) return;
            trace.intervals.push_back({});
            q=&trace.intervals.back();
        }
        bool nested=q->key && !q->ended;
        *q=Interval{key,++trace.serial};
        q->invalid=nested;
    } else if (q) {
        if (flags==D3DISSUE_END && armed && hr==S_OK && !q->ended && !q->invalid && q->first) q->ended=true;
        else trace.discard(q);
    }
}
static void guestResult(const void* key, HRESULT hr, const void* ptr, unsigned bytes) {
    std::lock_guard<std::mutex> lock(probeMutex);
    auto* q=trace.find(key);
    if (!q || !q->ended || hr==S_FALSE) return;
    if (hr==S_OK && ptr && bytes==4 && !q->invalid && q->first) {
        DWORD samples;
        std::memcpy(&samples,ptr,4);
        acBridgeLog(4,"ACINTERVAL","ACINTERVAL f=%u p=%u generation=%u draws=%u..%u rgb=%u samples=%u",
            trace.frame,q->group,q->generation,q->first,q->last,q->rgb,unsigned(samples));
    } else if (hr==S_OK && !ptr && !bytes) return;
    trace.discard(q);
}
