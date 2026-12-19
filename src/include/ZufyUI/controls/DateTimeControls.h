#pragma once
#include "ZufyUI/controls/FeedbackControls.h"

namespace ZufyUI {

    class DatePicker : public RowBox {
    public:
        enum class ViewMode { Days, Months, Years };
        enum class SelectionPrecision { Year, Month, Day };
        inline static float DefaultViewAnimationDuration = 0.22f;
    private:
        class DateBody final : public ColumnBox {
        public:
            Size MeasureOverride(const Size& available) override {
                const auto& children = GetChildren();
                const float width = width_ > 0.0f ? width_ : available.width;
                float toolbarHeight = 32.0f;
                if (!children.empty() && children[0])
                    toolbarHeight = children[0]->Measure(Size(width, FLT_MAX)).height;
                for (size_t index = 1; index < children.size(); ++index)
                    if (children[index]) children[index]->Measure(Size(width, 232.0f));
                return Size(width, toolbarHeight + 8.0f + 232.0f);
            }
            void ArrangeOverride(const Rect& finalRect) override {
                UIElement::ArrangeOverride(finalRect);
                const auto& children = GetChildren();
                if (children.empty() || !children[0]) return;
                const float toolbarHeight = children[0]->Measure(
                    Size(finalRect.width, FLT_MAX)).height;
                children[0]->Arrange(Rect(finalRect.x, finalRect.y,
                    finalRect.width, toolbarHeight));
                const Rect layer(finalRect.x, finalRect.y + toolbarHeight + 8.0f,
                    finalRect.width, 232.0f);
                for (size_t index = 1; index < children.size(); ++index)
                    if (children[index] && children[index]->IsVisible())
                        children[index]->Arrange(layer);
            }
        };
        class AnimatedGrid final : public GridLayout {
        public:
            float transitionOffsetX = 0.0f;
            float transitionOffsetY = 0.0f;
            float transitionScale = 1.0f;
            std::function<void(float)> onUpdate;
            std::function<bool()> onActive;
            D2D1::Matrix3x2F GetChildRenderTransform(UIElement*) const override {
                D2D1::Matrix3x2F transform =
                    D2D1::Matrix3x2F::Translation(transitionOffsetX, transitionOffsetY);
                if (fabs(transitionScale - 1.0f) > 0.0001f) {
                    const Rect bounds = GetArrangedRect();
                    transform = D2D1::Matrix3x2F::Scale(transitionScale, transitionScale,
                        D2D1::Point2F(bounds.x + bounds.width * 0.5f,
                            bounds.y + bounds.height * 0.5f)) * transform;
                }
                return transform;
            }
            void UpdateAnimation(float dt) override {
                GridLayout::UpdateAnimation(dt);
                if (IsVisible() && onUpdate) onUpdate(dt);
            }
            bool HasActiveAnimation() const override {
                return GridLayout::HasActiveAnimation() ||
                    (IsVisible() && onActive && onActive());
            }
            std::optional<D2D1_RECT_F> GetClipRect() const override {
                return arrangedRect_.ToD2D();
            }
        };
        std::shared_ptr<Button> display_ = std::make_shared<Button>();
        std::shared_ptr<Flyout> popup_ = std::make_shared<Flyout>();
        std::shared_ptr<Button> previous_ = std::make_shared<Button>(L"<");
        std::shared_ptr<Button> header_ = std::make_shared<Button>();
        std::shared_ptr<Button> next_ = std::make_shared<Button>(L">");
        std::shared_ptr<DateBody> body_ = std::make_shared<DateBody>();
        std::shared_ptr<AnimatedGrid> daysGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<AnimatedGrid> monthsGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<AnimatedGrid> yearsGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<AnimatedGrid> snapshotGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<AnimatedGrid> yearInputGrid_ = std::make_shared<AnimatedGrid>();
        std::shared_ptr<NumberBox> yearInput_ = std::make_shared<NumberBox>();
        std::shared_ptr<Button> yearInputCancel_ = std::make_shared<Button>(L"取消");
        std::shared_ptr<Button> yearInputApply_ = std::make_shared<Button>(L"应用");
        std::vector<std::shared_ptr<Label>> weekdayLabels_;
        std::vector<std::shared_ptr<Button>> dayButtons_;
        std::vector<std::shared_ptr<Button>> monthButtons_;
        std::vector<std::shared_ptr<Button>> yearButtons_;
        SYSTEMTIME date_{};
        SYSTEMTIME minDate_{};
        SYSTEMTIME maxDate_{};
        bool limitsEnabled_ = false;
        SelectionPrecision precision_ = SelectionPrecision::Day;
        uint64_t revision_ = 0;
        int viewYear_ = 0, viewMonth_ = 1, yearPageStart_ = 2000, dayOffset_ = 0;
        ViewMode mode_ = ViewMode::Days;
        float viewAnimationDuration_ = DefaultViewAnimationDuration;
        float viewAnimationProgress_ = 1.0f;
        float viewAnimationStartX_ = 0.0f;
        float viewAnimationStartY_ = 0.0f;
        float viewAnimationStartScale_ = 1.0f;
        int viewAnimationDirection_ = 1;
        bool viewAnimationActive_ = false;
        ViewMode displayedMode_ = ViewMode::Days;
        ViewMode transitionFromMode_ = ViewMode::Days;
        bool slideFromSnapshot_ = false;
        bool yearInputVisible_ = false;

        static int DateKey(int year, int month, int day) {
            return year * 10000 + month * 100 + day;
        }
        int EffectivePrecisionValue(SelectionPrecision precision) const {
            return precision == SelectionPrecision::Year ? 0
                : precision == SelectionPrecision::Month ? 1 : 2;
        }
        void NormalizePrecision(int& year, int& month, int& day) const {
            if (precision_ == SelectionPrecision::Year) {
                month = 1;
                day = 1;
            }
            else if (precision_ == SelectionPrecision::Month) {
                day = 1;
            }
            if (limitsEnabled_) {
                const int key = DateKey(year, month, day);
                if (key < DateKey(minDate_.wYear, minDate_.wMonth, minDate_.wDay)) {
                    year = minDate_.wYear;
                    month = minDate_.wMonth;
                    day = minDate_.wDay;
                }
                else if (key > DateKey(maxDate_.wYear, maxDate_.wMonth, maxDate_.wDay)) {
                    year = maxDate_.wYear;
                    month = maxDate_.wMonth;
                    day = maxDate_.wDay;
                }
            }
        }
        std::wstring DisplayText(const SYSTEMTIME& date) const {
            wchar_t text[32]{};
            if (precision_ == SelectionPrecision::Year)
                swprintf_s(text, L"%04d年", date.wYear);
            else if (precision_ == SelectionPrecision::Month)
                swprintf_s(text, L"%04d年%02d月", date.wYear, date.wMonth);
            else
                swprintf_s(text, L"%04d年%02d月%02d日",
                    date.wYear, date.wMonth, date.wDay);
            return text;
        }
        bool InLimits(int year, int month, int day) const {
            if (!limitsEnabled_) return true;
            const int key = DateKey(year, month, day);
            return key >= DateKey(minDate_.wYear, minDate_.wMonth, minDate_.wDay) &&
                key <= DateKey(maxDate_.wYear, maxDate_.wMonth, maxDate_.wDay);
        }
        bool MonthAllowed(int year, int month) const {
            if (!limitsEnabled_) return true;
            return DateKey(year, month, Days(year, month)) >=
                    DateKey(minDate_.wYear, minDate_.wMonth, minDate_.wDay) &&
                DateKey(year, month, 1) <=
                    DateKey(maxDate_.wYear, maxDate_.wMonth, maxDate_.wDay);
        }
        bool YearAllowed(int year) const {
            return !limitsEnabled_ ||
                (year >= minDate_.wYear && year <= maxDate_.wYear);
        }
        static Color Alpha(Color color, float alpha) {
            color.a = alpha;
            return color;
        }
        static void StyleCell(Button& button, bool selected) {
            const Theme& theme = ThemeManager::AppTheme();
            if (selected) {
                button.SetColors(theme.Get(ThemeRole::Accent),
                    theme.Get(ThemeRole::AccentHover),
                    theme.Get(ThemeRole::AccentPressed));
                button.SetTextColor(theme.Get(ThemeRole::TextOnAccent));
            }
            else {
                button.SetColors(Color(0.0f, 0.0f, 0.0f, 0.0f),
                    Alpha(theme.Get(ThemeRole::Accent), 0.13f),
                    Alpha(theme.Get(ThemeRole::Accent), 0.24f));
                button.SetTextColor(theme.Get(ThemeRole::Text));
            }
        }
        static void StyleBlank(Button& button) {
            const Color clear(0.0f, 0.0f, 0.0f, 0.0f);
            button.SetColors(clear, clear, clear);
            button.SetTextColor(clear);
        }
        void ApplyViewAlpha(float progress) {
            progress = clamp(progress, 0.0f, 1.0f);
            const float eased = progress * progress * (3.0f - 2.0f * progress);
            auto applyElement = [&](const std::shared_ptr<UIElement>& element, float alpha) {
                if (!element) return;
                element->SetStyleValue(StyleTokens::Opacity, alpha);
                element->RequestRepaint();
            };
            const float remaining = 1.0f - eased;
            const float offsetX = viewAnimationStartX_ * remaining;
            const float offsetY = viewAnimationStartY_ * remaining;
            const float scale = viewAnimationStartScale_ +
                (1.0f - viewAnimationStartScale_) * eased;
            auto gridFor = [&](ViewMode mode) -> std::shared_ptr<AnimatedGrid> {
                return mode == ViewMode::Days ? daysGrid_
                    : mode == ViewMode::Months ? monthsGrid_ : yearsGrid_;
            };
            for (auto& grid : { daysGrid_, monthsGrid_, yearsGrid_ }) {
                grid->transitionOffsetX = 0.0f;
                grid->transitionOffsetY = 0.0f;
                grid->transitionScale = 1.0f;
            }
            snapshotGrid_->transitionOffsetX = 0.0f;
            snapshotGrid_->transitionOffsetY = 0.0f;
            snapshotGrid_->transitionScale = 1.0f;
            yearInputGrid_->transitionOffsetX = 0.0f;
            yearInputGrid_->transitionOffsetY = 0.0f;
            yearInputGrid_->transitionScale = 1.0f;
            auto incomingGrid = gridFor(mode_);
            if (yearInputVisible_) {
                yearInputGrid_->transitionOffsetX = offsetX;
                yearInputGrid_->transitionOffsetY = offsetY;
                yearInputGrid_->transitionScale = scale;
                return;
            }
            incomingGrid->transitionOffsetX = offsetX;
            incomingGrid->transitionOffsetY = offsetY;
            incomingGrid->transitionScale = scale;

            auto applyMode = [&](ViewMode mode, bool outgoing, float uniformAlpha = -1.0f) {
                auto apply = [&](const std::shared_ptr<UIElement>& element, float order) {
                    if (!element) return;
                    const float alpha = uniformAlpha >= 0.0f
                        ? uniformAlpha
                        : (outgoing
                            ? clamp(1.0f - eased, 0.0f, 1.0f)
                            : clamp((eased - order * 0.18f) / 0.82f, 0.0f, 1.0f));
                    applyElement(element, alpha);
                    element->SetHitTestVisible(!outgoing);
                    if (auto button = dynamic_cast<Button*>(element.get()))
                        applyElement(button->GetLabel(), alpha);
                };
                if (mode == ViewMode::Days) {
                    for (int index = 0; index < (int)weekdayLabels_.size(); ++index)
                        apply(weekdayLabels_[(size_t)index],
                            viewAnimationDirection_ >= 0 ? index / 7.0f : 1.0f - index / 7.0f);
                    for (int index = 0; index < (int)dayButtons_.size(); ++index) {
                        const float order = viewAnimationDirection_ >= 0
                            ? index / 42.0f : 1.0f - index / 42.0f;
                        apply(dayButtons_[(size_t)index], order);
                    }
                }
                else {
                    auto& buttons = mode == ViewMode::Months ? monthButtons_ : yearButtons_;
                    for (int index = 0; index < (int)buttons.size(); ++index) {
                        const float order = viewAnimationDirection_ >= 0
                            ? index / 12.0f : 1.0f - index / 12.0f;
                        apply(buttons[(size_t)index], order);
                    }
                }
            };
            if (slideFromSnapshot_) {
                incomingGrid->transitionOffsetX = offsetX;
                applyMode(mode_, false, 1.0f);
                snapshotGrid_->transitionOffsetX = -viewAnimationStartX_ * eased;
                for (UIElement* child : snapshotGrid_->GetChildren()) {
                    if (!child) continue;
                    child->SetStyleValue(StyleTokens::Opacity, 1.0f);
                    child->SetHitTestVisible(false);
                    child->RequestRepaint();
                }
                return;
            }
            applyMode(mode_, false);
            if (viewAnimationActive_ && transitionFromMode_ != mode_) {
                auto outgoingGrid = gridFor(transitionFromMode_);
                outgoingGrid->transitionOffsetX = -viewAnimationStartX_ * eased;
                outgoingGrid->transitionOffsetY = -viewAnimationStartY_ * eased;
                if (viewAnimationStartScale_ > 1.0f)
                    outgoingGrid->transitionScale =
                        1.0f - (viewAnimationStartScale_ - 1.0f) * 0.65f * eased;
                else if (viewAnimationStartScale_ < 1.0f)
                    outgoingGrid->transitionScale =
                        1.0f + (1.0f - viewAnimationStartScale_) * 0.35f * eased;
                applyMode(transitionFromMode_, true);
            }
        }
        void SetYearInputHitTest(bool enabled) {
            std::function<void(UIElement*)> apply = [&](UIElement* element) {
                if (!element) return;
                element->SetHitTestVisible(enabled);
                for (UIElement* child : element->GetChildren()) apply(child);
            };
            apply(yearInputGrid_.get());
        }
        void Render(bool animate = false, int direction = 1,
                    float startOffsetX = 0.0f, float startOffsetY = 0.0f,
                    float startScale = 1.0f) {
            yearInputVisible_ = false;
            yearInputGrid_->SetVisible(false);
            SetYearInputHitTest(false);
            const Theme& theme = ThemeManager::AppTheme();
            header_->SetText(mode_ == ViewMode::Days
                ? std::to_wstring(viewYear_) + L"年" + std::to_wstring(viewMonth_) + L"月 ▾"
                : mode_ == ViewMode::Months
                    ? std::to_wstring(viewYear_) + L"年 ▾"
                    : std::to_wstring(yearPageStart_) + L" - " +
                        std::to_wstring(yearPageStart_ + 11));
            header_->SetAccessibleName(mode_ == ViewMode::Years
                ? L"输入年份" : L"切换月或年视图");
            StyleCell(*header_, false);
            StyleCell(*previous_, false);
            StyleCell(*next_, false);
            previous_->SetEnabled(CanStep(-1));
            next_->SetEnabled(CanStep(1));
            for (auto& label : weekdayLabels_)
                label->SetTextColor(theme.Get(ThemeRole::TextSecondary));
            const bool runAnimation = animate && viewAnimationDuration_ > 0.001f;
            if (runAnimation) {
                if (!viewAnimationActive_) transitionFromMode_ = displayedMode_;
            }
            else {
                transitionFromMode_ = mode_;
            }
            const bool keepOutgoing = runAnimation && transitionFromMode_ != mode_;
            daysGrid_->SetVisible(mode_ == ViewMode::Days ||
                (keepOutgoing && transitionFromMode_ == ViewMode::Days));
            monthsGrid_->SetVisible(mode_ == ViewMode::Months ||
                (keepOutgoing && transitionFromMode_ == ViewMode::Months));
            yearsGrid_->SetVisible(mode_ == ViewMode::Years ||
                (keepOutgoing && transitionFromMode_ == ViewMode::Years));
            if (mode_ == ViewMode::Days) {
                const int priorYear = viewYear_ - 1;
                int firstOrdinal = priorYear + priorYear / 4 - priorYear / 100 +
                    priorYear / 400 + 1;
                for (int priorMonth = 1; priorMonth < viewMonth_; ++priorMonth)
                    firstOrdinal += Days(viewYear_, priorMonth);
                dayOffset_ = firstOrdinal % 7;
                const int days = Days(viewYear_, viewMonth_);
                for (int index = 0; index < (int)dayButtons_.size(); ++index) {
                    const int day = index - dayOffset_ + 1;
                    auto& button = dayButtons_[(size_t)index];
                    const bool valid = day >= 1 && day <= days &&
                        InLimits(viewYear_, viewMonth_, day);
                    button->SetText(valid ? std::to_wstring(day) : L"");
                    button->SetEnabled(true);
                    const bool selected = valid &&
                        (precision_ == SelectionPrecision::Year
                            ? viewYear_ == date_.wYear
                            : precision_ == SelectionPrecision::Month
                                ? viewYear_ == date_.wYear && viewMonth_ == date_.wMonth
                                : viewYear_ == date_.wYear && viewMonth_ == date_.wMonth &&
                                    day == date_.wDay);
                    if (valid) StyleCell(*button, selected);
                    else StyleBlank(*button);
                    button->SetAccessibleName(valid
                        ? std::to_wstring(viewYear_) + L"年" +
                            std::to_wstring(viewMonth_) + L"月" +
                            std::to_wstring(day) + L"日"
                        : L"");
                }
            }
            else if (mode_ == ViewMode::Months) {
                for (int index = 0; index < 12; ++index) {
                    auto& button = monthButtons_[(size_t)index];
                    const bool allowed = MonthAllowed(viewYear_, index + 1);
                    button->SetEnabled(true);
                    if (allowed) StyleCell(*button,
                        (precision_ == SelectionPrecision::Year
                            ? false
                            : viewYear_ == date_.wYear && index + 1 == date_.wMonth));
                    else StyleBlank(*button);
                }
            }
            else {
                for (int index = 0; index < 12; ++index) {
                    const int year = yearPageStart_ + index;
                    auto& button = yearButtons_[(size_t)index];
                    const bool allowed = year <= 9999 && YearAllowed(year);
                    button->SetEnabled(true);
                    button->SetText(allowed ? std::to_wstring(year) : L"");
                    if (allowed) StyleCell(*button, year == date_.wYear);
                    else StyleBlank(*button);
                    button->SetAccessibleName(std::to_wstring(year) + L"年");
                }
            }
            body_->InvalidateLayout();
            if (runAnimation) {
                viewAnimationDirection_ = direction >= 0 ? 1 : -1;
                viewAnimationStartX_ = startOffsetX;
                viewAnimationStartY_ = startOffsetY;
                viewAnimationStartScale_ = startScale;
                viewAnimationProgress_ = 0.0f;
                viewAnimationActive_ = true;
                ApplyViewAlpha(viewAnimationProgress_);
            }
            else {
                viewAnimationActive_ = false;
                viewAnimationProgress_ = 1.0f;
                viewAnimationStartX_ = 0.0f;
                viewAnimationStartY_ = 0.0f;
                viewAnimationStartScale_ = 1.0f;
                transitionFromMode_ = mode_;
                displayedMode_ = mode_;
                ApplyViewAlpha(viewAnimationProgress_);
            }
            RequestRepaint();
        }
        bool AdvanceViewAnimation(float dt) {
            if (!viewAnimationActive_) return false;
            if (viewAnimationDuration_ <= 0.001f) {
                FinishViewTransition();
                return false;
            }
            viewAnimationProgress_ = min(1.0f,
                viewAnimationProgress_ + max(0.0f, dt) / viewAnimationDuration_);
            ApplyViewAlpha(viewAnimationProgress_);
            if (viewAnimationProgress_ >= 1.0f) {
                viewAnimationActive_ = false;
                transitionFromMode_ = mode_;
                displayedMode_ = mode_;
                daysGrid_->SetVisible(!yearInputVisible_ && mode_ == ViewMode::Days);
                monthsGrid_->SetVisible(!yearInputVisible_ && mode_ == ViewMode::Months);
                yearsGrid_->SetVisible(!yearInputVisible_ && mode_ == ViewMode::Years);
                yearInputGrid_->SetVisible(yearInputVisible_);
                SetYearInputHitTest(yearInputVisible_);
                if (snapshotGrid_->GetParent() == body_.get())
                    body_->RemoveChild(snapshotGrid_);
                slideFromSnapshot_ = false;
                ApplyViewAlpha(1.0f);
            }
            return viewAnimationActive_;
        }
        void SyncView(bool animate = false) {
            viewYear_ = date_.wYear;
            viewMonth_ = date_.wMonth;
            yearPageStart_ = min((viewYear_ / 12) * 12, 9988);
            mode_ = precision_ == SelectionPrecision::Year ? ViewMode::Years
                : precision_ == SelectionPrecision::Month ? ViewMode::Months
                : ViewMode::Days;
            Render(animate, 1, 0.0f, 0.0f, 0.92f);
        }
        void FinishViewTransition() {
            slideFromSnapshot_ = false;
            viewAnimationActive_ = false;
            viewAnimationProgress_ = 1.0f;
            transitionFromMode_ = mode_;
            displayedMode_ = mode_;
            yearInputVisible_ = false;
            daysGrid_->SetVisible(mode_ == ViewMode::Days);
            monthsGrid_->SetVisible(mode_ == ViewMode::Months);
            yearsGrid_->SetVisible(mode_ == ViewMode::Years);
            yearInputGrid_->SetVisible(false);
            SetYearInputHitTest(false);
            if (snapshotGrid_->GetParent() == body_.get())
                body_->RemoveChild(snapshotGrid_);
            ApplyViewAlpha(1.0f);
        }
        void ClosePopup() {
            FinishViewTransition();
            popup_->Hide();
        }
        bool CanStep(int direction) const {
            if (mode_ == ViewMode::Days) {
                int year = viewYear_, month = viewMonth_ + direction;
                if (month > 12) { month = 1; ++year; }
                if (month < 1) { month = 12; --year; }
                return year >= 1 && year <= 9999 && MonthAllowed(year, month);
            }
            if (mode_ == ViewMode::Months) {
                const int year = viewYear_ + direction;
                return year >= 1 && year <= 9999 && YearAllowed(year);
            }
            int page = clamp(yearPageStart_ + direction * 12, 0, 9988);
            if (limitsEnabled_) {
                const int lowPage = min((minDate_.wYear / 12) * 12, 9988);
                const int highPage = min((maxDate_.wYear / 12) * 12, 9988);
                if (page < lowPage || page > highPage) return false;
            }
            return page != yearPageStart_;
        }
        void ApplyStepModel(int direction) {
            if (mode_ == ViewMode::Days) {
                int year = viewYear_, month = viewMonth_ + direction;
                if (month > 12) { month = 1; ++year; }
                if (month < 1) { month = 12; --year; }
                year = clamp(year, 1, 9999);
                if (MonthAllowed(year, month)) {
                    viewYear_ = year;
                    viewMonth_ = month;
                }
            }
            else if (mode_ == ViewMode::Months) {
                const int year = clamp(viewYear_ + direction, 1, 9999);
                if (YearAllowed(year)) viewYear_ = year;
            }
            else {
                int page = clamp(yearPageStart_ + direction * 12, 0, 9988);
                if (limitsEnabled_) {
                    const int lowPage = min((minDate_.wYear / 12) * 12, 9988);
                    const int highPage = min((maxDate_.wYear / 12) * 12, 9988);
                    page = clamp(page, lowPage, highPage);
                }
                yearPageStart_ = page;
            }
        }
        bool ParseYearInput(int& year) const {
            const std::wstring text = yearInput_->GetTextBox()->GetText();
            size_t i = (!text.empty() && text[0] == L'+') ? 1 : 0;
            if (i == text.size()) return false;
            for (size_t index = i; index < text.size(); ++index)
                if (text[index] < L'0' || text[index] > L'9') return false;
            wchar_t* end = nullptr;
            const long parsed = wcstol(text.c_str(), &end, 10);
            if (!end || end != text.c_str() + text.size()) return false;
            const int low = limitsEnabled_ ? minDate_.wYear : 1;
            const int high = limitsEnabled_ ? maxDate_.wYear : 9999;
            if (parsed < low || parsed > high) return false;
            year = (int)parsed;
            return true;
        }
        void ValidateYearInput() {
            int year = 0;
            const bool valid = ParseYearInput(year);
            yearInput_->SetError(!valid);
            yearInputApply_->SetEnabled(valid);
        }
        void ShowYearInput() {
            if (mode_ != ViewMode::Years) return;
            if (viewAnimationActive_) FinishViewTransition();
            const int low = limitsEnabled_ ? minDate_.wYear : 1;
            const int high = limitsEnabled_ ? maxDate_.wYear : 9999;
            yearInput_->SetRange(low, high);
            yearInput_->SetValue(clamp(viewYear_, low, high), false);
            yearInput_->SetError(false);
            yearInputApply_->SetEnabled(true);
            yearInputVisible_ = true;
            daysGrid_->SetVisible(false);
            monthsGrid_->SetVisible(false);
            yearsGrid_->SetVisible(false);
            yearInputGrid_->SetVisible(true);
            SetYearInputHitTest(true);
            body_->InvalidateLayout();
            body_->MarkChildrenDirty();
            viewAnimationDirection_ = 1;
            viewAnimationStartX_ = 0.0f;
            viewAnimationStartY_ = 0.0f;
            viewAnimationStartScale_ = 0.94f;
            viewAnimationActive_ = viewAnimationDuration_ > 0.001f;
            viewAnimationProgress_ = viewAnimationActive_ ? 0.0f : 1.0f;
            ApplyViewAlpha(viewAnimationProgress_);
            RequestRepaint();
        }
        void ApplyYearInput() {
            int year = 0;
            if (!ParseYearInput(year)) {
                ValidateYearInput();
                return;
            }
            viewYear_ = year;
            yearPageStart_ = min((viewYear_ / 12) * 12, 9988);
            yearInputVisible_ = false;
            yearInputGrid_->SetVisible(false);
            SetYearInputHitTest(false);
            if (precision_ == SelectionPrecision::Year) {
                SetDate(year, date_.wMonth, date_.wDay);
                ClosePopup();
                return;
            }
            mode_ = ViewMode::Months;
            Render(true, 1, 0.0f, 0.0f, 0.82f);
        }
        void BuildSlideSnapshot() {
            snapshotGrid_->ClearChildren();
            snapshotGrid_->transitionOffsetX = 0.0f;
            snapshotGrid_->transitionOffsetY = 0.0f;
            snapshotGrid_->transitionScale = 1.0f;
            snapshotGrid_->SetSpacing(
                mode_ == ViewMode::Days ? 2.0f : 6.0f,
                mode_ == ViewMode::Days ? 2.0f : 6.0f);
            const int columns = mode_ == ViewMode::Days ? 7 : 4;
            const int rows = mode_ == ViewMode::Days ? 7 : 3;
            snapshotGrid_->SetColumnCount(columns);
            snapshotGrid_->SetRowCount(rows);
            snapshotGrid_->SetHeight(232.0f);
            for (int col = 0; col < columns; ++col) snapshotGrid_->SetColumnStretch(col, 1.0f);
            for (int row = 0; row < rows; ++row) snapshotGrid_->SetRowStretch(row, 1.0f);
            auto copyButton = [&](const std::shared_ptr<Button>& source,
                                  int row, int col, float height) {
                auto button = std::make_shared<Button>(source->GetText());
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetHeight(height);
                button->SetAutoSizeToText(false);
                button->SetColors(source->GetNormalColor(), source->GetHoverColor(),
                    source->GetPressedColor());
                button->SetTextColor(source->GetTextColor());
                button->SetEnabled(source->IsEnabled());
                button->SetHitTestVisible(false);
                snapshotGrid_->AddChild(button, row, col, 1, 1);
            };
            if (mode_ == ViewMode::Days) {
                for (int col = 0; col < 7; ++col) {
                    auto source = weekdayLabels_[(size_t)col];
                    auto label = std::make_shared<Label>(source->GetText());
                    label->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
                    label->SetHeight(28.0f);
                    label->SetFontSize(12.0f);
                    label->SetTextColor(source->GetTextColor());
                    label->SetHitTestVisible(false);
                    snapshotGrid_->AddChild(label, 0, col, 1, 1);
                }
                for (int index = 0; index < (int)dayButtons_.size(); ++index)
                    copyButton(dayButtons_[(size_t)index], index / 7 + 1, index % 7, 32.0f);
            }
            else {
                auto& buttons = mode_ == ViewMode::Months ? monthButtons_ : yearButtons_;
                for (int index = 0; index < (int)buttons.size(); ++index)
                    copyButton(buttons[(size_t)index], index / 4, index % 4, 40.0f);
            }
            snapshotGrid_->SetVisible(true);
            body_->AddChild(snapshotGrid_);
            // 紧随其后的 ApplyViewAlpha 会立即遍历快照子项设置透明度与命中；
            // AddChild 只标脏 childrenView_，必须同步刷新，不能等下一帧。
            snapshotGrid_->RefreshChildren();
            body_->MarkChildrenDirty();
        }
        void Step(int direction) {
            if (viewAnimationActive_) return;
            if (viewAnimationDuration_ <= 0.001f) {
                ApplyStepModel(direction);
                Render();
                return;
            }
            if (mode_ != ViewMode::Years) {
                ApplyStepModel(direction);
                Render(true, direction,
                    direction >= 0 ? 36.0f : -36.0f, 0.0f, 1.0f);
                return;
            }
            BuildSlideSnapshot();
            ApplyStepModel(direction);
            slideFromSnapshot_ = true;
            transitionFromMode_ = mode_;
            viewAnimationActive_ = true;
            Render(true, direction, direction >= 0 ? 280.0f : -280.0f, 0.0f, 1.0f);
        }
    public:
        ZSignal<SYSTEMTIME> DateChanged;
        static int Days(int year, int month) {
            constexpr int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            if (month < 1 || month > 12) return 0;
            return days[month - 1] +
                (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
        }
        DatePicker() {
            minDate_.wYear = 1; minDate_.wMonth = 1; minDate_.wDay = 1;
            maxDate_.wYear = 9999; maxDate_.wMonth = 12; maxDate_.wDay = 31;
            auto bind = [this](const std::shared_ptr<AnimatedGrid>& grid, ViewMode mode) {
                grid->onUpdate = [this, mode](float dt) {
                    if (mode_ == mode) AdvanceViewAnimation(dt);
                };
                grid->onActive = [this, mode]() {
                    return mode_ == mode && viewAnimationActive_;
                };
            };
            bind(daysGrid_, ViewMode::Days);
            bind(monthsGrid_, ViewMode::Months);
            bind(yearsGrid_, ViewMode::Years);
            SetSpacing(6.0f);
            SetHeight(38.0f);
            SetWidth(158.0f);
            display_->SetWidth(158.0f);
            display_->SetHeight(36.0f);
            display_->SetAutoSizeToText(false);
            display_->SetIcon(Icon::Calendar, 16.0f);
            display_->SetAccessibleName(L"选择日期");
            display_->SetToolTip(L"打开日期选择器");
            AddChild(display_);

            body_->SetWidth(280.0f);
            body_->SetSpacing(8.0f);
            auto toolbar = std::make_shared<GridLayout>();
            toolbar->SetColumnCount(3);
            toolbar->SetRowCount(1);
            toolbar->SetColumnStretch(1, 1.0f);
            toolbar->SetSpacing(4.0f, 0.0f);
            previous_->SetWidth(34.0f);
            previous_->SetHeight(32.0f);
            previous_->SetAutoSizeToText(false);
            previous_->SetAccessibleName(L"上个月或上一年");
            header_->SetHeight(32.0f);
            header_->SetFillWidth(true);
            header_->SetAutoSizeToText(false);
            header_->SetAccessibleName(L"切换月或年视图");
            next_->SetWidth(34.0f);
            next_->SetHeight(32.0f);
            next_->SetAutoSizeToText(false);
            next_->SetAccessibleName(L"下个月或下一年");
            toolbar->AddChild(previous_, 0, 0);
            toolbar->AddChild(header_, 0, 1);
            toolbar->AddChild(next_, 0, 2);
            body_->AddChild(toolbar);

            const wchar_t* weekdays[] = { L"日", L"一", L"二", L"三", L"四", L"五", L"六" };
            daysGrid_->SetColumnCount(7);
            daysGrid_->SetRowCount(7);
            daysGrid_->SetSpacing(2.0f, 2.0f);
            daysGrid_->SetHeight(232.0f);
            for (int col = 0; col < 7; ++col) {
                daysGrid_->SetColumnStretch(col, 1.0f);
                auto label = std::make_shared<Label>(weekdays[col]);
                label->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
                label->SetHeight(28.0f);
                label->SetFontSize(12.0f);
                label->SetTextColor(ThemeManager::AppTheme().Get(ThemeRole::TextSecondary));
                weekdayLabels_.push_back(label);
                daysGrid_->AddChild(label, 0, col, 1, 1);
            }
            for (int row = 0; row < 7; ++row) daysGrid_->SetRowStretch(row, 1.0f);
            for (int index = 0; index < 42; ++index) {
                auto button = std::make_shared<Button>();
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetAutoSizeToText(false);
                button->SetHeight(32.0f);
                dayButtons_.push_back(button);
                daysGrid_->AddChild(button, index / 7 + 1, index % 7, 1, 1);
                Connect(button->Clicked, [this, index] {
                    if (mode_ != ViewMode::Days) return;
                    const int day = index - dayOffset_ + 1;
                    if (day < 1 || day > Days(viewYear_, viewMonth_) ||
                        !InLimits(viewYear_, viewMonth_, day)) return;
                    SetDate(viewYear_, viewMonth_, day);
                    ClosePopup();
                });
            }

            for (auto* grid : { monthsGrid_.get(), yearsGrid_.get() }) {
                grid->SetColumnCount(4);
                grid->SetRowCount(3);
                grid->SetSpacing(6.0f, 6.0f);
                grid->SetHeight(232.0f);
                for (int col = 0; col < 4; ++col) grid->SetColumnStretch(col, 1.0f);
                for (int row = 0; row < 3; ++row) grid->SetRowStretch(row, 1.0f);
            }
            for (int index = 0; index < 12; ++index) {
                auto month = std::make_shared<Button>(std::to_wstring(index + 1) + L"月");
                month->SetWidth(0.0f);
                month->SetFillWidth(true);
                month->SetAutoSizeToText(false);
                month->SetHeight(40.0f);
                month->SetAccessibleName(std::to_wstring(index + 1) + L"月");
                monthButtons_.push_back(month);
                monthsGrid_->AddChild(month, index / 4, index % 4, 1, 1);
                Connect(month->Clicked, [this, index] {
                    if (!MonthAllowed(viewYear_, index + 1)) return;
                    if (precision_ == SelectionPrecision::Month) {
                        SetDate(viewYear_, index + 1, 1);
                        ClosePopup();
                        return;
                    }
                    viewMonth_ = index + 1;
                    mode_ = ViewMode::Days;
                    Render(true, 1, 0.0f, 0.0f, 0.82f);
                });

                auto year = std::make_shared<Button>();
                year->SetWidth(0.0f);
                year->SetFillWidth(true);
                year->SetAutoSizeToText(false);
                year->SetHeight(40.0f);
                yearButtons_.push_back(year);
                yearsGrid_->AddChild(year, index / 4, index % 4, 1, 1);
                Connect(year->Clicked, [this, index] {
                    const int selectedYear = yearPageStart_ + index;
                    if (selectedYear > 9999 || !YearAllowed(selectedYear)) return;
                    if (precision_ == SelectionPrecision::Year) {
                        SetDate(selectedYear, date_.wMonth, date_.wDay);
                        ClosePopup();
                        return;
                    }
                    viewYear_ = selectedYear;
                    mode_ = ViewMode::Months;
                    Render(true, 1, 0.0f, 0.0f, 0.82f);
                });
            }
            monthsGrid_->SetVisible(false);
            yearsGrid_->SetVisible(false);
            body_->AddChild(daysGrid_);
            body_->AddChild(monthsGrid_);
            body_->AddChild(yearsGrid_);

            yearInputGrid_->SetColumnCount(1);
            yearInputGrid_->SetRowCount(3);
            yearInputGrid_->SetHeight(232.0f);
            yearInputGrid_->SetColumnStretch(0, 1.0f);
            yearInputGrid_->SetRowStretch(1, 1.0f);
            auto inputTitle = std::make_shared<Label>(L"输入年份");
            inputTitle->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            inputTitle->SetFontSize(16.0f);
            inputTitle->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            yearInputGrid_->AddChild(inputTitle, 0, 0, 1, 1);
            yearInput_->SetDecimals(0);
            yearInput_->SetStep(1.0);
            yearInput_->SetWidth(0.0f);
            yearInput_->SetFillWidth(true);
            yearInput_->SetHeight(38.0f);
            yearInput_->SetAccessibleName(L"年份");
            yearInputGrid_->AddChild(yearInput_, 1, 0, 1, 1,
                GridLayout::Alignment::Stretch, GridLayout::Alignment::Center);
            auto inputActions = std::make_shared<GridLayout>();
            inputActions->SetColumnCount(3);
            inputActions->SetRowCount(1);
            inputActions->SetSpacing(8.0f, 0.0f);
            inputActions->SetColumnStretch(0, 1.0f);
            const Theme& inputTheme = ThemeManager::AppTheme();
            const Color cancelColor = inputTheme.Get(ThemeRole::Control);
            yearInputCancel_->SetColors(cancelColor,
                inputTheme.Get(ThemeRole::ControlHover),
                inputTheme.Get(ThemeRole::ControlPressed));
            yearInputCancel_->SetTextColor(inputTheme.Get(ThemeRole::Text));
            yearInputCancel_->SetAutoSizeToText(false);
            yearInputCancel_->SetWidth(84.0f);
            yearInputCancel_->SetHeight(34.0f);
            yearInputApply_->SetColors(inputTheme.Get(ThemeRole::Accent),
                inputTheme.Get(ThemeRole::AccentHover),
                inputTheme.Get(ThemeRole::AccentPressed));
            yearInputApply_->SetTextColor(inputTheme.Get(ThemeRole::TextOnAccent));
            yearInputApply_->SetAutoSizeToText(false);
            yearInputApply_->SetWidth(84.0f);
            yearInputApply_->SetHeight(34.0f);
            inputActions->AddChild(yearInputCancel_, 0, 1, 1, 1);
            inputActions->AddChild(yearInputApply_, 0, 2, 1, 1);
            yearInputGrid_->AddChild(inputActions, 2, 0, 1, 1);
            Connect(yearInputCancel_->Clicked, [this] {
                yearInputVisible_ = false;
                yearInputGrid_->SetVisible(false);
                SetYearInputHitTest(false);
                Render();
            });
            Connect(yearInputApply_->Clicked, [this] { ApplyYearInput(); });
            Connect(yearInput_->GetTextBox()->ReturnPressed, [this] { ApplyYearInput(); });
            Connect(yearInput_->TextChanged, [this](const std::wstring&) {
                ValidateYearInput();
            });
            yearInputGrid_->onUpdate = [this](float dt) {
                if (mode_ == ViewMode::Years && yearInputVisible_)
                    AdvanceViewAnimation(dt);
            };
            yearInputGrid_->onActive = [this]() {
                return mode_ == ViewMode::Years && yearInputVisible_ &&
                    viewAnimationActive_;
            };
            yearInputGrid_->SetVisible(false);
            SetYearInputHitTest(false);
            body_->AddChild(yearInputGrid_);

            popup_->SetContent(body_);
            popup_->SetTrigger(FlyoutTrigger::Click);
            popup_->SetPlacement(FlyoutPlacement::Bottom);
            popup_->SetAlignment(FlyoutAlignment::Start);
            popup_->SetPadding(14.0f, 14.0f, 14.0f, 14.0f);
            popup_->SetMinSize(300.0f, 286.0f);
            popup_->SetMaxSize(350.0f, 360.0f);
            popup_->SetCornerRadius(12.0f);
            popup_->SetShadow(true);
            display_->SetFlyout(popup_);
            popup_->Closed.connect([this] { FinishViewTransition(); });
            Connect(display_->Clicked, [this] { SyncView(true); });
            Connect(previous_->Clicked, [this] { Step(-1); });
            Connect(next_->Clicked, [this] { Step(1); });
            Connect(header_->Clicked, [this] {
                if (mode_ == ViewMode::Years) {
                    ShowYearInput();
                    return;
                }
                if (mode_ == ViewMode::Days) {
                    mode_ = ViewMode::Months;
                }
                else if (mode_ == ViewMode::Months) {
                    yearPageStart_ = min((viewYear_ / 12) * 12, 9988);
                    mode_ = ViewMode::Years;
                }
                Render(true, 1, 0.0f, 0.0f, 1.16f);
            });

            SYSTEMTIME now{};
            GetLocalTime(&now);
            SetDate(now.wYear, now.wMonth, now.wDay, false);
        }
        SYSTEMTIME GetDate() const { return date_; }
        bool SetDateLimits(int minYear, int minMonth, int minDay,
                           int maxYear, int maxMonth, int maxDay) {
            minYear = clamp(minYear, 1, 9999); minMonth = clamp(minMonth, 1, 12);
            minDay = clamp(minDay, 1, Days(minYear, minMonth));
            maxYear = clamp(maxYear, 1, 9999); maxMonth = clamp(maxMonth, 1, 12);
            maxDay = clamp(maxDay, 1, Days(maxYear, maxMonth));
            if (DateKey(minYear, minMonth, minDay) >
                DateKey(maxYear, maxMonth, maxDay)) return false;
            minDate_.wYear = (WORD)minYear;
            minDate_.wMonth = (WORD)minMonth;
            minDate_.wDay = (WORD)minDay;
            maxDate_.wYear = (WORD)maxYear;
            maxDate_.wMonth = (WORD)maxMonth;
            maxDate_.wDay = (WORD)maxDay;
            limitsEnabled_ = true;
            int year = date_.wYear, month = date_.wMonth, day = date_.wDay;
            NormalizePrecision(year, month, day);
            SetDate(year, month, day);
            return true;
        }
        bool SetMinDate(int year, int month = 1, int day = 1) {
            return SetDateLimits(year, month, day,
                limitsEnabled_ ? maxDate_.wYear : 9999,
                limitsEnabled_ ? maxDate_.wMonth : 12,
                limitsEnabled_ ? maxDate_.wDay : 31);
        }
        bool SetMaxDate(int year, int month = 12, int day = 31) {
            return SetDateLimits(limitsEnabled_ ? minDate_.wYear : 1,
                limitsEnabled_ ? minDate_.wMonth : 1,
                limitsEnabled_ ? minDate_.wDay : 1,
                year, month, day);
        }
        void ClearDateLimits() {
            limitsEnabled_ = false;
            if (popup_->IsOpen()) SyncView(false);
        }
        bool HasDateLimits() const { return limitsEnabled_; }
        SYSTEMTIME GetMinDate() const { return minDate_; }
        SYSTEMTIME GetMaxDate() const { return maxDate_; }
        void SetSelectionPrecision(SelectionPrecision precision) {
            if (precision_ == precision) return;
            precision_ = precision;
            int year = date_.wYear, month = date_.wMonth, day = date_.wDay;
            NormalizePrecision(year, month, day);
            SetDate(year, month, day);
            if (!popup_->IsOpen() || !yearInputVisible_) SyncView(false);
        }
        SelectionPrecision GetSelectionPrecision() const { return precision_; }
        void SetDate(int year, int month, int day, bool notify = true) {
            year = clamp(year, 1, 9999);
            month = clamp(month, 1, 12);
            day = clamp(day, 1, Days(year, month));
            NormalizePrecision(year, month, day);
            auto life = lifetime_;
            const uint64_t revision = ++revision_;
            if (!life->alive.load() || revision != revision_) return;
            display_->SetText(DisplayText({ (WORD)year, (WORD)month, 0, (WORD)day }));
            display_->SetAccessibleName(L"选择日期 " + DisplayText(
                { (WORD)year, (WORD)month, 0, (WORD)day }));
            if (date_.wYear == year && date_.wMonth == month && date_.wDay == day) {
                if (popup_->IsOpen()) Render();
                return;
            }
            date_.wYear = (WORD)year;
            date_.wMonth = (WORD)month;
            date_.wDay = (WORD)day;
            const int prev = year - 1;
            int ordinal = prev + prev / 4 - prev / 100 + prev / 400 + day;
            for (int m = 1; m < month; ++m) ordinal += Days(year, m);
            date_.wDayOfWeek = (WORD)(ordinal % 7);
            if (popup_->IsOpen()) SyncView();
            if (notify) DateChanged.Fire(date_);
        }
        ViewMode GetViewMode() const { return mode_; }
        std::wstring GetHeaderText() const { return header_->GetText(); }
        void ShowMonthView() {
            if (!popup_->IsOpen()) {
                viewYear_ = date_.wYear;
                viewMonth_ = date_.wMonth;
            }
            mode_ = ViewMode::Months;
            Render(true, 1, 0.0f, 0.0f, 1.16f);
        }
        void ShowYearView() {
            if (!popup_->IsOpen()) {
                viewYear_ = date_.wYear;
                viewMonth_ = date_.wMonth;
            }
            yearPageStart_ = min((viewYear_ / 12) * 12, 9988);
            mode_ = ViewMode::Years;
            Render(true, 1, 0.0f, 0.0f, 1.16f);
        }
        void SetViewAnimationDuration(float seconds) {
            viewAnimationDuration_ = clamp(seconds, 0.0f, 2.0f);
            if (viewAnimationDuration_ <= 0.001f) {
                slideFromSnapshot_ = false;
                viewAnimationActive_ = false;
                viewAnimationProgress_ = 1.0f;
                transitionFromMode_ = mode_;
                displayedMode_ = mode_;
                yearInputVisible_ = false;
                daysGrid_->SetVisible(mode_ == ViewMode::Days);
                monthsGrid_->SetVisible(mode_ == ViewMode::Months);
                yearsGrid_->SetVisible(mode_ == ViewMode::Years);
                yearInputGrid_->SetVisible(false);
                SetYearInputHitTest(false);
                if (snapshotGrid_->GetParent() == body_.get())
                    body_->RemoveChild(snapshotGrid_);
                ApplyViewAlpha(1.0f);
            }
        }
        float GetViewAnimationDuration() const { return viewAnimationDuration_; }
        bool IsViewAnimating() const { return viewAnimationActive_; }
        bool ShowPopup() { SyncView(true); return popup_->ShowInteractive(); }
        void HidePopup() {
            FinishViewTransition();
            popup_->Hide();
        }
        bool IsPopupOpen() const { return popup_->IsOpen(); }
        std::shared_ptr<Flyout> GetPopup() const { return popup_; }
    };

    class TimePicker : public RowBox {
    public:
        enum class SelectionPrecision { Hour, Minute, Second };
    private:
        std::shared_ptr<Button> display_ = std::make_shared<Button>();
        std::shared_ptr<Flyout> popup_ = std::make_shared<Flyout>();
        std::shared_ptr<NumberBox> hours_ = detail::IntegerField(L"Hour", 0, 23, 62.0f);
        std::shared_ptr<NumberBox> minutes_ = detail::IntegerField(L"Minute", 0, 59, 62.0f);
        std::shared_ptr<NumberBox> seconds_ = detail::IntegerField(L"Second", 0, 59, 62.0f);
        std::shared_ptr<Label> preview_ = std::make_shared<Label>();
        std::shared_ptr<Button> apply_ = std::make_shared<Button>(L"应用");
        std::shared_ptr<GridLayout> fields_ = std::make_shared<GridLayout>();
        std::shared_ptr<ColumnBox> fieldColumns_[3];
        SYSTEMTIME time_{};
        SYSTEMTIME minTime_{};
        SYSTEMTIME maxTime_{};
        bool limitsEnabled_ = false;
        SelectionPrecision precision_ = SelectionPrecision::Second;
        uint64_t revision_ = 0;
        bool syncing_ = false;

        std::wstring Format(int hour, int minute, int second) const {
            wchar_t text[16]{};
            if (precision_ == SelectionPrecision::Hour)
                swprintf_s(text, L"%02d时", hour);
            else if (precision_ == SelectionPrecision::Minute)
                swprintf_s(text, L"%02d:%02d", hour, minute);
            else
                swprintf_s(text, L"%02d:%02d:%02d", hour, minute, second);
            return text;
        }
        static int TimeKey(int hour, int minute, int second) {
            return hour * 3600 + minute * 60 + second;
        }
        void NormalizePrecision(int& hour, int& minute, int& second) const {
            if (precision_ == SelectionPrecision::Hour) {
                minute = 0;
                second = 0;
            }
            else if (precision_ == SelectionPrecision::Minute) {
                second = 0;
            }
            if (limitsEnabled_) {
                const int key = TimeKey(hour, minute, second);
                if (key < TimeKey(minTime_.wHour, minTime_.wMinute, minTime_.wSecond)) {
                    hour = minTime_.wHour;
                    minute = minTime_.wMinute;
                    second = minTime_.wSecond;
                }
                else if (key > TimeKey(maxTime_.wHour, maxTime_.wMinute, maxTime_.wSecond)) {
                    hour = maxTime_.wHour;
                    minute = maxTime_.wMinute;
                    second = maxTime_.wSecond;
                }
            }
        }
        bool InTimeLimits(int hour, int minute, int second) const {
            if (!limitsEnabled_) return true;
            const int key = TimeKey(hour, minute, second);
            return key >= TimeKey(minTime_.wHour, minTime_.wMinute, minTime_.wSecond) &&
                key <= TimeKey(maxTime_.wHour, maxTime_.wMinute, maxTime_.wSecond);
        }
        bool InTimeLimitsAtPrecision(int hour, int minute, int second) const {
            if (!limitsEnabled_) return true;
            if (precision_ == SelectionPrecision::Hour)
                return hour >= minTime_.wHour && hour <= maxTime_.wHour;
            if (precision_ == SelectionPrecision::Minute) {
                const int value = hour * 60 + minute;
                return value >= minTime_.wHour * 60 + minTime_.wMinute &&
                    value <= maxTime_.wHour * 60 + maxTime_.wMinute;
            }
            return InTimeLimits(hour, minute, second);
        }
        void UpdateFieldVisibility() {
            const int count = precision_ == SelectionPrecision::Hour ? 1
                : precision_ == SelectionPrecision::Minute ? 2 : 3;
            for (int index = 0; index < 3; ++index) {
                if (fieldColumns_[index]) fieldColumns_[index]->SetVisible(index < count);
                fields_->SetColumnStretch(index, index < count ? 1.0f : 0.0f);
            }
            fields_->InvalidateLayout();
        }
        static bool ReadInteger(const std::shared_ptr<NumberBox>& field,
                                int low, int high, int& result) {
            const std::wstring text = field->GetTextBox()->GetText();
            size_t i = (!text.empty() && (text[0] == L'+' || text[0] == L'-')) ? 1 : 0;
            if (i == text.size()) return false;
            for (size_t index = i; index < text.size(); ++index)
                if (text[index] < L'0' || text[index] > L'9') return false;
            wchar_t* end = nullptr;
            const long value = wcstol(text.c_str(), &end, 10);
            if (!end || end != text.c_str() + text.size() || value < low || value > high)
                return false;
            result = (int)value;
            return true;
        }
        void UpdateDraftState() {
            UpdateFieldVisibility();
            int hour = 0, minute = 0, second = 0;
            const bool hourValid = ReadInteger(hours_, 0, 23, hour);
            const bool minuteValid = precision_ == SelectionPrecision::Hour ||
                ReadInteger(minutes_, 0, 59, minute);
            const bool secondValid = precision_ != SelectionPrecision::Second ||
                ReadInteger(seconds_, 0, 59, second);
            if (precision_ == SelectionPrecision::Hour) { minute = 0; second = 0; }
            else if (precision_ == SelectionPrecision::Minute) second = 0;
            const bool syntaxValid = hourValid && minuteValid && secondValid;
            bool limitValid = syntaxValid &&
                InTimeLimitsAtPrecision(hour, minute, second);
            bool hourError = !hourValid;
            bool minuteError = !minuteValid;
            bool secondError = !secondValid;
            if (syntaxValid && !limitValid) {
                if (precision_ == SelectionPrecision::Hour) {
                    hourError = true;
                }
                else if (precision_ == SelectionPrecision::Minute) {
                    if (hour == minTime_.wHour && minute < minTime_.wMinute) minuteError = true;
                    else if (hour == maxTime_.wHour && minute > maxTime_.wMinute) minuteError = true;
                    else hourError = true;
                }
                else if (hour == minTime_.wHour && minute == minTime_.wMinute &&
                         second < minTime_.wSecond) secondError = true;
                else if (hour == maxTime_.wHour && minute == maxTime_.wMinute &&
                         second > maxTime_.wSecond) secondError = true;
                else if (hour == minTime_.wHour && minute < minTime_.wMinute) minuteError = true;
                else if (hour == maxTime_.wHour && minute > maxTime_.wMinute) minuteError = true;
                else hourError = true;
            }
            hours_->SetError(hourError);
            minutes_->SetError(minuteError);
            seconds_->SetError(secondError);
            const bool valid = syntaxValid && limitValid;
            const Theme& theme = ThemeManager::AppTheme();
            if (valid) {
                const std::wstring text = Format(hour, minute, second);
                preview_->SetText(text);
                preview_->SetAccessibleName(L"时间预览 " + text);
                preview_->SetTextColor(theme.Get(ThemeRole::Text));
            }
            else {
                preview_->SetText(L"无效时间");
                preview_->SetAccessibleName(L"时间无效");
                preview_->SetTextColor(theme.Get(ThemeRole::Danger));
            }
            apply_->SetEnabled(valid);
        }
        void SyncDraft() {
            syncing_ = true;
            hours_->SetValue(time_.wHour, false);
            minutes_->SetValue(time_.wMinute, false);
            seconds_->SetValue(time_.wSecond, false);
            syncing_ = false;
            UpdateDraftState();
        }
        void ClosePopup() { popup_->Hide(); }
        bool CommitDraft() {
            int hour = 0, minute = 0, second = 0;
            if (!ReadInteger(hours_, 0, 23, hour) ||
                (precision_ != SelectionPrecision::Hour &&
                    !ReadInteger(minutes_, 0, 59, minute)) ||
                (precision_ == SelectionPrecision::Second &&
                    !ReadInteger(seconds_, 0, 59, second))) {
                UpdateDraftState();
                return false;
            }
            if (precision_ == SelectionPrecision::Hour) { minute = 0; second = 0; }
            else if (precision_ == SelectionPrecision::Minute) second = 0;
            if (!InTimeLimitsAtPrecision(hour, minute, second)) {
                UpdateDraftState();
                return false;
            }
            SetTime(hour, minute, second, true);
            ClosePopup();
            return true;
        }
    public:
        ZSignal<SYSTEMTIME> TimeChanged;
        TimePicker() {
            minTime_.wHour = 0; minTime_.wMinute = 0; minTime_.wSecond = 0;
            maxTime_.wHour = 23; maxTime_.wMinute = 59; maxTime_.wSecond = 59;
            SetSpacing(6.0f);
            SetHeight(38.0f);
            display_->SetWidth(132.0f);
            display_->SetHeight(36.0f);
            display_->SetAutoSizeToText(false);
            display_->SetIcon(Icon::Clock, 16.0f);
            display_->SetAccessibleName(L"选择时间");
            display_->SetToolTip(L"打开时间预览");
            AddChild(display_);

            auto body = std::make_shared<ColumnBox>();
            body->SetFillWidth(true);
            body->SetSpacing(10.0f);
            preview_->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
            preview_->SetHeight(38.0f);
            preview_->SetFontSize(24.0f);
            preview_->SetFontWeight(DWRITE_FONT_WEIGHT_SEMI_BOLD);
            preview_->SetAutomationId(L"TimePicker.Preview");
            body->AddChild(preview_);
            fields_->SetColumnCount(3);
            fields_->SetRowCount(1);
            fields_->SetSpacing(8.0f, 0.0f);
            for (int col = 0; col < 3; ++col) fields_->SetColumnStretch(col, 1.0f);
            const wchar_t* captions[] = { L"时", L"分", L"秒" };
            const std::shared_ptr<NumberBox> boxes[] = { hours_, minutes_, seconds_ };
            for (int i = 0; i < 3; ++i) {
                auto column = std::make_shared<ColumnBox>();
                fieldColumns_[i] = column;
                column->SetSpacing(3.0f);
                column->SetFillWidth(true);
                auto caption = std::make_shared<Label>(captions[i]);
                caption->SetAlignment(Label::HAlign::Center, Label::VAlign::Center);
                caption->SetHeight(18.0f);
                column->AddChild(caption);
                boxes[i]->SetWidth(0.0f);
                boxes[i]->SetFillWidth(true);
                boxes[i]->SetHeight(36.0f);
                column->AddChild(boxes[i]);
                fields_->AddChild(column, 0, i, 1, 1);
                Connect(boxes[i]->ValueChanged, [this](double) {
                    if (!syncing_) UpdateDraftState();
                });
                boxes[i]->TextChanged.connect([this](const std::wstring&) {
                    if (!syncing_) UpdateDraftState();
                });
            }
            body->AddChild(fields_);
            auto actions = std::make_shared<GridLayout>();
            actions->SetColumnCount(3);
            actions->SetRowCount(1);
            actions->SetSpacing(8.0f, 0.0f);
            for (int col = 0; col < 3; ++col) actions->SetColumnStretch(col, 1.0f);
            auto now = std::make_shared<Button>(L"现在");
            auto cancel = std::make_shared<Button>(L"取消");
            const Theme& theme = ThemeManager::AppTheme();
            Color neutral = theme.Get(ThemeRole::Control);
            neutral.a = 0.55f;
            Color neutralHover = theme.Get(ThemeRole::ControlHover);
            neutralHover.a = 0.72f;
            Color neutralPressed = theme.Get(ThemeRole::ControlPressed);
            neutralPressed.a = 0.88f;
            for (auto button : { now, cancel }) {
                button->SetColors(neutral, neutralHover, neutralPressed);
                button->SetTextColor(theme.Get(ThemeRole::Text));
            }
            apply_->SetColors(theme.Get(ThemeRole::Accent),
                theme.Get(ThemeRole::AccentHover),
                theme.Get(ThemeRole::AccentPressed));
            apply_->SetTextColor(theme.Get(ThemeRole::TextOnAccent));
            int actionColumn = 0;
            for (auto button : { now, cancel, apply_ }) {
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetHeight(34.0f);
                button->SetAutoSizeToText(false);
                actions->AddChild(button, 0, actionColumn++, 1, 1);
            }
            body->AddChild(actions);

            popup_->SetContent(body);
            popup_->SetTrigger(FlyoutTrigger::Click);
            popup_->SetPlacement(FlyoutPlacement::Bottom);
            popup_->SetAlignment(FlyoutAlignment::Start);
            popup_->SetPadding(14.0f, 14.0f, 14.0f, 14.0f);
            popup_->SetMinSize(320.0f, 210.0f);
            popup_->SetMaxSize(380.0f, 270.0f);
            popup_->SetCornerRadius(10.0f);
            popup_->SetShadow(true);
            display_->SetFlyout(popup_);
            Connect(display_->Clicked, [this] { SyncDraft(); });
            Connect(now->Clicked, [this] {
                SYSTEMTIME current{};
                GetLocalTime(&current);
                SetTime(current.wHour, current.wMinute, current.wSecond, true);
                ClosePopup();
            });
            Connect(cancel->Clicked, [this] { ClosePopup(); });
            Connect(apply_->Clicked, [this] { CommitDraft(); });

            SYSTEMTIME current{};
            GetLocalTime(&current);
            SetTime(current.wHour, current.wMinute, current.wSecond, false);
        }
        void SetTime(int hour, int minute, int second = 0, bool notify = true) {
            hour = clamp(hour, 0, 23);
            minute = clamp(minute, 0, 59);
            second = clamp(second, 0, 59);
            NormalizePrecision(hour, minute, second);
            auto life = lifetime_;
            const uint64_t revision = ++revision_;
            hours_->SetValue(hour, false);
            if (!life->alive.load() || revision != revision_) return;
            minutes_->SetValue(minute, false);
            if (!life->alive.load() || revision != revision_) return;
            seconds_->SetValue(second, false);
            if (!life->alive.load() || revision != revision_) return;
            display_->SetText(Format(hour, minute, second));
            display_->SetAccessibleName(L"选择时间 " + Format(hour, minute, second));
            UpdateDraftState();
            if (time_.wHour == hour && time_.wMinute == minute && time_.wSecond == second) return;
            time_.wHour = (WORD)hour;
            time_.wMinute = (WORD)minute;
            time_.wSecond = (WORD)second;
            if (notify) TimeChanged.Fire(time_);
        }
        SYSTEMTIME GetTime() const { return time_; }
        bool SetTimeLimits(int minHour, int minMinute, int minSecond,
                           int maxHour, int maxMinute, int maxSecond) {
            minHour = clamp(minHour, 0, 23); minMinute = clamp(minMinute, 0, 59);
            minSecond = clamp(minSecond, 0, 59);
            maxHour = clamp(maxHour, 0, 23); maxMinute = clamp(maxMinute, 0, 59);
            maxSecond = clamp(maxSecond, 0, 59);
            if (TimeKey(minHour, minMinute, minSecond) >
                TimeKey(maxHour, maxMinute, maxSecond)) return false;
            minTime_.wHour = (WORD)minHour; minTime_.wMinute = (WORD)minMinute;
            minTime_.wSecond = (WORD)minSecond;
            maxTime_.wHour = (WORD)maxHour; maxTime_.wMinute = (WORD)maxMinute;
            maxTime_.wSecond = (WORD)maxSecond;
            limitsEnabled_ = true;
            int hour = time_.wHour, minute = time_.wMinute, second = time_.wSecond;
            NormalizePrecision(hour, minute, second);
            SetTime(hour, minute, second);
            UpdateDraftState();
            return true;
        }
        bool SetMinTime(int hour, int minute = 0, int second = 0) {
            return SetTimeLimits(hour, minute, second,
                limitsEnabled_ ? maxTime_.wHour : 23,
                limitsEnabled_ ? maxTime_.wMinute : 59,
                limitsEnabled_ ? maxTime_.wSecond : 59);
        }
        bool SetMaxTime(int hour, int minute = 59, int second = 59) {
            return SetTimeLimits(limitsEnabled_ ? minTime_.wHour : 0,
                limitsEnabled_ ? minTime_.wMinute : 0,
                limitsEnabled_ ? minTime_.wSecond : 0,
                hour, minute, second);
        }
        void ClearTimeLimits() {
            limitsEnabled_ = false;
            UpdateDraftState();
        }
        bool HasTimeLimits() const { return limitsEnabled_; }
        SYSTEMTIME GetMinTime() const { return minTime_; }
        SYSTEMTIME GetMaxTime() const { return maxTime_; }
        void SetSelectionPrecision(SelectionPrecision precision) {
            if (precision_ == precision) return;
            precision_ = precision;
            int hour = time_.wHour, minute = time_.wMinute, second = time_.wSecond;
            NormalizePrecision(hour, minute, second);
            SetTime(hour, minute, second);
            UpdateDraftState();
        }
        SelectionPrecision GetSelectionPrecision() const { return precision_; }
        std::wstring GetPreviewText() const { return preview_->GetText(); }
        bool IsDraftValid() const { return apply_ && apply_->IsEnabled(); }
        bool ShowPopup() { SyncDraft(); return popup_->ShowInteractive(); }
        void HidePopup() { popup_->Hide(); }
        bool IsPopupOpen() const { return popup_->IsOpen(); }
        std::shared_ptr<Flyout> GetPopup() const { return popup_; }
    };

    class DateTimePicker : public RowBox {
        std::shared_ptr<DatePicker> date_ = std::make_shared<DatePicker>();
        std::shared_ptr<TimePicker> time_ = std::make_shared<TimePicker>();
        SYSTEMTIME value_{};
        uint64_t revision_ = 0;
        void CommitValue() {
            auto date = date_->GetDate();
            const auto time = time_->GetTime();
            if (date.wYear == value_.wYear && date.wMonth == value_.wMonth &&
                date.wDay == value_.wDay && time.wHour == value_.wHour &&
                time.wMinute == value_.wMinute && time.wSecond == value_.wSecond)
                return;
            date.wHour = time.wHour;
            date.wMinute = time.wMinute;
            date.wSecond = time.wSecond;
            value_ = date;
            ValueChanged.Fire(value_);
        }
    public:
        ZSignal<SYSTEMTIME> ValueChanged;
        DateTimePicker() {
            SetSpacing(12.0f);
            AddChild(date_);
            AddChild(time_);
            SYSTEMTIME now{};
            GetLocalTime(&now);
            SetValue(now);
            auto changed = [this](SYSTEMTIME) {
                ++revision_;
                CommitValue();
            };
            Connect(date_->DateChanged, changed);
            Connect(time_->TimeChanged, changed);
        }
        void SetValue(SYSTEMTIME value) {
            auto life = lifetime_;
            const uint64_t revision = ++revision_;
            date_->SetDate(value.wYear, value.wMonth, value.wDay, false);
            if (!life->alive.load() || revision != revision_) return;
            time_->SetTime(value.wHour, value.wMinute, value.wSecond, false);
            if (life->alive.load() && revision == revision_) CommitValue();
        }
        SYSTEMTIME GetValue() const { return value_; }
    };

    class DateRangePicker : public ColumnBox {
        std::shared_ptr<DatePicker> from_ = std::make_shared<DatePicker>();
        std::shared_ptr<DatePicker> to_ = std::make_shared<DatePicker>();
        SYSTEMTIME first_{}, last_{};
        uint64_t revision_ = 0;
        bool notifying_ = false, reportingInvalid_ = false;
        static bool Valid(SYSTEMTIME t) {
            return t.wYear > 0 && t.wYear <= 9999 && t.wDay > 0 &&
                t.wDay <= DatePicker::Days(t.wYear, t.wMonth);
        }
        static int Key(SYSTEMTIME t) {
            return t.wYear * 10000 + t.wMonth * 100 + t.wDay;
        }
    public:
        ZSignal<SYSTEMTIME, SYSTEMTIME> RangeChanged;
        ZSignal<> InvalidRange;
        DateRangePicker() {
            AddChild(from_);
            AddChild(to_);
            first_ = from_->GetDate();
            last_ = to_->GetDate();
            auto changed = [this](SYSTEMTIME) { SetRange(from_->GetDate(), to_->GetDate()); };
            Connect(from_->DateChanged, changed);
            Connect(to_->DateChanged, changed);
        }
        std::pair<SYSTEMTIME, SYSTEMTIME> GetRange() const { return { first_, last_ }; }
        bool SetRange(SYSTEMTIME start, SYSTEMTIME end) {
            const bool ok = Valid(start) && Valid(end) && Key(start) <= Key(end);
            if (!ok) {
                start = first_;
                end = last_;
            }
            auto life = lifetime_;
            const uint64_t revision = ++revision_;
            from_->SetDate(start.wYear, start.wMonth, start.wDay, false);
            if (!life->alive.load() || revision != revision_) return ok;
            to_->SetDate(end.wYear, end.wMonth, end.wDay, false);
            if (!life->alive.load() || revision != revision_) return ok;
            if (ok) {
                if (notifying_ && Key(first_) == Key(start) && Key(last_) == Key(end)) return true;
                first_ = from_->GetDate();
                last_ = to_->GetDate();
            }
            else if (reportingInvalid_) return false;
            bool& active = ok ? notifying_ : reportingInvalid_;
            struct Guard {
                bool& flag;
                bool previous;
                std::shared_ptr<UIElement::LifetimeState> state;
                ~Guard() { if (state->alive.load()) flag = previous; }
            } guard{ active, std::exchange(active, true), life };
            if (ok) RangeChanged.Fire(first_, last_);
            else InvalidRange.Fire();
            return ok;
        }
    };

    class Calendar : public ColumnBox {
        std::shared_ptr<DatePicker> date_ = std::make_shared<DatePicker>();
        std::vector<std::shared_ptr<Button>> cells_;
        int offset_ = 0;
        void Refresh() {
            const auto t = date_->GetDate();
            offset_ = (t.wDayOfWeek + 7 - ((t.wDay - 1) % 7)) % 7;
            for (int i = 0; i < 42; ++i) {
                const int day = i - offset_ + 1;
                const bool valid = day > 0 && day <= DatePicker::Days(t.wYear, t.wMonth);
                cells_[(size_t)i]->SetEnabled(valid);
                cells_[(size_t)i]->SetText(valid ? std::to_wstring(day) : L"");
                cells_[(size_t)i]->SetChecked(day == t.wDay);
            }
        }
    public:
        ZSignal<SYSTEMTIME> DateChanged;
        Calendar() {
            AddChild(date_);
            auto grid = std::make_shared<GridLayout>();
            grid->SetColumnCount(7);
            grid->SetRowCount(6);
            for (int i = 0; i < 42; ++i) {
                auto button = std::make_shared<Button>();
                button->SetWidth(0.0f);
                button->SetFillWidth(true);
                button->SetCheckable(true);
                button->SetHeight(32.0f);
                Connect(button->Clicked, [this, i] {
                    const auto t = GetDate();
                    const int day = i - offset_ + 1;
                    if (day == t.wDay) cells_[(size_t)i]->SetChecked(true);
                    else if (day >= 1 && day <= DatePicker::Days(t.wYear, t.wMonth))
                        SetDate(t.wYear, t.wMonth, day);
                });
                cells_.push_back(button);
                grid->AddChild(button, i / 7, i % 7, 1, 1);
            }
            AddChild(grid);
            Connect(date_->DateChanged, [this](SYSTEMTIME t) {
                Refresh();
                DateChanged.Fire(t);
            });
            Refresh();
        }
        SYSTEMTIME GetDate() const { return date_->GetDate(); }
        void SetDate(int year, int month, int day) { date_->SetDate(year, month, day); }
    };


} // namespace ZufyUI
