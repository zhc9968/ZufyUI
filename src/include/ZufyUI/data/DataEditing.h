#pragma once
#include "ZufyUI/controls/FlyoutControls.h"

namespace ZufyUI {

    struct TreeNode;
    class DataEditController;

    enum class DataEditKind {
        Text,
        Number,
        Choice,
        Boolean,
        Custom
    };

    enum class DataEditTriggers : unsigned {
        None = 0,
        DoubleClick = 1u << 0,
        F2 = 1u << 1,
        Enter = 1u << 2,
        Default = (1u << 0) | (1u << 1)
    };

    enum class DataEditLanguage {
        English,
        Chinese
    };

    inline constexpr DataEditTriggers operator|(DataEditTriggers a, DataEditTriggers b) {
        return static_cast<DataEditTriggers>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
    }
    inline constexpr DataEditTriggers operator&(DataEditTriggers a, DataEditTriggers b) {
        return static_cast<DataEditTriggers>(static_cast<unsigned>(a) & static_cast<unsigned>(b));
    }
    inline constexpr bool HasDataEditTrigger(DataEditTriggers mask, DataEditTriggers trigger) {
        return static_cast<unsigned>(mask & trigger) != 0;
    }

    struct DataEditRequest {
        enum class Kind { ListItem, TableCell, TreeNode };
        Kind kind = Kind::ListItem;
        int row = -1;
        int column = 0;
        std::shared_ptr<TreeNode> node;
        std::wstring text;
        std::wstring columnTitle;
        Rect bounds;
        UIElement* view = nullptr;
    };

    struct DataEditResult {
        bool accepted = true;
        std::wstring message;
        DataEditResult() = default;
        DataEditResult(bool ok, std::wstring msg = {})
            : accepted(ok), message(std::move(msg)) {}
        static DataEditResult Accept() { return DataEditResult(true); }
        static DataEditResult Reject(std::wstring msg) {
            return DataEditResult(false, std::move(msg));
        }
    };

    struct DataEditActions {
        std::function<void()> commit;
        std::function<void()> cancel;
        std::function<void(const std::wstring&)> setError;
    };

    struct DataEditorSession {
        std::shared_ptr<UIElement> content;
        std::shared_ptr<UIElement> focusTarget;
        std::function<std::wstring()> readValue;
        std::function<void(const std::wstring&)> setError;
        std::function<void()> activate;
        bool allowEmptyRead = false;
    };

    using DataEditorFactory = std::function<DataEditorSession(
        const DataEditRequest&, const DataEditActions&)>;
    using DataEditValidator = std::function<DataEditResult(
        const DataEditRequest&, const std::wstring&)>;
    using DataEditCommitter = std::function<DataEditResult(
        const DataEditRequest&, const std::wstring&)>;
    using DataEditFlyoutFactory = std::function<void(Flyout&)>;

    struct DataEditorSpec {
        DataEditKind kind = DataEditKind::Text;
        std::vector<std::wstring> choices;
        double minimum = -1e12;
        double maximum = 1e12;
        int decimals = 4;
        DataEditorFactory factory;

        static DataEditorSpec Custom(DataEditorFactory fn) {
            DataEditorSpec spec;
            spec.kind = DataEditKind::Custom;
            spec.factory = std::move(fn);
            return spec;
        }
    };

    namespace detail {
        inline DataEditLanguage& DataEditLanguageSlot() {
            static DataEditLanguage language = DataEditLanguage::English;
            return language;
        }

        inline const wchar_t* DataEditText(const wchar_t* english,
                                           const wchar_t* chinese) {
            return DataEditLanguageSlot() == DataEditLanguage::Chinese
                ? chinese : english;
        }

        inline UIElement* FindFirstFocusable(UIElement* root) {
            if (!root || !root->IsVisible() || !root->IsEffectivelyEnabled()) return nullptr;
            root->RefreshChildren();
            for (UIElement* child : root->GetChildren()) {
                if (UIElement* found = FindFirstFocusable(child)) return found;
            }
            return root->IsFocusable() ? root : nullptr;
        }

        inline DataEditorSession MakeBuiltInDataEditor(
            const DataEditRequest& request,
            const DataEditorSpec& spec,
            const DataEditActions& actions) {
            auto root = std::make_shared<ColumnBox>();
            root->SetWidth(280.0f);
            root->SetSpacing(8.0f);

            auto title = std::make_shared<Label>(
                request.columnTitle.empty()
                    ? std::wstring(detail::DataEditText(L"Edit value", L"编辑值"))
                    : request.columnTitle);
            title->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            title->SetTextOverflow(Label::TextOverflow::Ellipsis);
            root->AddChild(title);

            auto error = std::make_shared<Label>();
            error->SetWidth(280.0f);
            error->SetTextColor(Color::FromArgb(255, 196, 43, 43));
            error->SetTextOverflow(Label::TextOverflow::Wrap);
            error->SetVisible(false);

            DataEditorSession session;
            std::shared_ptr<UIElement> control;
            if (spec.kind == DataEditKind::Number) {
                auto box = std::make_shared<NumberBox>();
                box->SetWidth(280.0f);
                box->SetRange(spec.minimum, spec.maximum);
                box->SetDecimals(spec.decimals);
                box->SetValue(wcstod(request.text.c_str(), nullptr));
                control = box;
                session.readValue = [box] { return std::to_wstring(box->GetValue()); };
                session.setError = [box](const std::wstring& msg) {
                    box->SetError(!msg.empty());
                };
            }
            else if (spec.kind == DataEditKind::Choice) {
                auto box = std::make_shared<ComboBox>();
                box->SetWidth(280.0f);
                box->SetItems(spec.choices);
                auto it = std::find(spec.choices.begin(), spec.choices.end(), request.text);
                if (it != spec.choices.end())
                    box->SetSelectedIndex(static_cast<int>(it - spec.choices.begin()));
                control = box;
                session.readValue = [box] { return box->GetSelectedText(); };
            }
            else if (spec.kind == DataEditKind::Boolean) {
                auto row = std::make_shared<RowBox>();
                row->SetWidth(280.0f);
                row->SetSpacing(8.0f);
                auto box = std::make_shared<CheckBox>(
                    request.text == L"true" || request.text == L"1" || request.text == L"Yes");
                box->SetWidth(CheckBox::DefaultSize);
                box->SetHeight(CheckBox::DefaultSize);
                row->AddChild(box);
                row->AddChild(std::make_shared<Label>(
                    detail::DataEditText(L"Enabled", L"启用")));
                control = row;
                session.focusTarget = box;
                session.readValue = [box] { return std::wstring(box->IsChecked() ? L"true" : L"false"); };
            }
            else {
                auto box = std::make_shared<TextBox>();
                box->SetWidth(280.0f);
                box->SetText(request.text);
                control = box;
                session.focusTarget = box;
                session.readValue = [box] { return box->GetText(); };
                session.setError = [box](const std::wstring& msg) {
                    box->SetError(!msg.empty());
                };
                session.activate = [box] {
                    box->SetSelection(0, static_cast<int>(box->GetText().size()));
                };
            }
            root->AddChild(control);
            root->AddChild(error);

            auto buttons = std::make_shared<RowBox>();
            buttons->SetWidth(280.0f);
            buttons->SetSpacing(8.0f);
            buttons->SetJustify(Justify::End);
            auto cancel = std::make_shared<Button>(
                detail::DataEditText(L"Cancel", L"取消"));
            auto apply = std::make_shared<Button>(
                detail::DataEditText(L"Apply", L"应用"));
            cancel->SetWidth(76.0f);
            apply->SetWidth(76.0f);
            buttons->AddChild(cancel);
            buttons->AddChild(apply);
            root->AddChild(buttons);

            std::weak_ptr<Label> weakError = error;
            std::shared_ptr<ColumnBox> rootRef = root;
            session.content = root;
            if (!session.focusTarget) session.focusTarget = control;
            auto baseSetError = session.setError;
            session.setError = [weakError, rootRef, baseSetError](const std::wstring& msg) {
                if (auto label = weakError.lock()) {
                    const bool show = !msg.empty();
                    label->SetText(msg);
                    if (label->IsVisible() != show) {
                        label->SetVisible(show);
                        rootRef->InvalidateLayout();
                    }
                }
                if (baseSetError) baseSetError(msg);
            };
            cancel->Clicked.connect([actions] { if (actions.cancel) actions.cancel(); });
            apply->Clicked.connect([actions] { if (actions.commit) actions.commit(); });
            return session;
        }
    }

    class DataEditAnchor final : public UIElement {
    public:
        DataEditAnchor() {
            SetUseCache(false);
            SetHitTestVisible(false);
            SetTabStop(false);
        }
        Size MeasureOverride(const Size& availableSize) override {
            return Size(max(1.0f, availableSize.width), max(1.0f, availableSize.height));
        }
        void Draw(ID2D1RenderTarget*) override {}
        UIElement* HitTest(float, float) override { return nullptr; }
        std::optional<D2D1_RECT_F> GetClipRect() const override {
            return clip_ ? std::optional<D2D1_RECT_F>(clip_->ToD2D()) : std::nullopt;
        }
        void Place(const Rect& bounds, const Rect& clip) {
            const float w = max(1.0f, bounds.width);
            const float h = max(1.0f, bounds.height);
            if (GetWidth() != w) SetWidth(w);
            if (GetHeight() != h) SetHeight(h);
            Measure(Size(w, h));
            Arrange(bounds);
            clip_ = clip;
        }
    private:
        std::optional<Rect> clip_;
    };

    class DataEditController : public std::enable_shared_from_this<DataEditController> {
    public:
        using Lang = DataEditLanguage;
        static void SetLanguage(Lang language) {
            detail::DataEditLanguageSlot() = language;
        }
        static Lang GetLanguage() {
            return detail::DataEditLanguageSlot();
        }

        std::function<void(const DataEditRequest&)> onStarted;
        std::function<void(const DataEditRequest&, const std::wstring&)> onCommitted;
        std::function<void(const DataEditRequest&)> onCanceled;
        std::function<void(const DataEditRequest&, const std::wstring&)> onValidationFailed;

        void SetValidator(DataEditValidator validator) { validator_ = std::move(validator); }
        void SetCommitter(DataEditCommitter committer) { committer_ = std::move(committer); }
        void SetFlyoutFactory(DataEditFlyoutFactory factory) { flyoutFactory_ = std::move(factory); }
        bool CanEdit() const { return committer_ != nullptr; }
        bool IsEditing() const { return active_; }
        bool IsFinishing() const { return finishing_; }
        UIElement* Anchor() const { return active_ && anchor_ ? anchor_.get() : nullptr; }
        const DataEditRequest& Request() const { return request_; }
        const std::wstring& Error() const { return error_; }

        bool Begin(UIElement* host, DataEditRequest request, const DataEditorSpec& spec) {
            if (!host || !committer_) return false;
            if (active_ && !Commit(true)) return false;

            const uint64_t generation = ++generation_;
            DataEditActions actions;
            std::weak_ptr<DataEditController> weak = weak_from_this();
            actions.commit = [weak, generation] {
                if (auto self = weak.lock()) self->CommitGeneration(generation);
            };
            actions.cancel = [weak, generation] {
                if (auto self = weak.lock()) self->CancelGeneration(generation);
            };
            actions.setError = [weak, generation](const std::wstring& message) {
                if (auto self = weak.lock())
                    if (self->active_ && self->generation_ == generation) self->ApplyError(message);
            };

            DataEditorSession created;
            try {
                if (spec.factory) created = spec.factory(request, actions);
                else if (spec.kind == DataEditKind::Custom) return false;
                else created = detail::MakeBuiltInDataEditor(request, spec, actions);
            }
            catch (...) {
                detail::RecordError(L"DataEdit", L"editor content factory threw");
                return false;
            }
            if (!created.content || created.content->GetParent() || created.content->GetWindow())
                return false;
            if (!created.readValue && !created.allowEmptyRead) return false;

            host_ = host;
            request_ = std::move(request);
            request_.view = host;
            session_ = std::move(created);
            active_ = true;
            error_.clear();

            anchor_ = std::make_shared<DataEditAnchor>();
            anchor_->SetParent(host);
            host->MarkChildrenDirty();
            host->RefreshChildren();

            auto flyout = std::make_shared<Flyout>();
            flyout->SetTrigger(FlyoutTrigger::Manual);
            flyout->SetPlacement(FlyoutPlacement::Bottom);
            flyout->SetAlignment(FlyoutAlignment::Start);
            flyout->SetAnimationDuration(0);
            flyout->SetMinSize(180.0f, 40.0f);
            flyout->SetMaxSize(420.0f, 640.0f);
            if (flyoutFactory_) {
                try { flyoutFactory_(*flyout); } catch (...) {}
            }
            flyout->SetContent(session_->content);
            flyout_ = flyout;
            anchor_->SetFlyout(flyout);
            if (!flyout->Show()) {
                CloseSession();
                return false;
            }

            closedConnection_ = flyout->Closed.connect([weak, generation] {
                if (auto self = weak.lock()) {
                    if (self->active_ && self->generation_ == generation)
                        self->CancelGeneration(generation);
                }
            });
            UIElement* focus = session_->focusTarget ? session_->focusTarget.get() : nullptr;
            if (!focus) focus = detail::FindFirstFocusable(session_->content.get());
            if (Window* popup = session_->content->GetWindow()) {
                if (focus) popup->FocusElement(focus);
            }
            if (session_->activate) {
                try { session_->activate(); } catch (...) {}
            }
            if (onStarted) onStarted(request_);
            return true;
        }

        bool ArrangeAnchor(const Rect& bounds, const Rect& clip) {
            if (!active_ || !anchor_) return false;
            anchor_->Place(bounds, clip);
            return true;
        }

        bool Commit(bool restoreFocus = true) {
            return CommitGeneration(generation_, restoreFocus);
        }

        void Cancel(bool restoreFocus = true) {
            CancelGeneration(generation_, restoreFocus);
        }

        void Detach() {
            if (!active_ && !anchor_ && !flyout_) return;
            closedConnection_.disconnect();
            if (flyout_) flyout_->Hide();
            if (anchor_) {
                anchor_->SetFlyout(nullptr);
                anchor_->SetParent(nullptr);
            }
            session_.reset();
            flyout_.reset();
            anchor_.reset();
            active_ = false;
            finishing_ = false;
            error_.clear();
            ++generation_;
            host_ = nullptr;
        }

    private:
        bool CommitGeneration(uint64_t generation, bool = true) {
            if (!active_ || finishing_ || generation != generation_) return false;
            finishing_ = true;
            const DataEditRequest request = request_;
            std::wstring value;
            bool ok = true;
            try { value = session_->readValue ? session_->readValue() : std::wstring(); }
            catch (...) {
                ok = false;
                error_ = detail::DataEditText(
                    L"Editor could not read its value", L"编辑器无法读取当前值");
            }

            if (ok && value != request.text && validator_) {
                try {
                    const DataEditResult check = validator_(request, value);
                    if (!check.accepted) {
                        ok = false;
                        error_ = check.message.empty()
                            ? std::wstring(detail::DataEditText(
                                L"Input is invalid", L"输入无效"))
                            : check.message;
                    }
                }
                catch (...) {
                    ok = false;
                    error_ = detail::DataEditText(
                        L"Validation callback threw", L"校验回调抛出异常");
                }
            }
            if (ok && value != request.text && committer_) {
                try {
                    const DataEditResult result = committer_(request, value);
                    if (!result.accepted) {
                        ok = false;
                        error_ = result.message.empty()
                            ? std::wstring(detail::DataEditText(
                                L"Commit was rejected", L"提交被拒绝"))
                            : result.message;
                    }
                }
                catch (...) {
                    ok = false;
                    error_ = detail::DataEditText(
                        L"Commit callback threw", L"提交回调抛出异常");
                }
            }
            if (!ok) {
                finishing_ = false;
                ApplyError(error_);
                if (onValidationFailed) onValidationFailed(request, error_);
                return false;
            }
            CloseSession();
            if (onCommitted) onCommitted(request, value);
            return true;
        }

        void CancelGeneration(uint64_t generation, bool restoreFocus = true) {
            (void)restoreFocus;
            if (!active_ || finishing_ || generation != generation_) return;
            finishing_ = true;
            const DataEditRequest request = request_;
            CloseSession();
            if (onCanceled) onCanceled(request);
        }

        void ApplyError(const std::wstring& message) {
            if (!session_) return;
            if (session_->setError) {
                try { session_->setError(message); } catch (...) {}
            }
            if (session_->content) session_->content->SetToolTip(message);
        }

        void CloseSession() {
            closedConnection_.disconnect();
            auto flyout = std::move(flyout_);
            auto anchor = std::move(anchor_);
            UIElement* host = host_;
            const uint64_t oldGeneration = generation_;
            active_ = false;
            finishing_ = false;
            error_.clear();
            ++generation_;
            host_ = nullptr;
            if (flyout) {
                flyout->Hide();
                flyout->SetContent(nullptr);
            }
            if (anchor) {
                anchor->SetFlyout(nullptr);
                anchor->SetParent(nullptr);
            }
            session_.reset();
            if (host) {
                host->MarkChildrenDirty();
                host->RefreshChildren();
                host->RequestRepaint();
            }
            (void)oldGeneration;
        }

        DataEditValidator validator_;
        DataEditCommitter committer_;
        DataEditFlyoutFactory flyoutFactory_;
        std::optional<DataEditorSession> session_;
        std::shared_ptr<DataEditAnchor> anchor_;
        std::shared_ptr<Flyout> flyout_;
        Connection closedConnection_;
        UIElement* host_ = nullptr;
        DataEditRequest request_;
        std::wstring error_;
        uint64_t generation_ = 0;
        bool active_ = false;
        bool finishing_ = false;
    };

    inline bool PreviewDataEditKey(const std::shared_ptr<DataEditController>& edit, WPARAM key) {
        if (!edit || !edit->IsEditing()) return false;
        if (key == VK_ESCAPE) {
            edit->Cancel(true);
            return true;
        }
        return false;
    }

} // namespace ZufyUI
