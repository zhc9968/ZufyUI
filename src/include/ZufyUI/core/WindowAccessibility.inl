#pragma once
// UI Automation and debug-channel implementation for Window/UIElement.
// Included by core/Window.h after the Window class is complete.
#include <uiautomation.h>
#include <oleauto.h>
#include <typeinfo>
#pragma comment(lib, "UIAutomationCore.lib")

namespace ZufyUI {

    // ============================================================================
    // 无障碍（UI Automation）—— 默认开启（见 Window::SetAccessibilityEnabled）
    // ----------------------------------------------------------------------------
    // 本库**不保存历史、不做文件读写**：provider 只按需返回「当前这一帧」的属性/树。
    //   每个 Window 一个根 provider（IRawElementProviderFragmentRoot）；
    //   每个 UIElement 一个 fragment provider（IRawElementProviderSimple + Fragment）。
    //   屏幕阅读器经 WM_GETOBJECT → UiaReturnRawElementProvider 取根。
    // 里程碑 1：树 + 基础属性 + 命中/焦点；pattern（Invoke/Value/Toggle…）与事件后续补。
    // ============================================================================
    namespace detail {

        // UIA lifetime invariants (do not relax):
        // 1. Providers are owned by UiaWindowContext; the context map changes only under UiaMutex.
        // 2. Window teardown calls ReleaseAccessibility before HWND ids/element tree are cleared.
        // 3. Every provider is DetachElement()'d before UiaDisconnectProvider/Release.
        // 4. Never hold UiaMutex across UiaDisconnectProvider: COM/RPC may re-enter the provider.
        // 5. WM_DESTROY calls UiaReturnRawElementProvider(hwnd,0,0,nullptr) to clear UIA's event map.
        // 6. Root and child providers use the same detach/disconnect path; no special-case leak.
        inline long UiaControlTypeOf(AccessibleRole r) {
            using R = AccessibleRole;
            switch (r) {
            case R::Button: return UIA_ButtonControlTypeId;
            case R::Text: return UIA_TextControlTypeId;
            case R::Edit: return UIA_EditControlTypeId;
            case R::CheckBox: return UIA_CheckBoxControlTypeId;
            case R::RadioButton: return UIA_RadioButtonControlTypeId;
            case R::ComboBox: return UIA_ComboBoxControlTypeId;
            case R::Slider: return UIA_SliderControlTypeId;
            case R::ProgressBar: return UIA_ProgressBarControlTypeId;
            case R::List: return UIA_ListControlTypeId;
            case R::ListItem: return UIA_ListItemControlTypeId;
            case R::Tree: return UIA_TreeControlTypeId;
            case R::TreeItem: return UIA_TreeItemControlTypeId;
            case R::Tab: return UIA_TabControlTypeId;
            case R::TabItem: return UIA_TabItemControlTypeId;
            case R::Menu: return UIA_MenuControlTypeId;
            case R::MenuItem: return UIA_MenuItemControlTypeId;
            case R::ScrollBar: return UIA_ScrollBarControlTypeId;
            case R::Window: return UIA_WindowControlTypeId;
            case R::Document: return UIA_DocumentControlTypeId;
            case R::DataGrid: return UIA_DataGridControlTypeId;
            case R::ToolTip: return UIA_ToolTipControlTypeId;
            case R::Group: default: return UIA_GroupControlTypeId;
            }
        }

        class ZufyUIElementProvider;

        // 线程归属契约：Window 只能在 STA UI 线程创建，provider 也在该 STA 线程创建/返回。
        // ProviderOptions_UseComThreading 让外部 STA/MTA 客户端调用经 COM 封送回此 STA；
        // 嵌套消息循环（Click、模态框）中的重入也发生在同一递归 UI 线程，因此不跨用户回调持锁等待。
        // UiaMutex 用于保护 context/provider 映射、析构与通知辅助路径，禁止依赖 COM/RPC 线程直接读控件。
        inline std::recursive_mutex& UiaMutex() {
            static std::recursive_mutex* m = new std::recursive_mutex();
            return *m;
        }

        struct UiaWindowContext {
            Window* window = nullptr;
            DWORD uiThreadId = 0;                 // provider 创建/归属的 STA UI 线程
            ComPtr<IRawElementProviderSimple> root;                            // 根 provider
            std::unordered_map<UIElement*, ZufyUIElementProvider*> elements;   // 元素缓存（元素销毁时移除）
        };
        using UiaContextPtr = std::shared_ptr<UiaWindowContext>;
        inline std::unordered_map<Window*, UiaContextPtr>& UiaContexts() {
            static auto* m = new std::unordered_map<Window*, UiaContextPtr>();
            return *m;
        }

        class ZufyUIElementProvider : public IRawElementProviderSimple,
                                      public IRawElementProviderFragment,
                                      public IRawElementProviderFragmentRoot,
                                      public IInvokeProvider,
                                      public IToggleProvider,
                                      public IValueProvider,
                                      public IRangeValueProvider,
                                      public IExpandCollapseProvider {
        public:
            ZufyUIElementProvider(const UiaContextPtr& ctx, UIElement* e, bool isRoot)
                : ctx_(ctx), elem_(e), isRoot_(isRoot) {}

            static ZufyUIElementProvider* EnsureElementProvider(const UiaContextPtr& ctx, UIElement* e) {
                if (!ctx || !e) return nullptr;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                auto it = ctx->elements.find(e);
                if (it != ctx->elements.end() && it->second) return it->second;
                auto* prov = new ZufyUIElementProvider(ctx, e, false);   // ref=1，由 ctx 缓存持有
                ctx->elements[e] = prov;
                return prov;
            }
            UIElement* Element() const { return elem_; }
            void DetachElement() {
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                elem_ = nullptr;
            }

            // ---- IUnknown ----
            ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&ref_); }
            ULONG STDMETHODCALLTYPE Release() override {
                ULONG r = (ULONG)InterlockedDecrement(&ref_);
                if (r == 0) {
                    std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                    if (isRoot_ && ctx_) ctx_->root.Detach();
                    delete this;
                }
                return r;
            }
            HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
                if (!ppv) return E_INVALIDARG; *ppv = nullptr;
                if (riid == __uuidof(IUnknown) || riid == __uuidof(IRawElementProviderSimple))
                    *ppv = static_cast<IRawElementProviderSimple*>(this);
                else if (riid == __uuidof(IRawElementProviderFragment))
                    *ppv = static_cast<IRawElementProviderFragment*>(this);
                else if (riid == __uuidof(IRawElementProviderFragmentRoot))
                    *ppv = static_cast<IRawElementProviderFragmentRoot*>(this);
                else if (riid == __uuidof(IInvokeProvider)) *ppv = static_cast<IInvokeProvider*>(this);
                else if (riid == __uuidof(IToggleProvider)) *ppv = static_cast<IToggleProvider*>(this);
                else if (riid == __uuidof(IValueProvider)) *ppv = static_cast<IValueProvider*>(this);
                else if (riid == __uuidof(IRangeValueProvider)) *ppv = static_cast<IRangeValueProvider*>(this);
                else if (riid == __uuidof(IExpandCollapseProvider)) *ppv = static_cast<IExpandCollapseProvider*>(this);
                else return E_NOINTERFACE;
                AddRef(); return S_OK;
            }

            // ---- IRawElementProviderSimple ----
            HRESULT STDMETHODCALLTYPE get_ProviderOptions(ProviderOptions* p) override {
                if (!p) return E_INVALIDARG;
                // 经 COM 封送到 provider 所属的 STA 后再访问 UIElement；跨进程 STA/MTA 客户端回归见
                // src/tests/modules/test_uia_threading.cpp（含并发 UI 修改与嵌套消息循环重入）。
                *p = ProviderOptions_ServerSideProvider | ProviderOptions_UseComThreading;
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE GetPatternProvider(PATTERNID id, IUnknown** p) override {
                if (!p) return E_INVALIDARG; *p = nullptr;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!elem_) return S_OK;
                AccessibleRole r = elem_->GetAccessibleRole();
                switch (id) {
                case UIA_InvokePatternId:
                    if (r == AccessibleRole::Button || r == AccessibleRole::MenuItem)
                        return QueryInterface(__uuidof(IInvokeProvider), (void**)p);
                    break;
                case UIA_TogglePatternId:
                    if (elem_->GetAccessibleToggleState() >= 0)
                        return QueryInterface(__uuidof(IToggleProvider), (void**)p);
                    break;
                case UIA_ValuePatternId:
                    if (r == AccessibleRole::Edit || r == AccessibleRole::Document)
                        return QueryInterface(__uuidof(IValueProvider), (void**)p);
                    break;
                case UIA_RangeValuePatternId:
                    if (r == AccessibleRole::Slider || r == AccessibleRole::ProgressBar)
                        return QueryInterface(__uuidof(IRangeValueProvider), (void**)p);
                    break;
                case UIA_ExpandCollapsePatternId:
                    if (elem_->GetAccessibleExpandState() >= 0)
                        return QueryInterface(__uuidof(IExpandCollapseProvider), (void**)p);
                    break;
                default: break;
                }
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE GetPropertyValue(PROPERTYID id, VARIANT* p) override {
                if (!p) return E_INVALIDARG; VariantInit(p);
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!elem_) return S_OK;
                switch (id) {
                case UIA_ControlTypePropertyId: p->vt = VT_I4; p->lVal = UiaControlTypeOf(elem_->GetAccessibleRole()); break;
                case UIA_NamePropertyId: { std::wstring n = elem_->GetAccessibleName(); if (!n.empty()) { p->vt = VT_BSTR; p->bstrVal = SysAllocString(n.c_str()); } break; }
                case UIA_AutomationIdPropertyId: { std::wstring a = elem_->GetAutomationIdOrAuto(); p->vt = VT_BSTR; p->bstrVal = SysAllocString(a.c_str()); break; }
                case UIA_FrameworkIdPropertyId: p->vt = VT_BSTR; p->bstrVal = SysAllocString(L"ZufyUI"); break;
                case UIA_IsEnabledPropertyId: p->vt = VT_BOOL; p->boolVal = elem_->IsEffectivelyEnabled() ? VARIANT_TRUE : VARIANT_FALSE; break;
                case UIA_IsOffscreenPropertyId: p->vt = VT_BOOL; p->boolVal = elem_->IsVisible() ? VARIANT_FALSE : VARIANT_TRUE; break;
                case UIA_IsKeyboardFocusablePropertyId: p->vt = VT_BOOL; p->boolVal = elem_->IsFocusable() ? VARIANT_TRUE : VARIANT_FALSE; break;
                case UIA_HasKeyboardFocusPropertyId: p->vt = VT_BOOL; p->boolVal = (ctx_ && ctx_->window && ctx_->window->GetFocusedElement() == elem_) ? VARIANT_TRUE : VARIANT_FALSE; break;
                case UIA_IsControlElementPropertyId: p->vt = VT_BOOL; p->boolVal = VARIANT_TRUE; break;
                case UIA_IsContentElementPropertyId: p->vt = VT_BOOL; p->boolVal = VARIANT_TRUE; break;
                case UIA_ProcessIdPropertyId: p->vt = VT_I4; p->lVal = (LONG)GetCurrentProcessId(); break;
                case UIA_NativeWindowHandlePropertyId:
                    if (isRoot_ && ctx_ && ctx_->window) { p->vt = VT_I4; p->lVal = (LONG)(INT_PTR)ctx_->window->GetHwnd(); }
                    break;
                case UIA_BoundingRectanglePropertyId: {
                    double b[4];
                    if (GetScreenRect(b)) {
                        SAFEARRAY* sa = SafeArrayCreateVector(VT_R8, 0, 4);
                        if (sa) { for (LONG i = 0; i < 4; ++i) SafeArrayPutElement(sa, &i, &b[i]); p->vt = VT_R8 | VT_ARRAY; p->parray = sa; }
                    }
                    break;
                }
                default: break;
                }
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_HostRawElementProvider(IRawElementProviderSimple** p) override {
                if (p) *p = nullptr;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (isRoot_ && ctx_ && ctx_->window && ctx_->window->GetHwnd())
                    return UiaHostProviderFromHwnd(ctx_->window->GetHwnd(), p);
                return S_OK;
            }

            // ---- IRawElementProviderFragment ----
            HRESULT STDMETHODCALLTYPE Navigate(NavigateDirection dir, IRawElementProviderFragment** p) override {
                if (p) *p = nullptr;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!elem_ || !ctx_) return S_OK;
                UIElement* t = nullptr;
                if (dir == NavigateDirection_Parent) {
                    t = elem_->GetParent();
                }
                else {
                    std::vector<UIElement*> kids = elem_->GetAccessibleChildren();
                    if (dir == NavigateDirection_FirstChild) { if (!kids.empty()) t = kids.front(); }
                    else if (dir == NavigateDirection_LastChild) { if (!kids.empty()) t = kids.back(); }
                    else if (dir == NavigateDirection_NextSibling || dir == NavigateDirection_PreviousSibling) {
                        UIElement* par = elem_->GetParent();
                        if (par) {
                            std::vector<UIElement*> sib = par->GetAccessibleChildren();
                            for (size_t i = 0; i < sib.size(); ++i) if (sib[i] == elem_) {
                                int j = (dir == NavigateDirection_NextSibling) ? (int)i + 1 : (int)i - 1;
                                if (j >= 0 && j < (int)sib.size()) t = sib[j];
                                break;
                            }
                        }
                    }
                }
                if (t) {
                    ZufyUIElementProvider* prov = EnsureElementProvider(ctx_, t);
                    if (prov) prov->QueryInterface(__uuidof(IRawElementProviderFragment), (void**)p);
                }
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE GetRuntimeId(SAFEARRAY** p) override {
                if (!p) return E_INVALIDARG; *p = nullptr;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                int rid[2] = { UiaAppendRuntimeId, (int)(INT_PTR)elem_ };
                SAFEARRAY* sa = SafeArrayCreateVector(VT_I4, 0, 2);
                if (!sa) return E_OUTOFMEMORY;
                for (LONG i = 0; i < 2; ++i) SafeArrayPutElement(sa, &i, &rid[i]);
                *p = sa; return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_BoundingRectangle(UiaRect* r) override {
                if (!r) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                double b[4] = { 0, 0, 0, 0 }; GetScreenRect(b);
                r->left = b[0]; r->top = b[1]; r->width = b[2]; r->height = b[3];
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE GetEmbeddedFragmentRoots(SAFEARRAY** p) override { if (p) *p = nullptr; return S_OK; }
            HRESULT STDMETHODCALLTYPE SetFocus() override {
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (HRESULT hr = ActionStatus(); FAILED(hr)) return hr;
                if (!elem_->IsFocusable()) return UIA_E_INVALIDOPERATION;
                if (Window* w = elem_->GetWindow()) w->FocusElement(elem_);
                else return UIA_E_ELEMENTNOTAVAILABLE;
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_FragmentRoot(IRawElementProviderFragmentRoot** p) override {
                if (!p) return E_INVALIDARG; *p = nullptr;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (ctx_ && ctx_->root) ctx_->root->QueryInterface(__uuidof(IRawElementProviderFragmentRoot), (void**)p);
                return S_OK;
            }

            // ---- IRawElementProviderFragmentRoot（仅根有效）----
            HRESULT STDMETHODCALLTYPE ElementProviderFromPoint(double x, double y, IRawElementProviderFragment** p) override {
                if (p) *p = nullptr;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!ctx_ || !ctx_->window) return S_OK;
                HWND h = ctx_->window->GetHwnd(); if (!h) return S_OK;
                UINT dpi = GetDpiForWindow(h); if (!dpi) dpi = 96;
                POINT pt = { (LONG)x, (LONG)y };
                ScreenToClient(h, &pt);
                float dx = pt.x * 96.0f / dpi, dy = pt.y * 96.0f / dpi;
                UIElement* target = ctx_->window->HitTestElementDIP(dx, dy);
                // 先子后父：命中元素本身若还有“包含该点、且可见”的后代，继续下潜
                //   （Label 内嵌 Button/图标等命中不冒泡的情形，自动化应拿到最深的那个）
                while (target) {
                    UIElement* next = nullptr;
                    for (UIElement* c : target->GetChildren()) {
                        if (c && c->IsVisible() && c->GetArrangedRect().Contains(dx, dy)) { next = c; break; }
                    }
                    if (!next) break;
                    target = next;
                }
                while (target && target->IsAccessibilityIgnored()) target = target->GetParent();
                if (!target) return S_OK;
                ZufyUIElementProvider* prov = EnsureElementProvider(ctx_, target);
                if (prov) prov->QueryInterface(__uuidof(IRawElementProviderFragment), (void**)p);
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE GetFocus(IRawElementProviderFragment** p) override {
                if (p) *p = nullptr;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!ctx_ || !ctx_->window) return S_OK;
                UIElement* f = ctx_->window->GetFocusedElement();
                if (!f) return S_OK;
                ZufyUIElementProvider* prov = EnsureElementProvider(ctx_, f);
                if (prov) prov->QueryInterface(__uuidof(IRawElementProviderFragment), (void**)p);
                return S_OK;
            }

            // ---- Pattern 实现 ----
            HRESULT STDMETHODCALLTYPE Invoke() override {
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (HRESULT hr = ActionStatus(); FAILED(hr)) return hr;
                elem_->AccessibilityInvoke();
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE Toggle() override {
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (HRESULT hr = ActionStatus(); FAILED(hr)) return hr;
                if (elem_->GetAccessibleToggleState() < 0) return UIA_E_INVALIDOPERATION;
                elem_->AccessibilityToggle();
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_ToggleState(ToggleState* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!elem_) return E_FAIL;
                int s = elem_->GetAccessibleToggleState();
                *p = (s == 1) ? ToggleState_On : (s == 2) ? ToggleState_Indeterminate : ToggleState_Off;
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE SetValue(LPCWSTR v) override {
                if (!v) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (HRESULT hr = ActionStatus(); FAILED(hr)) return hr;
                if (elem_->IsAccessibleReadOnly()) return UIA_E_INVALIDOPERATION;
                elem_->SetAccessibleValue(v);
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_Value(BSTR* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!elem_) return E_FAIL;
                *p = SysAllocString(elem_->GetAccessibleValue().c_str()); return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_Value(double* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!elem_) return E_FAIL;
                *p = elem_->GetAccessibleRangeValue(); return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_IsReadOnly(BOOL* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!elem_) return E_FAIL;
                *p = elem_->IsAccessibleReadOnly() ? TRUE : FALSE; return S_OK;
            }
            HRESULT STDMETHODCALLTYPE SetValue(double v) override {
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (HRESULT hr = ActionStatus(); FAILED(hr)) return hr;
                if (elem_->IsAccessibleReadOnly()) return UIA_E_INVALIDOPERATION;
                if (!std::isfinite(v) || v < elem_->GetAccessibleRangeMin() ||
                    v > elem_->GetAccessibleRangeMax())
                    return E_INVALIDARG;
                elem_->SetAccessibleRangeValue(v);
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_Minimum(double* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                *p = elem_ ? elem_->GetAccessibleRangeMin() : 0.0; return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_Maximum(double* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                *p = elem_ ? elem_->GetAccessibleRangeMax() : 0.0; return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_LargeChange(double* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                *p = elem_ ? elem_->GetAccessibleRangeStep() : 0.0; return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_SmallChange(double* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                *p = elem_ ? elem_->GetAccessibleRangeStep() : 0.0; return S_OK;
            }
            HRESULT STDMETHODCALLTYPE Expand() override {
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (HRESULT hr = ActionStatus(); FAILED(hr)) return hr;
                const int state = elem_->GetAccessibleExpandState();
                if (state < 0 || state == 2) return UIA_E_INVALIDOPERATION;
                if (!state) elem_->AccessibilityExpand();
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE Collapse() override {
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (HRESULT hr = ActionStatus(); FAILED(hr)) return hr;
                const int state = elem_->GetAccessibleExpandState();
                if (state < 0 || state == 2) return UIA_E_INVALIDOPERATION;
                if (state) elem_->AccessibilityCollapse();
                return S_OK;
            }
            HRESULT STDMETHODCALLTYPE get_ExpandCollapseState(ExpandCollapseState* p) override {
                if (!p) return E_INVALIDARG;
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                if (!elem_) return E_FAIL;
                int s = elem_->GetAccessibleExpandState();
                *p = (s == 1) ? ExpandCollapseState_Expanded : (s == 2) ? ExpandCollapseState_LeafNode : ExpandCollapseState_Collapsed;
                return S_OK;
            }

        private:
            HRESULT ActionStatus() const {
                if (!elem_ || !ctx_ || !ctx_->window) return UIA_E_ELEMENTNOTAVAILABLE;
                if (!elem_->IsEffectivelyEnabled()) return UIA_E_ELEMENTNOTENABLED;
                for (const UIElement* p = elem_; p; p = p->GetParent())
                    if (!p->IsVisible()) return UIA_E_INVALIDOPERATION;
                return S_OK;
            }
            bool GetScreenRect(double out[4]) const {
                out[0] = out[1] = out[2] = out[3] = 0;
                if (!elem_ || !ctx_ || !ctx_->window) return false;
                HWND h = ctx_->window->GetHwnd(); if (!h) return false;
                UINT dpi = GetDpiForWindow(h); if (!dpi) dpi = 96;
                double s = dpi / 96.0;
                Rect r = elem_->GetArrangedRect();
                POINT tl = { (LONG)(r.x * s), (LONG)(r.y * s) };
                POINT br = { (LONG)((r.x + r.width) * s), (LONG)((r.y + r.height) * s) };
                ClientToScreen(h, &tl); ClientToScreen(h, &br);
                out[0] = (double)tl.x; out[1] = (double)tl.y; out[2] = (double)(br.x - tl.x); out[3] = (double)(br.y - tl.y);
                return true;
            }
            LONG ref_ = 1;
            UiaContextPtr ctx_;
            UIElement* elem_ = nullptr;
            bool isRoot_ = false;
        };

        inline IRawElementProviderSimple* EnsureRootProvider(Window* w) {
            if (!w) return nullptr;
            std::lock_guard<std::recursive_mutex> lock(UiaMutex());
            auto& slot = UiaContexts()[w];
            if (!slot) slot = std::make_shared<UiaWindowContext>();
            auto& ctx = *slot;
            ctx.window = w;
            if (!ctx.uiThreadId) ctx.uiThreadId = GetCurrentThreadId();
            if (ctx.root) return ctx.root.Get();
            auto* root = new ZufyUIElementProvider(slot, w->GetRootLayout().get(), true);
            ctx.root.Attach(root);   // ref=1
            return root;
        }

        inline void ReleaseAccessibility(Window* w) {
            std::vector<ZufyUIElementProvider*> providers;
            ZufyUIElementProvider* root = nullptr;
            UiaContextPtr ctx;
            {
                std::lock_guard<std::recursive_mutex> lock(UiaMutex());
                auto it = UiaContexts().find(w);
                if (it == UiaContexts().end()) return;
                ctx = it->second;
                UiaContexts().erase(it);
                if (!ctx) return;
                ctx->window = nullptr;
                providers.reserve(ctx->elements.size());
                for (auto& kv : ctx->elements) if (kv.second) providers.push_back(kv.second);
                ctx->elements.clear();
                for (auto* p : providers) p->DetachElement();
                if (ctx->root) {
                    root = static_cast<ZufyUIElementProvider*>(ctx->root.Detach());
                    if (root) root->DetachElement();
                }
            }
            // UiaDisconnectProvider can synchronously call back into the provider.
            // Never hold the context mutex across it: a COM/RPC callback would deadlock.
            for (auto* p : providers) {
                UiaDisconnectProvider(reinterpret_cast<IRawElementProviderSimple*>(p));
                p->Release();
            }
            if (root) {
                UiaDisconnectProvider(reinterpret_cast<IRawElementProviderSimple*>(root));
                root->Release();
            }
        }

        inline void NotifyUiaWindowDestroyed(HWND hwnd) {
            // Required by UiaReturnRawElementProvider: releases references that
            // UIA's raised-event map holds for this HWND.
            if (hwnd) UiaReturnRawElementProvider(hwnd, 0, 0, nullptr);
        }

        inline LRESULT HandleGetObject(Window* w, HWND hwnd, WPARAM wParam, LPARAM lParam) {
            if (!w) return 0;
            if ((LONG_PTR)lParam == (LONG_PTR)UiaRootObjectId) {
                IRawElementProviderSimple* root = EnsureRootProvider(w);
                if (root) return UiaReturnRawElementProvider(hwnd, wParam, lParam, root);
                return 0;
            }
            if ((LONG_PTR)lParam == (LONG_PTR)OBJID_CLIENT) {
                IRawElementProviderSimple* host = nullptr;
                if (SUCCEEDED(UiaHostProviderFromHwnd(hwnd, &host)) && host)
                    return UiaReturnRawElementProvider(hwnd, wParam, lParam, host);
            }
            return 0;
        }

    } // namespace detail

    namespace detail {
        inline IRawElementProviderSimple* ProviderForElement(UIElement* e) {
            if (!e) return nullptr;
            std::lock_guard<std::recursive_mutex> lock(UiaMutex());
            Window* w = e->GetWindow(); if (!w) return nullptr;
            auto it = UiaContexts().find(w); if (it == UiaContexts().end()) return nullptr;
            auto* p = ZufyUIElementProvider::EnsureElementProvider(it->second, e);
            if (p) p->AddRef();
            return p;
        }
    }
    inline void UIElement::AccessibilityNotifyPropertyChanged() {
        if (!UiaClientsAreListening()) return;
        IRawElementProviderSimple* p = detail::ProviderForElement(this);
        if (!p) return;
        VARIANT oldV; VariantInit(&oldV);
        AccessibleRole r = GetAccessibleRole();
        if (r == AccessibleRole::Edit || r == AccessibleRole::Document) {
            VARIANT nv; VariantInit(&nv); nv.vt = VT_BSTR; nv.bstrVal = SysAllocString(GetAccessibleValue().c_str());
            UiaRaiseAutomationPropertyChangedEvent(p, UIA_ValueValuePropertyId, oldV, nv);
            VariantClear(&nv);
        }
        int ts = GetAccessibleToggleState();
        if (ts >= 0) {
            VARIANT nv; VariantInit(&nv); nv.vt = VT_I4;
            nv.lVal = (ts == 1) ? ToggleState_On : (ts == 2) ? ToggleState_Indeterminate : ToggleState_Off;
            UiaRaiseAutomationPropertyChangedEvent(p, UIA_ToggleToggleStatePropertyId, oldV, nv);
        }
        if (r == AccessibleRole::Slider || r == AccessibleRole::ProgressBar) {
            VARIANT nv; VariantInit(&nv); nv.vt = VT_R8; nv.dblVal = GetAccessibleRangeValue();
            UiaRaiseAutomationPropertyChangedEvent(p, UIA_RangeValueValuePropertyId, oldV, nv);
        }
        p->Release();
    }
    inline void UIElement::AccessibilityNotifyStructureChanged() {
        if (!UiaClientsAreListening()) return;
        IRawElementProviderSimple* p = detail::ProviderForElement(this);
        if (p) {
            UiaRaiseStructureChangedEvent(p, StructureChangeType_ChildrenInvalidated, nullptr, 0);
            p->Release();
        }
    }
    inline void UIElement::AccessibilityNotifyFocus() {
        if (!UiaClientsAreListening()) return;
        Window* w = GetWindow(); if (!w || !w->IsAccessibilityEnabled()) return;
        IRawElementProviderSimple* root = nullptr;
        {
            std::lock_guard<std::recursive_mutex> lock(detail::UiaMutex());
            root = detail::EnsureRootProvider(w);
            if (root) root->AddRef();
        }
        if (root) {
            UiaRaiseAutomationEvent(root, UIA_AutomationFocusChangedEventId);
            root->Release();
        }
    }
    inline void Window::ForgetAccessibleElement(UIElement* e) {
        detail::ZufyUIElementProvider* provider = nullptr;
        {
            std::lock_guard<std::recursive_mutex> lock(detail::UiaMutex());
            auto it = detail::UiaContexts().find(this);
            if (it == detail::UiaContexts().end() || !it->second) return;
            auto& elements = it->second->elements;
            auto jt = elements.find(e);
            if (jt == elements.end()) return;
            provider = jt->second;
            elements.erase(jt);
            if (provider) provider->DetachElement();
        }
        if (provider) {
            // Do not call into UIA while holding the context mutex: the COM/RPC
            // callback can re-enter the provider and deadlock on that mutex.
            UiaDisconnectProvider(reinterpret_cast<IRawElementProviderSimple*>(provider));
            provider->Release();
        }
    }

    // ============================================================================
    // 调试 / 自动化通道（默认关；只返回"当前这一帧"；库不做文件读写）
    //   ZufyUI::SetDebugEnabled(true) 后，外部工具向后台调度窗口
    //   （类名 "ZufyUI_DispatcherWindow"）发 WM_COPYDATA：
    //     wParam = 回复窗口 HWND；dwData = 命令号；lpData/cbData = 可选 UTF-16 参数
    //   命令：1 Ping / 2 ListWindows / 3 GetFrameStats / 4 GetElementTree /
    //         5 ForceRepaint / 6 SetElementText("automationId\ttext") /
    //         7 InvokeElement(id) / 8 FocusElement(id)
    //         ... 1..23 为兼容命令；24 vNext 只读总览 / 25 最后帧损伤与 PaintPlan /
    //         26 缓存 / 27 主题 / 28 Overlay+Tooltip+Focus / 29 进程窗口清单。
    //         24..29 仅作用于接收消息的 Window，返回 "OK\nkey=value..." 或 "ERR code\n"。
    //   回复：向 wParam 发 WM_COPYDATA，dwData=0x5A554631('ZUF1')，lpData=UTF-16 文本。
    // ============================================================================
    namespace detail {
        inline const wchar_t* AriaRoleName(AccessibleRole r) {
            switch (r) {
            case AccessibleRole::Button: return L"Button";
            case AccessibleRole::Text: return L"Text";
            case AccessibleRole::Edit: return L"Edit";
            case AccessibleRole::CheckBox: return L"CheckBox";
            case AccessibleRole::RadioButton: return L"RadioButton";
            case AccessibleRole::ComboBox: return L"ComboBox";
            case AccessibleRole::Slider: return L"Slider";
            case AccessibleRole::ProgressBar: return L"ProgressBar";
            case AccessibleRole::List: return L"List";
            case AccessibleRole::ListItem: return L"ListItem";
            case AccessibleRole::Tree: return L"Tree";
            case AccessibleRole::TreeItem: return L"TreeItem";
            case AccessibleRole::Tab: return L"Tab";
            case AccessibleRole::TabItem: return L"TabItem";
            case AccessibleRole::Menu: return L"Menu";
            case AccessibleRole::MenuItem: return L"MenuItem";
            case AccessibleRole::ScrollBar: return L"ScrollBar";
            case AccessibleRole::Window: return L"Window";
            case AccessibleRole::Document: return L"Document";
            case AccessibleRole::DataGrid: return L"DataGrid";
            case AccessibleRole::ToolTip: return L"ToolTip";
            case AccessibleRole::Group: return L"Group";
            default: return L"None";
            }
        }
        // RTTI 类型名（MSVC: ".?AVButton@ZufyUI@@" → "Button"）
        inline std::wstring TypeNameOf(UIElement* e) {
            if (!e) return L"";
            std::string n = typeid(*e).name();
            size_t p = n.find("AV");
            if (p != std::string::npos) n = n.substr(p + 2);
            size_t at = n.find('@');
            if (at != std::string::npos) n = n.substr(0, at);
            return std::wstring(n.begin(), n.end());
        }
        inline int CountElements(UIElement* e, int* visibleOut) {
            if (!e) return 0;
            int total = 1;
            if (visibleOut && e->IsVisible()) (*visibleOut)++;
            for (UIElement* c : e->GetChildren()) total += CountElements(c, visibleOut);
            return total;
        }
        inline void CollectAll(UIElement* e, std::vector<UIElement*>& out) {
            if (!e) return;
            out.push_back(e);
            for (UIElement* c : e->GetChildren()) CollectAll(c, out);
        }
        // Top-N 热点（kind: 1=重绘 2=布局 3=缓存 4=绘制）
        inline std::wstring DumpTopN(int kind, int n) {
            std::vector<UIElement*> all;
            for (Window* w : AppCore::Instance().Windows()) if (w) CollectAll(w->GetRootLayout().get(), all);
            auto key = [kind](UIElement* e) -> double {
                switch (kind) {
                case 1: return (double)e->DebugRepaintCount();
                case 2: return (double)(e->DebugMeasureCount() + e->DebugArrangeCount());
                case 3: return (double)e->DebugCacheBytes();
                case 4: return (double)e->DebugDrawCount();
                default: return (double)(e->DebugRepaintCount() + e->DebugMeasureCount() + e->DebugArrangeCount());
                }
            };
            std::sort(all.begin(), all.end(), [&](UIElement* a, UIElement* b) { return key(a) > key(b); });
            if (n <= 0 || n > (int)all.size()) n = (int)all.size();
            const wchar_t* title = kind == 1 ? L"重绘" : kind == 2 ? L"布局" : kind == 3 ? L"缓存" : kind == 4 ? L"绘制" : L"综合";
            std::wstring out; wchar_t hb[128];
            swprintf(hb, 128, L"Top %d %s（共 %d 个元素）\n", n, title, (int)all.size()); out = hb;
            for (int i = 0; i < n; ++i) {
                UIElement* e = all[i]; wchar_t b[256];
                if (kind == 3) swprintf(b, 256, L"%.1f KB\t%s\t%s\t%s\n", key(e) / 1024.0,   // 缓存一律用 KB
                    TypeNameOf(e).c_str(), e->GetAccessibleName().c_str(), e->GetAutomationIdOrAuto().c_str());
                else swprintf(b, 256, L"%.0f\t%s\t%s\t%s\n", key(e),
                    TypeNameOf(e).c_str(), e->GetAccessibleName().c_str(), e->GetAutomationIdOrAuto().c_str());
                out += b;
            }
            return out;
        }
        inline void ResetDebugCounters() {
            std::vector<UIElement*> all;
            for (Window* w : AppCore::Instance().Windows()) if (w) CollectAll(w->GetRootLayout().get(), all);
            for (UIElement* e : all) e->DebugResetCounters();
        }
        inline void DumpElement(UIElement* e, int depth, std::wstring& out) {
            if (!e || !e->IsVisible()) return;
            out.append((size_t)depth * 2, L' ');                       // 缩进：2 空格/层（列 0 前缀）
            out += TypeNameOf(e); out += L'\t';  // 列0：类型（RTTI）
            out += e->GetAccessibleName(); out += L'\t';                // 列1：名称
            out += e->GetAutomationIdOrAuto(); out += L'\t';            // 列2：AutomationId
            Rect rc = e->GetArrangedRect();                             // 列3：矩形
            wchar_t b[96];
            swprintf(b, 96, L"%.0f,%.0f %.0fx%.0f\n", rc.x, rc.y, rc.width, rc.height);
            out += b;
            for (UIElement* c : e->GetAccessibleChildren()) DumpElement(c, depth + 1, out);
        }
        inline std::wstring DumpWindowTree(Window* w) {
            std::wstring out;
            if (!w) return out;
            wchar_t hb[48];
            swprintf(hb, 48, L"Window hwnd=0x%llX\n", (unsigned long long)(uintptr_t)w->GetHwnd());
            out = hb;
            DumpElement(w->GetRootLayout().get(), 1, out);
            return out;
        }
        inline std::wstring DumpFrameStats(Window* w) {
            if (!w) return std::wstring();
            const FrameStats& s = w->DebugStats();
            wchar_t b[768];
            swprintf(b, 768, L"hwnd=0x%llX frame=%llu interval=%.2fms dt=%.2fms advance=%.2fms render=%.2fms cache=%.2fms compose=%.2fms present=%.2fms frameWall=%.2fms elems=%d vis=%d pending=%d anims=%d\n",
                (unsigned long long)(uintptr_t)w->GetHwnd(), s.frame, s.frameIntervalMs, s.deltaTimeMs,
                s.advanceMs, s.renderMs, s.cacheMs, s.composeMs, s.presentMs, s.frameMs,
                s.elementCount, s.visibleCount, s.pendingRepaint, s.activeAnims);
            return b;
        }
        // 单个控件的实时详细信息（类型/状态/动画/脏标志/计数/耗时/缓存/父链…）
        inline std::wstring DumpElementInfo(UIElement* e) {
            if (!e) return L"(未找到)";
            Rect rc = e->GetArrangedRect(); Size ds = e->GetDesiredSize();
            std::wstring s; wchar_t b[768];
            swprintf(b, 768, L"类型: %s\r\n角色: %s\r\n名称: %s\r\nAutomationId: %s\r\n\r\n",
                TypeNameOf(e).c_str(), AriaRoleName(e->GetAccessibleRole()), e->GetAccessibleName().c_str(), e->GetAutomationIdOrAuto().c_str());
            s += b;
            swprintf(b, 768, L"矩形: %.1f, %.1f  %.1f x %.1f\r\n期望尺寸: %.1f x %.1f\r\n\r\n",
                rc.x, rc.y, rc.width, rc.height, ds.width, ds.height);
            s += b;
            swprintf(b, 768, L"状态: 可见=%d 启用=%d 可聚焦=%d 焦点=%d 悬停=%d 按下=%d\r\n\r\n",
                e->IsVisible() ? 1 : 0, e->IsEffectivelyEnabled() ? 1 : 0, e->IsFocusable() ? 1 : 0,
                e->DebugFocused() ? 1 : 0, e->DebugHovered() ? 1 : 0, e->DebugPressed() ? 1 : 0);
            s += b;
            swprintf(b, 768, L"动画: 活跃=%d   进度=%.2f\r\n\r\n", e->HasActiveAnimation() ? 1 : 0, e->DebugAnimationProgress());
            s += b;
            swprintf(b, 768, L"脏标志: measure=%d selfArrange=%d subtree=%d children=%d cacheValid=%d\r\n\r\n",
                e->DebugMeasureDirty() ? 1 : 0, e->DebugSelfArrangeDirty() ? 1 : 0, e->DebugSubtreeDirty() ? 1 : 0,
                e->DebugChildrenDirty() ? 1 : 0, e->DebugCacheValid() ? 1 : 0);
            s += b;
            swprintf(b, 768, L"计数: measure=%llu arrange=%llu draw=%llu repaint=%llu\r\n",
                e->DebugMeasureCount(), e->DebugArrangeCount(), e->DebugDrawCount(), e->DebugRepaintCount());
            s += b;
            swprintf(b, 768, L"上帧耗时: measure=%.3fms arrange=%.3fms draw=%.3fms\r\n\r\n",
                e->DebugMeasureMs(), e->DebugArrangeMs(), e->DebugDrawMs());
            s += b;
        swprintf(b, 768, L"缓存: %s   %.1f KB\r\n可见子元素: %d\r\n\r\n",
            e->DebugCacheValid() ? L"有效" : L"无", e->DebugCacheBytes() / 1024.0, (int)e->GetChildren().size());
            s += b;
            std::vector<std::wstring> parts; int depth = 0;
            for (UIElement* p = e->GetParent(); p; p = p->GetParent()) {
                std::wstring tn = TypeNameOf(p); std::wstring nm = p->GetAccessibleName();
                parts.push_back(nm.empty() ? tn : (tn + L"\"" + nm + L"\""));
                if (++depth > 32) break;
            }
            std::wstring chain;
            for (auto it = parts.rbegin(); it != parts.rend(); ++it) { if (!chain.empty()) chain += L" > "; chain += *it; }
            swprintf(b, 768, L"深度: %d\r\n父链: %s\r\n", depth, chain.empty() ? L"(根)" : chain.c_str());
            s += b;
            swprintf(b, 768, L"\r\n地址: 0x%llX\r\n", (unsigned long long)(uintptr_t)e);
            s += b;
            return s;
        }
        inline UIElement* FindByAutomationId(UIElement* e, const std::wstring& id) {
            if (!e || id.empty()) return nullptr;
            if (e->GetAutomationIdOrAuto() == id) return e;   // 含自动编号 e123
            for (UIElement* c : e->GetChildren()) if (UIElement* f = FindByAutomationId(c, id)) return f;
            return nullptr;
        }
        inline UIElement* FindAcrossWindows(const std::wstring& id) {
            for (Window* w : AppCore::Instance().Windows()) if (w) if (UIElement* f = FindByAutomationId(w->GetRootLayout().get(), id)) return f;
            return nullptr;
        }
        inline bool DebugSetElementText(const std::wstring& id, const std::wstring& text) {
            UIElement* e = FindAcrossWindows(id); if (!e) return false; e->SetAccessibleValue(text); return true;
        }
        inline bool DebugInvokeElement(const std::wstring& id) {
            UIElement* e = FindAcrossWindows(id); if (!e) return false; e->AccessibilityInvoke(); return true;
        }
        inline bool DebugFocusElement(const std::wstring& id) {
            UIElement* e = FindAcrossWindows(id); if (!e) return false;
            if (Window* w = e->GetWindow()) w->FocusElement(e);
            return true;
        }
        inline bool DebugSetElementVisible(const std::wstring& id, bool vis) {
            UIElement* e = FindAcrossWindows(id); if (!e) return false; e->SetVisible(vis); return true;
        }
        inline bool DebugSetElementMargin(const std::wstring& id, float x, float y) {
            UIElement* e = FindAcrossWindows(id); if (!e) return false;
            e->SetMargin(Thickness(x, y, 0, 0)); return true;
        }
        inline bool DebugSetHighlight(const std::wstring& id) {
            UIElement* e = FindAcrossWindows(id); if (!e) return false;
            g_debugHighlight.store(e, std::memory_order_relaxed);
            e->RequestRepaint();   // 触发一帧把高亮框画出来
            return true;
        }
        inline void DebugClearHighlight() {
            g_debugHighlight.store(nullptr, std::memory_order_relaxed);
            for (Window* w : AppCore::Instance().Windows()) if (w && w->GetHwnd()) InvalidateRect(w->GetHwnd(), nullptr, FALSE);
        }
        inline LRESULT HandleDebugCopyData(HWND hwnd, WPARAM wParam, LPARAM lParam) {
            if (!DebugEnabled()) return 0;
            auto* cds = reinterpret_cast<COPYDATASTRUCT*>(lParam);
            if (!cds) return 0;
            HWND replyTo = (HWND)wParam;
            UINT cmd = (UINT)cds->dwData;
            std::wstring arg;
            if (cds->lpData && cds->cbData >= sizeof(wchar_t))
                arg.assign((const wchar_t*)cds->lpData, cds->cbData / sizeof(wchar_t));
            while (!arg.empty() && arg.back() == L'\0') arg.pop_back();

            std::wstring reply;
            switch (cmd) {
            case 1: reply = L"ZufyUI " ZufyUI_VERSION_STRING L"\n"; break;
            case 2:
                for (Window* w : AppCore::Instance().Windows()) if (w) {
                    wchar_t b[128];
                    swprintf(b, 128, L"hwnd=0x%llX dpi=%u\n", (unsigned long long)(uintptr_t)w->GetHwnd(), (unsigned)GetDpiForWindow(w->GetHwnd()));
                    reply += b;
                }
                break;
            case 3: for (Window* w : AppCore::Instance().Windows()) if (w) reply += DumpFrameStats(w); break;
            case 4: for (Window* w : AppCore::Instance().Windows()) if (w) reply += DumpWindowTree(w); break;
            case 5: for (Window* w : AppCore::Instance().Windows()) if (w) InvalidateRect(w->GetHwnd(), nullptr, FALSE); reply = L"repaint requested\n"; break;
            case 6: {
                size_t tab = arg.find(L'\t');
                if (tab == std::wstring::npos) { reply = L"ERR arg\n"; break; }
                reply = DebugSetElementText(arg.substr(0, tab), arg.substr(tab + 1)) ? L"OK\n" : L"ERR not found\n";
                break;
            }
            case 7: reply = DebugInvokeElement(arg) ? L"OK\n" : L"ERR not found\n"; break;
            case 8: reply = DebugFocusElement(arg) ? L"OK\n" : L"ERR not found\n"; break;
            case 9: reply = DumpElementInfo(FindAcrossWindows(arg)); break;   // 控件详情（arg = AutomationId）
            case 10: {   // GetElementAt("x,y") 屏幕坐标 → AutomationId（拾取用）
                int px = 0, py = 0; swscanf_s(arg.c_str(), L"%d,%d", &px, &py);
                POINT pt = { px, py }; ScreenToClient(hwnd, &pt);
                UINT dpi = GetDpiForWindow(hwnd); if (!dpi) dpi = 96;
                float dx = pt.x * 96.0f / dpi, dy = pt.y * 96.0f / dpi;
                UIElement* hit = nullptr;
                for (Window* w : AppCore::Instance().Windows()) if (w && w->GetHwnd() == hwnd) { hit = w->HitTestElementDIP(dx, dy); break; }
                reply = hit ? hit->GetAutomationIdOrAuto() : L"";
                break;
            }
            case 11: reply = DebugSetHighlight(arg) ? L"OK\n" : L"ERR not found\n"; break;
            case 12: DebugClearHighlight(); reply = L"OK\n"; break;
            case 13: reply = DumpErrors(); break;                              // 最近错误
            case 14: ClearErrors(); reply = L"OK\n"; break;                   // 清空错误
            case 15: reply = DumpTopN(1, arg == L"all" ? 0 : 20); break;      // 重绘（all=全部）
            case 16: reply = DumpTopN(2, arg == L"all" ? 0 : 20); break;      // 布局
            case 17: reply = DumpTopN(3, arg == L"all" ? 0 : 20); break;      // 缓存
            case 18: reply = DumpTopN(4, arg == L"all" ? 0 : 20); break;      // 绘制
            case 19: ResetDebugCounters(); reply = L"OK\n"; break;            // 重置调试计数
            case 22: {   // SetHighlightColor("RRGGBB") —— 高亮框颜色（拾取/高亮共用）
                unsigned int c = (unsigned int)wcstoul(arg.c_str(), nullptr, 16);
                g_highlightColorArgb.store(0xFF000000u | (c & 0xFFFFFFu), std::memory_order_relaxed);
                if (UIElement* hl = g_debugHighlight.load()) hl->RequestRepaint();
                reply = L"OK\n";
                break;
            }
            case 20: {   // SetVisible("id\t0/1")
                size_t p = arg.find(L'\t');
                if (p == std::wstring::npos) { reply = L"ERR\n"; break; }
                reply = DebugSetElementVisible(arg.substr(0, p), arg.substr(p + 1) == L"1") ? L"OK\n" : L"ERR not found\n";
                break;
            }
            case 21: {   // SetMargin("id\tx\ty") —— 位置（边距）
                size_t p = arg.find(L'\t'); if (p == std::wstring::npos) { reply = L"ERR\n"; break; }
                std::wstring id = arg.substr(0, p), rest = arg.substr(p + 1);
                size_t q = rest.find(L'\t'); if (q == std::wstring::npos) { reply = L"ERR\n"; break; }
                double x = wcstod(rest.c_str(), nullptr), y = wcstod(rest.c_str() + q + 1, nullptr);
                reply = DebugSetElementMargin(id, (float)x, (float)y) ? L"OK\n" : L"ERR not found\n";
                break;
            }
            case 23: reply = ThemeManager::Dump(); break;   // GetTheme：主题名 + 各 Role 的 AARRGGBB
            case 24: case 25: case 26: case 27: case 28: case 29: {
                // vNext inspection is strictly scoped to the Window that received
                // the request. It never enumerates or mutates sibling windows.
                const Window* target = nullptr;
                for (Window* w : AppCore::Instance().Windows())
                    if (w && w->GetHwnd() == hwnd) { target = w; break; }
                reply = target ? target->QueryInspection((int)cmd, arg)
                               : L"ERR window_not_found\n";
                break;
            }
            default: reply = L"ERR unknown cmd\n"; break;
            }

            if (replyTo) {
                COPYDATASTRUCT out = {};
                out.dwData = 0x5A554631;   // 'ZUF1'
                out.cbData = (DWORD)((reply.size() + 1) * sizeof(wchar_t));
                out.lpData = (PVOID)reply.c_str();
                DWORD_PTR replyResult = 0;
                // A diagnostic reply must never pin the target UI thread if the
                // inspector stops pumping messages while it is being torn down.
                SendMessageTimeoutW(replyTo, WM_COPYDATA, (WPARAM)hwnd, (LPARAM)&out,
                    SMTO_ABORTIFHUNG, 250, &replyResult);
            }
            (void)hwnd;
            return 0;
        }
    } // namespace detail

    inline std::wstring Window::QueryInspection(int command, const std::wstring& arg) const {
        std::wstring out = L"OK\n";
        auto clean = [](std::wstring s, bool recordField) {
            for (wchar_t& ch : s) {
                if (ch == L'\r' || ch == L'\n' || ch == L'\t' || (recordField && ch == L'|')) ch = L' ';
            }
            if (s.size() > 120) { s.resize(117); s += L"..."; }
            return s;
        };
        auto keyText = [](const auto& key) -> std::wstring {
            using K = std::decay_t<decltype(key)>;
            if constexpr (std::is_same_v<K, const char*> || std::is_same_v<K, char*>) {
                std::wstring w;
                for (const char* p = key; p && *p; ++p) w.push_back((wchar_t)(unsigned char)*p);
                return w;
            }
            else return std::wstring(key);
        };
        auto add = [&](const auto& key, const std::wstring& value) {
            out += keyText(key); out += L'='; out += clean(value, false); out += L'\n';
        };
        auto addU = [&](const auto& key, unsigned long long value) {
            add(key, std::to_wstring(value));
        };
        auto addI = [&](const auto& key, long long value) {
            add(key, std::to_wstring(value));
        };
        auto addD = [&](const auto& key, double value, int precision = 3) {
            wchar_t b[64]{};
            if (precision == 4) swprintf(b, 64, L"%.4f", value);
            else swprintf(b, 64, L"%.3f", value);
            add(key, b);
        };
        auto addB = [&](const auto& key, bool value) { add(key, value ? L"1" : L"0"); };
        auto d2Text = [](const D2D1_RECT_F& r) {
            wchar_t b[128]{};
            swprintf(b, 128, L"%.2f,%.2f,%.2f,%.2f", r.left, r.top, r.right, r.bottom);
            return std::wstring(b);
        };
        auto pxText = [](const RECT& r) {
            return std::to_wstring(r.left) + L"," + std::to_wstring(r.top) + L"," +
                std::to_wstring(r.right) + L"," + std::to_wstring(r.bottom);
        };
        auto addD2List = [&](const std::wstring& prefix, const std::vector<D2D1_RECT_F>& rects) {
            addU((prefix + L".count").c_str(), rects.size());
            for (size_t i = 0; i < rects.size(); ++i)
                add(prefix + L"." + std::to_wstring(i), d2Text(rects[i]));
        };
        auto addPxList = [&](const std::wstring& prefix, const std::vector<RECT>& rects) {
            addU((prefix + L".count").c_str(), rects.size());
            uint64_t area = 0;
            for (size_t i = 0; i < rects.size(); ++i) {
                area += detail::PhysicalDirtyRectArea(rects[i]);
                add(prefix + L"." + std::to_wstring(i), pxText(rects[i]));
            }
            addU((prefix + L".areaPx").c_str(), area);
        };
        auto elemText = [&](const UIElement* e) {
            if (!e) return std::wstring(L"none");
            return std::wstring(L"#") + std::to_wstring(e->GetElementId()) + L":" +
                clean(detail::TypeNameOf(const_cast<UIElement*>(e)), true) + L":" +
                clean(e->GetAccessibleName(), true);
        };
        auto backdropName = [](Backdrop b) {
            return b == Backdrop::Acrylic ? L"Acrylic" : (b == Backdrop::Mica ? L"Mica" : L"None");
        };
        const PresentDamagePolicy policy = GetPresentDamagePolicy();
        const wchar_t* modeName = policy.mode == PresentDamageMode::PartialWhenSafe ? L"PartialWhenSafe" :
            (policy.mode == PresentDamageMode::SkipUnchanged ? L"SkipUnchanged" :
             (policy.mode == PresentDamageMode::TrackOnly ? L"TrackOnly" : L"FullFrame"));
        auto appendWindowIdentity = [&]() {
            add("schema", L"zufyui-inspection/1");
            addU("command", (unsigned)command);
            addU("window.id", (unsigned long long)(unsigned)id_);
            addU("window.hwnd", (unsigned long long)(uintptr_t)hwnd_);
            addU("window.pid", (unsigned long long)GetCurrentProcessId());
            addU("window.dpi", (unsigned long long)dpi_);
            addD("window.scale", (double)dpi_ / 96.0);
            add("window.backdrop", backdropName(backdrop_));
            add("window.theme", GetTheme().name);
            addB("window.theme.usesApp", IsUsingAppTheme());
        };
        auto appendFrame = [&]() {
            const detail::FrameStats& s = debugStats_;
            addU("frame.number", s.frame);
            addD("frame.clockIntervalMs", s.frameIntervalMs);
            addD("frame.animationDeltaMs", s.deltaTimeMs);
            addD("frame.advanceMs", s.advanceMs);
            addD("frame.cacheMs", s.cacheMs);
            addD("frame.composeMs", s.composeMs);
            addD("frame.presentWaitMs", s.presentMs);
            addD("frame.uiCommitMs", s.renderMs);
            addD("frame.wallMs", s.frameMs);
            addI("frame.elements", s.elementCount);
            addI("frame.visibleElements", s.visibleCount);
            addI("frame.pendingRepaintHints", s.pendingRepaint);
            addI("frame.activeAnimations", s.activeAnims);
        };
        auto appendPresent = [&]() {
            const PresentDamageStats& s = presentDamageStats_;
            add("present.policy.mode", modeName);
            add("present.policy.source", presentDamagePolicyOverride_.has_value() ? L"window" : L"default");
            addU("present.policy.maxDirtyRects", policy.maxDirtyRects);
            addD("present.policy.fullAreaRatio", policy.fullRepaintAreaRatio, 2);
            addB("present.policy.allowAcrylicPartial", policy.allowAcrylicContentPartial);
            addU("present.framesScheduled", s.framesScheduled);
            addU("present.framesSkippedNoDamage", s.framesSkippedNoDamage);
            addU("present.framesFull", s.framesFull);
            addU("present.framesPartialAccepted", s.framesPartialAccepted);
            addU("present.fullFallbacks", s.fullFallbacks);
            addU("present.dirtyRectsPredicted", s.dirtyRectsPredicted);
            addU("present.dirtyRectsSubmitted", s.dirtyRectsSubmitted);
            addU("present.pixelsComposed", s.pixelsComposed);
            addU("present.pixelsDeclaredDirty", s.pixelsDeclaredDirty);
            addU("present.presentRetries", s.presentRetries);
            addU("present.fallbackLayout", s.fallbackLayout);
            addU("present.fallbackTheme", s.fallbackTheme);
            addU("present.fallbackAnimation", s.fallbackAnimation);
            addU("present.fallbackFullRequest", s.fallbackFullRequest);
            addU("present.fallbackRetry", s.fallbackRetry);
            addU("present.fallbackFocus", s.fallbackFocus);
            addU("present.fallbackMode", s.fallbackMode);
            addU("present.fallbackAreaRatio", s.fallbackAreaRatio);
            addU("present.fallbackCustomRender", s.fallbackCustomRender);
            addU("present.fallbackNoDamage", s.fallbackNoDamage);
            addU("present.fallbackOverlay", s.fallbackOverlay);
        };

        if (command == 24) {
            appendWindowIdentity();
            wchar_t title[256]{}, cls[128]{};
            if (hwnd_) { GetWindowTextW(hwnd_, title, 256); GetClassNameW(hwnd_, cls, 128); }
            add("window.title", title); add("window.class", cls);
            size_t windowCount = 0;
            for (Window* w : detail::AppCore::Instance().Windows()) if (w) ++windowCount;
            addU("process.windowCount", windowCount);
            addU("process.debugEnabled", detail::DebugEnabled() ? 1 : 0);
            appendFrame(); appendPresent();
            const RenderCacheStats cs = GetRenderCacheStats();
            addU("cache.bytes", cs.bytes); addU("cache.entries", cs.entries);
            addU("cache.visibleBytes", cs.visibleBytes); addU("cache.offscreenBytes", cs.offscreenBytes);
            addU("styleCache.entries", GetStyleCacheSize()); addU("styleCache.capacity", GetStyleCacheCapacity());
            add("interaction.focus", elemText(focusedElement_));
            addB("interaction.focusRing", showFocusRing_ && focusedElement_ != nullptr);
            add("interaction.tooltip", elemText(tooltipTarget_));
            addD("interaction.tooltipProgress", tooltipProgress_, 3);
            addU("overlay.subscribers", UIZSignals::DrawOverlay.size());
            addB("trace.valid", lastFrameInspection_.valid);
            return out;
        }

        if (command == 25) {
            appendWindowIdentity(); appendFrame(); appendPresent();
            const detail::LastFrameInspection& t = lastFrameInspection_;
            addB("trace.valid", t.valid);
            if (!t.valid) { add("trace.state", L"no_debug_frame_recorded"); return out; }
            static const wchar_t* outcomes[] = { L"none", L"skippedNoDamage", L"partialAccepted", L"fullAccepted", L"retryPending", L"failed" };
            const int outcome = (t.outcome >= 1 && t.outcome <= 5) ? t.outcome : 0;
            add("trace.outcome", outcomes[outcome]);
            addU("trace.renderSerial", t.renderSerial);
            addU("trace.advanceFrame", t.advanceFrame);
            { wchar_t b[32]{}; swprintf(b, 32, L"0x%08X", (unsigned long)t.presentHr); add("trace.hresult", b); }
            addU("trace.policy.source", (unsigned)t.policySource);
            addU("trace.policy.maxDirtyRects", t.policyMaxDirtyRects);
            addD("trace.policy.fullAreaRatio", t.policyFullAreaRatio, 2);
            addB("trace.policy.allowAcrylicPartial", t.policyAcrylicPartial);
            addB("trace.baseline", t.hasBaseline);
            addB("trace.usedPartial", t.usedPartial);
            addB("trace.presented", t.presented);
            addB("trace.skippedNoDamage", t.skippedNoDamage);
            addB("trace.fullRequired", t.fullRequired);
            addB("trace.fullRedrawRequested", t.fullRedrawRequested);
            addB("trace.themeChanged", t.themeChanged);
            addB("trace.customRenderContent", t.customRenderContent);
            addB("trace.overlayRequiresFull", t.overlayRequiresFull);
            addU("trace.clientPixels", t.clientPixels);
            addU("trace.predictedDamagePixels", t.predictedDamagePixels);
            addD("trace.predictedAreaRatio", t.clientPixels ? (double)t.predictedDamagePixels / (double)t.clientPixels : 0.0, 4);
            addD2List(L"damage.trackedDiffDip", t.trackedDiffDip);
            addD2List(L"damage.externalDip", t.externalDip);
            addD2List(L"damage.hintOrPendingDip", t.hintOrPendingDip);
            addD2List(L"damage.focusCurrentDip", t.focusCurrentDip);
            addD2List(L"damage.tooltipCurrentDip", t.tooltipCurrentDip);
            addD2List(L"damage.overlayCurrentDip", t.overlayCurrentDip);
            addD2List(L"damage.overlayPreviousDip", t.overlayPreviousDip);
            addD2List(L"damage.seedsDip", t.damageSeedsDip);
            addPxList(L"damage.rawPhysical", t.rawPhysicalRects);
            addPxList(L"damage.plannedPhysical", t.plannedPhysicalRects);
            addPxList(L"damage.composePhysical", t.composePhysicalRects);
            addU("damage.statsBefore.dirtyRectsPredicted", t.beforeDirtyRectsPredicted);
            addU("damage.statsBefore.pixelsComposed", t.beforePixelsComposed);
            addB("damage.statsBefore.debugOverlay", detail::g_debugHighlight.load(std::memory_order_relaxed) != nullptr);

            std::unordered_map<uint64_t, std::pair<std::wstring, std::wstring>> meta;
            std::function<void(UIElement*)> collect = [&](UIElement* e) {
                if (!e) return;
                meta.emplace(e->GetElementId(), std::make_pair(
                    clean(detail::TypeNameOf(e), true), clean(e->GetAccessibleName(), true)));
                for (UIElement* c : e->GetChildren()) collect(c);
            };
            collect(rootElement_.get()); collect(customTitleBar_.get()); collect(menuBar_.get()); collect(statusBar_.get());
            addU("paint.ops", previousPaintOps_.size());
            const size_t limit = 512;
            const size_t count = min(limit, previousPaintOps_.size());
            for (size_t i = 0; i < count; ++i) {
                const PaintOpMeta& op = previousPaintOps_[i];
                auto mi = meta.find(op.elementId);
                std::wstring line = std::to_wstring(i) + L"|" + std::to_wstring(op.elementId) + L"|" +
                    std::to_wstring(op.generation) + L"|" + std::to_wstring(op.revision) + L"|" +
                    (op.hasClip ? L"1|" : L"0|") + d2Text(op.localBounds) + L"|" + d2Text(op.worldBounds) + L"|" + d2Text(op.effectiveClip) + L"|";
                if (mi != meta.end()) line += mi->second.first + L"|" + mi->second.second;
                add(L"paint.op." + std::to_wstring(i), line);
            }
            addB("paint.ops.truncated", previousPaintOps_.size() > count);
            return out;
        }

        if (command == 26) {
            appendWindowIdentity();
            const RenderCachePolicy cp = GetRenderCachePolicy();
            const RenderCacheStats cs = GetRenderCacheStats();
            addB("cache.policy.enabled", cp.enabled);
            addU("cache.policy.byteBudget", cp.byteBudget);
            addU("cache.policy.offscreenGraceMs", cp.offscreenGraceMs);
            addB("cache.policy.overridden", IsRenderCachePolicyOverridden());
            addU("cache.bytes", cs.bytes); addU("cache.visibleBytes", cs.visibleBytes); addU("cache.offscreenBytes", cs.offscreenBytes);
            addU("cache.peakBytes", cs.peakBytes); addU("cache.evictedBytes", cs.evictedBytes);
            addU("cache.entries", cs.entries); addU("cache.visibleEntries", cs.visibleEntries); addU("cache.offscreenEntries", cs.offscreenEntries);
            addU("cache.evictionPasses", cs.evictions); addU("cache.bypasses", cs.bypasses);
            addU("styleCache.entries", GetStyleCacheSize()); addU("styleCache.capacity", GetStyleCacheCapacity());
            const BackdropCacheStats bs = GetBackdropCacheStats();
            addU("backdrop.mica.builds", bs.micaBuilds); addU("backdrop.mica.reuses", bs.micaReuses); addU("backdrop.mica.invalidations", bs.micaInvalidations);
            addU("cache.frameSerial", renderFrameSerial_);
            size_t eligible = 0, allocated = 0, valid = 0, shown = 0;
            std::function<void(UIElement*)> visit = [&](UIElement* e) {
                if (!e) return;
                if (e->UseCache()) ++eligible;
                if (e->cacheBitmap_) {
                    ++allocated; if (e->cacheValid_) ++valid;
                    if (shown < 512) {
                        const D2D1_SIZE_U px = e->cacheBitmap_->GetPixelSize();
                        const uint64_t bytes = (uint64_t)px.width * (uint64_t)px.height * 4ull;
                        const bool visible = e->cacheLastVisibleFrame_ == renderFrameSerial_;
                        std::wstring line = std::to_wstring(e->GetElementId()) + L"|" + std::to_wstring(bytes) + L"|" +
                            (e->cacheValid_ ? L"1|" : L"0|") + (visible ? L"visible|" : L"offscreen|") +
                            std::to_wstring(px.width) + L"x" + std::to_wstring(px.height) + L"|" + std::to_wstring(e->cacheLastVisibleFrame_) + L"|" +
                            clean(detail::TypeNameOf(e), true) + L"|" + clean(e->GetAccessibleName(), true);
                        add(L"cache.element." + std::to_wstring(shown), line);
                    }
                    ++shown;
                }
                for (UIElement* c : e->GetChildren()) visit(c);
            };
            visit(rootElement_.get()); visit(customTitleBar_.get()); visit(menuBar_.get()); visit(statusBar_.get());
            addU("cache.elements.eligible", eligible); addU("cache.elements.allocated", allocated);
            addU("cache.elements.valid", valid); addU("cache.elements.listed", min(shown, (size_t)512));
            addB("cache.elements.truncated", shown > 512);
            return out;
        }

        if (command == 27) {
            appendWindowIdentity();
            const Theme& et = GetTheme();
            const Theme& at = ThemeManager::AppTheme();
            add("theme.effective.name", et.name);
            addB("theme.effective.dark", et.isDark);
            addD("theme.effective.cornerRadius", et.cornerRadius, 2);
            addD("theme.effective.surfaceOpacity", et.surfaceOpacity, 2);
            add("theme.app.name", at.name);
            addB("theme.app.dark", at.isDark);
            addB("theme.effective.matchesApp", IsUsingAppTheme());
            add("theme.tooltip.source", L"ThemeManager::AppTheme");
            add("theme.tooltip.name", at.name);
            addB("theme.followSystem", ThemeManager::IsFollowingSystem());
            addB("theme.forcedSystem", ThemeManager::IsForceEnabled());
            static const wchar_t* names[] = { L"Text",L"TextSecondary",L"TextDisabled",L"TextOnAccent",L"Surface",L"SurfaceAlt",L"SurfaceRaised",L"Backdrop",L"Overlay",L"Control",L"ControlHover",L"ControlPressed",L"ControlDisabled",L"Accent",L"AccentHover",L"AccentPressed",L"Border",L"Divider",L"FocusRing",L"Selection",L"ScrollTrack",L"ScrollThumb",L"ScrollThumbHover",L"Danger",L"Warning",L"Success",L"Info",L"Shadow" };
            auto hex = [](Color c) {
                auto q = [](float v) { int x = (int)(v * 255.0f + 0.5f); return (unsigned)(x < 0 ? 0 : (x > 255 ? 255 : x)); };
                wchar_t b[16]{}; swprintf(b, 16, L"%08X", (q(c.a) << 24) | (q(c.r) << 16) | (q(c.g) << 8) | q(c.b));
                return std::wstring(b);
            };
            for (int i = 0; i < (int)ThemeRole::Count && i < (int)(sizeof(names) / sizeof(names[0])); ++i)
                add(std::wstring(L"theme.effective.role.") + names[i], hex(et.Get((ThemeRole)i)));
            for (int i = 0; i < (int)ThemeRole::Count && i < (int)(sizeof(names) / sizeof(names[0])); ++i)
                add(std::wstring(L"theme.app.role.") + names[i], hex(at.Get((ThemeRole)i)));
            return out;
        }

        if (command == 28) {
            appendWindowIdentity();
            const detail::LastFrameInspection& t = lastFrameInspection_;
            addB("interaction.traceValid", t.valid);
            add("focus.element", elemText(focusedElement_));
            addB("focus.ringVisible", showFocusRing_ && focusedElement_ != nullptr);
            addB("focus.dirty", focusDirty_);
            addB("focus.focusable", focusedElement_ && focusedElement_->IsFocusable());
            addB("focus.textInput", focusedElement_ && focusedElement_->IsTextInput());
            addB("focus.damageValid", lastFocusDamageValid_);
            add("focus.damageDip", lastFocusDamageValid_ ? d2Text(lastFocusDamageDip_) : L"none");
            add("interaction.hovered", elemText(currentHovered_));
            add("interaction.pressed", elemText(pressedElement_));
            add("interaction.capture", elemText(mouseCaptureElement_));
            add("tooltip.target", elemText(tooltipTarget_));
            addD("tooltip.progress", tooltipProgress_, 3);
            addB("tooltip.repaintPending", tooltipRepaintPending_);
            add("tooltip.anchorDip", tooltipTarget_ ? (std::to_wstring(tooltipAnchorPt_.x) + L"," + std::to_wstring(tooltipAnchorPt_.y)) : L"none");
            addB("tooltip.damageValid", lastTooltipDamageValid_);
            add("tooltip.damageDip", lastTooltipDamageValid_ ? d2Text(lastTooltipDamageDip_) : L"none");
            add("tooltip.themeSource", L"ThemeManager::AppTheme");
            addU("overlay.subscribersNow", UIZSignals::DrawOverlay.size());
            addB("overlay.lastValid", t.valid);
            if (t.valid) {
                addB("overlay.hasSubscribers", t.overlayHasSubscribers);
                addB("overlay.hasDamage", t.overlayHasDamage);
                addB("overlay.requiresFull", t.overlayRequiresFull);
                addB("overlay.previousRequiresFull", t.previousOverlayRequiresFull);
                addD2List(L"overlay.currentDip", t.overlayCurrentDip);
                addD2List(L"overlay.previousDip", t.overlayPreviousDip);
            }
            add("overlay.attribution", L"aggregate-only");
            return out;
        }

        if (command == 29) {
            add("schema", L"zufyui-inspection/1"); addU("command", 29);
            size_t i = 0;
            for (Window* w : detail::AppCore::Instance().Windows()) {
                if (!w) continue;
                const HWND h = w->GetHwnd();
                DWORD cloaked = 0;
                if (h && FAILED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked)))) cloaked = 0;
                wchar_t title[256]{}, cls[128]{};
                if (h) { GetWindowTextW(h, title, 256); GetClassNameW(h, cls, 128); }
                std::wstring line = std::to_wstring(w->GetId()) + L"|" + std::to_wstring((unsigned long long)(uintptr_t)h) + L"|" +
                    (w->GetOwner() ? std::to_wstring(w->GetOwner()->GetId()) : std::wstring(L"0")) + L"|" +
                    (h && IsWindowVisible(h) ? L"1|" : L"0|") + (h && IsIconic(h) ? L"1|" : L"0|") + (cloaked ? L"1|" : L"0|") +
                    std::to_wstring(h ? GetDpiForWindow(h) : 0) + L"|" + clean(w->GetTheme().name, true) + L"|" + clean(title, true) + L"|" + clean(cls, true);
                add(L"window.entry." + std::to_wstring(i++), line);
            }
            addU("window.count", i);
            return out;
        }

        (void)arg;
        return L"ERR unknown_inspection_command\n";
    }

} // namespace ZufyUI
