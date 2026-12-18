#pragma once
// ZufyUI 拖放 —— 阶段 1：接收拖入（OLE IDropTarget 实现 + DragData 读取 + Window 注册）。
// 由 ZufyUI.h 在末尾 #include（此时 ZufyUI 的类型已全部定义）。
#include "ZufyUI.h"
#include <shlobj.h>    // SHCreateStdEnumFMTETC / CFSTR_PREFERREDDROPEFFECT
#include <cwchar>

namespace ZufyUI {

// ===================== DragData（只读数据读取）=====================
namespace detail {
template<class Read>
bool ReadDropBytes(IDataObject* object, CLIPFORMAT format, Read read) {
    FORMATETC fe{ format, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM sm{};
    if (!object || FAILED(object->GetData(&fe, &sm))) return false;
    std::unique_ptr<STGMEDIUM, decltype(&ReleaseStgMedium)> storage(&sm, ReleaseStgMedium);
    if (sm.tymed != TYMED_HGLOBAL || !sm.hGlobal) return false;
    const SIZE_T bytes = GlobalSize(sm.hGlobal);
    const BYTE* begin = static_cast<const BYTE*>(GlobalLock(sm.hGlobal));
    if (!begin) return false;
    struct Unlock { HGLOBAL handle; ~Unlock() { GlobalUnlock(handle); } } unlock{ sm.hGlobal };
    return read(begin, bytes);
}
}
inline bool DragData::HasText() const {
    if (!obj_) return false;
    FORMATETC fe{ (CLIPFORMAT)CF_UNICODETEXT, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    return obj_->QueryGetData(&fe) == S_OK;
}
inline std::wstring DragData::GetText() const {
    std::wstring r;
    detail::ReadDropBytes(obj_.Get(), (CLIPFORMAT)CF_UNICODETEXT, [&](const BYTE* data, SIZE_T bytes) {
        const wchar_t* begin = reinterpret_cast<const wchar_t*>(data);
        const wchar_t* end = std::wmemchr(begin, L'\0', bytes / sizeof(wchar_t));
        if (!end) return false;
        r.assign(begin, end);
        return true;
    });
    return r;
}
inline bool DragData::HasFiles() const {
    if (!obj_) return false;
    FORMATETC fe{ (CLIPFORMAT)CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    return obj_->QueryGetData(&fe) == S_OK;
}
inline std::vector<std::wstring> DragData::GetFiles() const {
    std::vector<std::wstring> out;
    if (!obj_) return out;
    FORMATETC fe{ (CLIPFORMAT)CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM sm{};
    if (FAILED(obj_->GetData(&fe, &sm))) return out;
    std::unique_ptr<STGMEDIUM, decltype(&ReleaseStgMedium)> storage(&sm, ReleaseStgMedium);
    if (sm.tymed == TYMED_HGLOBAL && sm.hGlobal && GlobalSize(sm.hGlobal) >= sizeof(DROPFILES)) {
        HDROP h = (HDROP)sm.hGlobal;
        UINT n = DragQueryFileW(h, 0xFFFFFFFF, nullptr, 0);
        for (UINT i = 0; i < n; ++i) {
            UINT len = DragQueryFileW(h, i, nullptr, 0);
            if (!len || len == UINT_MAX) return {};
            std::wstring s((size_t)len + 1, L'\0');   // +1 容纳结尾 NUL，避免 len==0 时越界写
            UINT got = DragQueryFileW(h, i, &s[0], len + 1);
            if (got != len) return {};
            s.resize(got);
            out.push_back(std::move(s));
        }
    }
    return out;
}
inline bool DragData::HasFormat(const wchar_t* formatName) const {
    if (!obj_ || !formatName) return false;
    CLIPFORMAT cf = (CLIPFORMAT)RegisterClipboardFormatW(formatName);
    if (!cf) return false;
    FORMATETC fe{ cf, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    return obj_->QueryGetData(&fe) == S_OK;
}
inline bool DragData::GetFormatData(const wchar_t* formatName, std::vector<BYTE>& out) const {
    out.clear();
    if (!obj_ || !formatName) return false;
    CLIPFORMAT cf = (CLIPFORMAT)RegisterClipboardFormatW(formatName);
    if (!cf) return false;
    return detail::ReadDropBytes(obj_.Get(), cf, [&](const BYTE* data, SIZE_T bytes) {
        out.assign(data, data + bytes);
        return true;
    });
}

// ===================== Window::DropTargetAt（命中 + 向上冒泡）=====================
inline UIElement* Window::DropTargetAt(float dipX, float dipY) {
    UIElement* e = HitTestElement(dipX, dipY);
    if (e && !e->IsEffectivelyEnabled()) return nullptr;
    while (e) { if (e->IsDropTargetEnabled()) return e; e = e->GetParent(); }
    return nullptr;
}

// ===================== OLE IDropTarget（路由到命中元素）=====================
namespace detail {
class WindowDropTarget : public IDropTarget {
public:
    explicit WindowDropTarget(Window* w) : window_(w) {}

    STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDropTarget)) {
            *ppv = static_cast<IDropTarget*>(this); AddRef(); return S_OK;
        }
        return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return (ULONG)InterlockedIncrement(&ref_); }
    STDMETHOD_(ULONG, Release)() override { LONG n = InterlockedDecrement(&ref_); if (n == 0) delete this; return (ULONG)n; }

    STDMETHOD(DragEnter)(IDataObject* obj, DWORD keyState, POINTL pt, DWORD* effect) override {
        ComPtr<IDropTarget> keep(this);
        data_ = DragData(obj);
        Dispatch(keyState, pt, effect ? *effect : (DWORD)DROPEFFECT_COPY, effect, Mode::Over);
        return S_OK;
    }
    STDMETHOD(DragOver)(DWORD keyState, POINTL pt, DWORD* effect) override {
        ComPtr<IDropTarget> keep(this);
        Dispatch(keyState, pt, effect ? *effect : (DWORD)DROPEFFECT_COPY, effect, Mode::Over);
        return S_OK;
    }
    STDMETHOD(DragLeave)() override {
        ComPtr<IDropTarget> keep(this);
        SendLeave();
        data_ = {};
        return S_OK;
    }
    STDMETHOD(Drop)(IDataObject* obj, DWORD keyState, POINTL pt, DWORD* effect) override {
        ComPtr<IDropTarget> keep(this);
        data_ = DragData(obj);
        Dispatch(keyState, pt, effect ? *effect : (DWORD)DROPEFFECT_COPY, effect, Mode::Drop);
        ClearHover();
        data_ = {};
        return S_OK;
    }

private:
    enum class Mode { Over, Drop };
    friend class ZufyUI::Window;
    void Detach() {
        window_ = nullptr;
        ClearHover();
        data_ = {};
    }

    UIElement* TargetAt(POINTL pt, float& lx, float& ly, float& wdx, float& wdy) {
        lx = ly = wdx = wdy = 0.0f;
        if (!window_ || !window_->GetHwnd()) return nullptr;
        POINT p{ pt.x, pt.y };
        ScreenToClient(window_->GetHwnd(), &p);
        wdx = window_->ScreenPxToDipX(p.x); wdy = window_->ScreenPxToDipY(p.y);
        UIElement* e = window_->DropTargetAt(wdx, wdy);
        if (e) {
            const Rect r = e->GetArrangedRect();
            lx = wdx - r.x;
            ly = wdy - r.y;
        }
        return e;
    }
    bool Attached() const {
        return window_ && hover_ && hoverLife_ &&
            hoverLife_->alive.load(std::memory_order_acquire) &&
            hover_->GetWindow() == window_;
    }
    void ClearHover() {
        hover_ = nullptr;
        hoverLife_.reset();
        hoverWindow_ = false;
    }
    void SendLeave() {
        UIElement* previous = Attached() ? hover_ : nullptr;
        const bool leaveWindow = hoverWindow_;
        ClearHover();
        DragEventArgs e{ data_, 0.0f, 0.0f, DROPEFFECT_NONE, DROPEFFECT_NONE, 0 };
        if (previous) previous->OnDragLeave(e);
        else if (window_ && leaveWindow) window_->DragLeave.Fire(e);
    }
    void Dispatch(DWORD keyState, POINTL pt, DWORD allowed, DWORD* effect, Mode mode) {
        if (effect) *effect = DROPEFFECT_NONE;
        if (!window_ || !window_->GetHwnd()) return;
        if (hover_ && !Attached()) ClearHover();
        float lx = 0.0f, ly = 0.0f, wdx = 0.0f, wdy = 0.0f;
        UIElement* target = TargetAt(pt, lx, ly, wdx, wdy);
        bool useWindow = (!target && window_->IsDropTargetEnabled());   // 未命中元素 → 整窗接收
        if (target != hover_ || useWindow != hoverWindow_) {
            if (hover_ || hoverWindow_) {
                SendLeave();
                if (!window_) return;
                target = TargetAt(pt, lx, ly, wdx, wdy);
                useWindow = !target && window_->IsDropTargetEnabled();
            }
            hover_ = target; hoverWindow_ = useWindow;
            if (hover_) {
                hoverLife_ = hover_->lifetime_;
                DragEventArgs e{ data_, lx, ly, allowed, DROPEFFECT_NONE, keyState };
                hover_->OnDragEnter(e);
                if (!Attached() || TargetAt(pt, lx, ly, wdx, wdy) != hover_) {
                    SendLeave();
                    return;
                }
            }
            else if (hoverWindow_) {
                DragEventArgs e{ data_, wdx, wdy, allowed, DROPEFFECT_NONE, keyState };
                window_->DragEnter.Fire(e);
            }
        }
        if (hover_) {
            const DWORD supported = allowed & hover_->GetAllowedDropEffects();
            DragEventArgs e{ data_, lx, ly, allowed, supported, keyState };
            if (mode == Mode::Drop) {
                const DWORD result = hover_->OnDrop(e);
                if (effect) *effect = result & supported;
            }
            else {
                hover_->OnDragOver(e);
                if (!Attached() || !hover_->IsEffectivelyEnabled() || !hover_->IsDropTargetEnabled()) {
                    SendLeave();
                    return;
                }
                if (effect) *effect = e.effect & allowed & hover_->GetAllowedDropEffects();
            }
        }
        else if (window_ && hoverWindow_ && window_->IsDropTargetEnabled()) {
            DragEventArgs e{ data_, wdx, wdy, allowed, allowed, keyState };
            if (mode == Mode::Drop) { window_->Drop.Fire(e); }
            else { window_->DragOver.Fire(e); }
            if (effect) *effect = e.effect & allowed;
        }
    }

    LONG ref_ = 1;                       // 我们持有的引用；RegisterDragDrop 会再 +1
    Window* window_ = nullptr;
    UIElement* hover_ = nullptr;
    std::shared_ptr<UIElement::LifetimeState> hoverLife_;
    bool hoverWindow_ = false;
    DragData data_;
};
} // namespace detail

// ===================== Window 成员实现 =====================
inline void Window::RegisterDropTarget() {
    if (!hwnd_ || dropTarget_) return;
    auto* dt = new detail::WindowDropTarget(this);       // ref_ = 1
    if (FAILED(RegisterDragDrop(hwnd_, dt))) { dt->Release(); dropTarget_ = nullptr; return; }
    dropTarget_ = dt;
}
inline void Window::UnregisterDropTarget() {
    if (dropTarget_) static_cast<detail::WindowDropTarget*>(dropTarget_)->Detach();
    if (hwnd_) RevokeDragDrop(hwnd_);
    if (dropTarget_) { dropTarget_->Release(); dropTarget_ = nullptr; }
}

// ===================== 阶段 2：拖出（IDataObject / IDropSource / BeginDrag）=====================
namespace detail {

// 内存实现的数据对象：持有若干 (格式, 字节) 项，GetData 时分配 HGLOBAL 返回。
class EnumFormatEtcImpl : public IEnumFORMATETC {
public:
    explicit EnumFormatEtcImpl(std::vector<FORMATETC> fes) : fes_(std::move(fes)) {}
    STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER; *ppv = nullptr;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IEnumFORMATETC)) { *ppv = static_cast<IEnumFORMATETC*>(this); AddRef(); return S_OK; }
        return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return (ULONG)InterlockedIncrement(&ref_); }
    STDMETHOD_(ULONG, Release)() override { LONG n = InterlockedDecrement(&ref_); if (n == 0) delete this; return (ULONG)n; }
    STDMETHOD(Next)(ULONG celt, FORMATETC* rgelt, ULONG* pceltFetched) override {
        ULONG n = 0; while (n < celt && idx_ < (ULONG)fes_.size()) rgelt[n++] = fes_[idx_++];
        if (pceltFetched) *pceltFetched = n;
        return (n == celt) ? S_OK : S_FALSE;
    }
    STDMETHOD(Skip)(ULONG celt) override { idx_ += celt; return (idx_ <= fes_.size()) ? S_OK : S_FALSE; }
    STDMETHOD(Reset)() override { idx_ = 0; return S_OK; }
    STDMETHOD(Clone)(IEnumFORMATETC** out) override { if (!out) return E_POINTER; *out = new EnumFormatEtcImpl(fes_); return S_OK; }
private:
    LONG ref_ = 1; std::vector<FORMATETC> fes_; ULONG idx_ = 0;
};

class DataObjectImpl : public IDataObject {
public:
    struct Item { CLIPFORMAT cf; std::vector<BYTE> bytes; };
    std::vector<Item> items;
    DWORD performedEffect_ = 0;   // 目标写入的 CFSTR_PERFORMEDDROPEFFECT（优化移动）

    STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDataObject)) { *ppv = static_cast<IDataObject*>(this); AddRef(); return S_OK; }
        return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return (ULONG)InterlockedIncrement(&ref_); }
    STDMETHOD_(ULONG, Release)() override { LONG n = InterlockedDecrement(&ref_); if (n == 0) delete this; return (ULONG)n; }

    STDMETHOD(GetData)(FORMATETC* fe, STGMEDIUM* sm) override {
        if (!fe || !sm) return E_INVALIDARG;
        if (fe->lindex != -1) return DV_E_LINDEX;
        if (fe->dwAspect != DVASPECT_CONTENT) return DV_E_DVASPECT;
        for (auto& it : items) if (it.cf == fe->cfFormat) {
            if (!(fe->tymed & TYMED_HGLOBAL)) return DV_E_TYMED;
            HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, it.bytes.size() ? it.bytes.size() : 1);
            if (!h) return E_OUTOFMEMORY;
            void* p = GlobalLock(h);
            if (!p) { GlobalFree(h); return STG_E_WRITEFAULT; }
            if (!it.bytes.empty()) memcpy(p, it.bytes.data(), it.bytes.size());
            GlobalUnlock(h);
            sm->tymed = TYMED_HGLOBAL; sm->hGlobal = h; sm->pUnkForRelease = nullptr;
            return S_OK;
        }
        return DV_E_FORMATETC;
    }
    STDMETHOD(GetDataHere)(FORMATETC*, STGMEDIUM*) override { return E_NOTIMPL; }
    STDMETHOD(QueryGetData)(FORMATETC* fe) override {
        if (!fe) return E_INVALIDARG;
        if (fe->lindex != -1) return DV_E_LINDEX;
        if (fe->dwAspect != DVASPECT_CONTENT) return DV_E_DVASPECT;
        for (auto& it : items) if (it.cf == fe->cfFormat) return (fe->tymed & TYMED_HGLOBAL) ? S_OK : DV_E_TYMED;
        return DV_E_FORMATETC;
    }
    STDMETHOD(GetCanonicalFormatEtc)(FORMATETC*, FORMATETC* out) override { if (out) out->ptd = nullptr; return E_NOTIMPL; }
    STDMETHOD(SetData)(FORMATETC* fe, STGMEDIUM* sm, BOOL release) override {
        if (!fe || !sm) return E_INVALIDARG;
        CLIPFORMAT performed = (CLIPFORMAT)RegisterClipboardFormatW(CFSTR_PERFORMEDDROPEFFECT);
        auto done = [&](HRESULT result) {
            if (release) ReleaseStgMedium(sm);
            return result;
        };
        if (!performed || fe->cfFormat != performed) return done(E_NOTIMPL);
        if (!(fe->tymed & TYMED_HGLOBAL) || sm->tymed != TYMED_HGLOBAL) return done(DV_E_TYMED);
        if (!sm->hGlobal || GlobalSize(sm->hGlobal) < sizeof(DWORD)) {
            return done(STG_E_INVALIDHANDLE);
        }
        const DWORD* p = static_cast<const DWORD*>(GlobalLock(sm->hGlobal));
        if (!p) {
            return done(STG_E_READFAULT);
        }
        performedEffect_ = *p;
        GlobalUnlock(sm->hGlobal);
        if (receipt_) receipt_->store(performedEffect_, std::memory_order_release);
        return done(S_OK);
    }
    STDMETHOD(EnumFormatEtc)(DWORD dir, IEnumFORMATETC** out) override {
        if (dir != DATADIR_GET || !out) return E_NOTIMPL;
        std::vector<FORMATETC> fes; fes.reserve(items.size());
        for (auto& it : items) { FORMATETC f{}; f.cfFormat = it.cf; f.dwAspect = DVASPECT_CONTENT; f.lindex = -1; f.tymed = TYMED_HGLOBAL; fes.push_back(f); }
        *out = new EnumFormatEtcImpl(std::move(fes));
        return S_OK;
    }
    STDMETHOD(DAdvise)(FORMATETC*, DWORD, IAdviseSink*, DWORD*) override { return OLE_E_ADVISENOTSUPPORTED; }
    STDMETHOD(DUnadvise)(DWORD) override { return OLE_E_ADVISENOTSUPPORTED; }
    STDMETHOD(EnumDAdvise)(IEnumSTATDATA**) override { return OLE_E_ADVISENOTSUPPORTED; }

private:
    friend class ZufyUI::DragDataBuilder;
    std::shared_ptr<std::atomic<DWORD>> receipt_;
    LONG ref_ = 1;
};

class DropSourceImpl : public IDropSource {
public:
    STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDropSource)) { *ppv = static_cast<IDropSource*>(this); AddRef(); return S_OK; }
        return E_NOINTERFACE;
    }
    STDMETHOD_(ULONG, AddRef)() override { return (ULONG)InterlockedIncrement(&ref_); }
    STDMETHOD_(ULONG, Release)() override { LONG n = InterlockedDecrement(&ref_); if (n == 0) delete this; return (ULONG)n; }
    // 松开左右键 → 落点；按 Esc → 取消
    STDMETHOD(QueryContinueDrag)(BOOL escape, DWORD keyState) override {
        if (escape) return DRAGDROP_S_CANCEL;
        if (!(keyState & MK_LBUTTON) && !(keyState & MK_RBUTTON)) return DRAGDROP_S_DROP;
        return S_OK;
    }
    STDMETHOD(GiveFeedback)(DWORD) override { return DRAGDROP_S_USEDEFAULTCURSORS; }
private:
    LONG ref_ = 1;
};

inline std::vector<BYTE> BuildHDrop(const std::vector<std::wstring>& files) {
    size_t wchars = 1;                       // 末尾双空
    for (auto& f : files) wchars += f.size() + 1;
    std::vector<BYTE> buf(sizeof(DROPFILES) + wchars * sizeof(wchar_t), 0);
    DROPFILES* df = (DROPFILES*)buf.data();
    df->pFiles = sizeof(DROPFILES);
    df->fWide = TRUE;
    wchar_t* p = (wchar_t*)(buf.data() + sizeof(DROPFILES));
    for (auto& f : files) { memcpy(p, f.c_str(), f.size() * sizeof(wchar_t)); p += f.size() + 1; }
    return buf;
}
} // namespace detail

// 组装拖出数据（链式）
class DragDataBuilder {
public:
    void AddText(const std::wstring& s) {
        if (s.find(L'\0') != std::wstring::npos) return;
        std::vector<BYTE> b((s.size() + 1) * sizeof(wchar_t));
        memcpy(b.data(), s.c_str(), b.size());
        items_.push_back({ (CLIPFORMAT)CF_UNICODETEXT, std::move(b) });
    }
    void AddFiles(const std::vector<std::wstring>& paths) {
        if (paths.empty()) return;
        for (const auto& path : paths)
            if (path.empty() || path.find(L'\0') != std::wstring::npos) return;
        items_.push_back({ (CLIPFORMAT)CF_HDROP, detail::BuildHDrop(paths) });
    }
    void AddFile(const std::wstring& path) { AddFiles({ path }); }
    void AddCustom(const wchar_t* formatName, const void* data, size_t bytes) {
        if (!formatName) return;
        CLIPFORMAT cf = (CLIPFORMAT)RegisterClipboardFormatW(formatName);
        if (!cf) return;
        std::vector<BYTE> b(bytes);
        if (bytes && data) memcpy(b.data(), data, bytes);
        items_.push_back({ cf, std::move(b) });
    }
    void SetPreferredEffect(DWORD eff) {
        CLIPFORMAT cf = (CLIPFORMAT)RegisterClipboardFormatW(CFSTR_PREFERREDDROPEFFECT);
        if (!cf) return;
        std::vector<BYTE> b(sizeof(DWORD));
        memcpy(b.data(), &eff, sizeof(DWORD));
        items_.push_back({ cf, std::move(b) });
    }
    bool Empty() const { return items_.empty(); }
    ComPtr<IDataObject> Build() const {
        auto* o = new detail::DataObjectImpl();
        ComPtr<IDataObject> p; p.Attach(o);   // 接管引用（o->ref_ 已为 1）
        o->items = items_;
        receipt_ = o->receipt_ = std::make_shared<std::atomic<DWORD>>(DROPEFFECT_NONE);
        return p;
    }
    // DoDragDrop 之后：目标写入的“已执行效果”（MOVE 表示资源管理器做了优化移动）
    DWORD PerformedEffect() const {
        return receipt_ ? receipt_->load(std::memory_order_acquire) : DROPEFFECT_NONE;
    }
private:
    friend class Window;
    std::vector<detail::DataObjectImpl::Item> items_;
    mutable std::shared_ptr<std::atomic<DWORD>> receipt_;
};

inline DWORD Window::BeginDrag(DragDataBuilder& data, DWORD allowed, UIElement*) {
    if (!hwnd_ || data.Empty()) return DROPEFFECT_NONE;
    ComPtr<IDataObject> obj = data.Build();
    if (!obj) return DROPEFFECT_NONE;
    auto receipt = data.receipt_;
    // 系统拖拽影像（半透明缩略图 + 落点动画）
    ComPtr<IDragSourceHelper> helper;
    if (SUCCEEDED(CoCreateInstance(CLSID_DragDropHelper, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(helper.GetAddressOf()))) && helper) {
        POINT pt = { 0, 0 };
        helper->InitializeFromWindow(hwnd_, &pt, obj.Get());
    }
    ComPtr<IDropSource> src; src.Attach(new detail::DropSourceImpl());
    DWORD effect = DROPEFFECT_NONE;
    const int windowId = GetId();
    oleDragActive_ = true;
    HRESULT hr = DoDragDrop(obj.Get(), src.Get(), allowed, &effect);
    // DoDragDrop dispatches messages that may close or destroy the source window.
    if (detail::AppCore::Instance().GetWindowById(windowId) == this) {
        oleDragActive_ = false;
        RefreshPointerCursor();
    }
    if (hr != DRAGDROP_S_DROP) return DROPEFFECT_NONE;
    const DWORD performed = receipt ? receipt->load(std::memory_order_acquire) : DROPEFFECT_NONE;
    return (performed ? performed : effect) & allowed;
}

} // namespace ZufyUI
