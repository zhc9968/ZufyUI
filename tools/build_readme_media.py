"""Build localized README feature art from real ZufyUI captures.

The screenshots are unmodified application captures. This script composes
external backgrounds, technical typography, captions, rounded frames and
shadows. It does not redraw controls or synthesize interface states.

Requirements: Python 3.10+ with Pillow and the standard Windows fonts
Microsoft YaHei and Segoe UI.
"""
from __future__ import annotations

import re
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[1]
IMAGES = ROOT / "docs" / "images"
ICON = ROOT / "docs" / "icon.png"
W, H = 1920, 1080
LEFT_W = 700
RIGHT_X = LEFT_W + 72
RIGHT_W = W - RIGHT_X - 64
MARGIN = 64
MAX_TEXT_W = 590


def _read_project_version() -> str:
    foundation = ROOT / "src" / "include" / "ZufyUI" / "core" / "Foundation.h"
    match = re.search(
        r'ZufyUI_VERSION_STRING\s+L"([^"]+)"',
        foundation.read_text(encoding="utf-8-sig"),
    )
    if not match:
        raise RuntimeError(f"ZufyUI_VERSION_STRING not found in {foundation}")
    return match.group(1)


PROJECT_VERSION = _read_project_version()


def _font(size: int, bold: bool = False, latin: bool = False) -> ImageFont.FreeTypeFont:
    if latin:
        name = "segoeuib.ttf" if bold else "segoeui.ttf"
    else:
        name = "msyhbd.ttc" if bold else "msyh.ttc"
    path = Path(r"C:\Windows\Fonts") / name
    if path.is_file():
        return ImageFont.truetype(str(path), size)
    raise FileNotFoundError(f"Required Windows font not found: {name}")


def _hex_color(value: str) -> tuple[int, int, int]:
    value = value.lstrip("#")
    return tuple(int(value[i : i + 2], 16) for i in (0, 2, 4))


def _vertical_gradient(size: tuple[int, int], top: str, bottom: str) -> Image.Image:
    w, h = size
    top_rgb = _hex_color(top)
    bottom_rgb = _hex_color(bottom)
    out = Image.new("RGB", size)
    draw = ImageDraw.Draw(out)
    for y in range(h):
        t = y / max(1, h - 1)
        color = tuple(round(top_rgb[i] * (1 - t) + bottom_rgb[i] * t) for i in range(3))
        draw.line((0, y, w, y), fill=color)
    return out.convert("RGBA")


def _horizontal_gradient(size: tuple[int, int], left: str, right: str) -> Image.Image:
    w, h = size
    left_rgb = _hex_color(left)
    right_rgb = _hex_color(right)
    out = Image.new("RGB", size)
    draw = ImageDraw.Draw(out)
    for x in range(w):
        t = x / max(1, w - 1)
        color = tuple(round(left_rgb[i] * (1 - t) + right_rgb[i] * t) for i in range(3))
        draw.line((x, 0, x, h), fill=color)
    return out.convert("RGBA")


def _fit_size(
    draw: ImageDraw.ImageDraw,
    value: str,
    size: int,
    min_size: int,
    bold: bool,
    latin: bool,
    max_width: int,
) -> int:
    for candidate in range(size, min_size - 1, -1):
        face = _font(candidate, bold=bold, latin=latin)
        if draw.textlength(value, font=face) <= max_width:
            return candidate
    raise ValueError(f"Text does not fit {max_width}px at minimum size {min_size}: {value}")


def _draw_text(
    draw: ImageDraw.ImageDraw,
    xy: tuple[float, float],
    value: str,
    size: int,
    fill: str,
    *,
    bold: bool = False,
    latin: bool = False,
    max_width: int | None = None,
    min_size: int = 14,
) -> int:
    actual = size
    if max_width is not None:
        actual = _fit_size(draw, value, size, min_size, bold, latin, max_width)
    draw.text(xy, value, font=_font(actual, bold=bold, latin=latin), fill=fill, anchor="lt")
    return actual


def _rounded_capture(
    canvas: Image.Image,
    filename: str,
    xy: tuple[int, int],
    width: int,
    *,
    crop: tuple[int, int, int, int] | None = None,
    radius: int = 18,
    shadow_strength: int = 74,
) -> int:
    capture = Image.open(IMAGES / filename).convert("RGBA")
    if crop is not None:
        capture = capture.crop(crop)
    height = round(capture.height * width / capture.width)
    capture = capture.resize((width, height), Image.Resampling.LANCZOS)

    mask = Image.new("L", (width, height), 0)
    ImageDraw.Draw(mask).rounded_rectangle(
        (0, 0, width - 1, height - 1),
        radius=radius,
        fill=255,
    )
    capture.putalpha(mask)

    x, y = xy
    shadow = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rounded_rectangle(
        (x + 8, y + 18, x + width + 8, y + height + 18),
        radius=radius + 6,
        fill=(10, 45, 78, shadow_strength),
    )
    canvas.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(26)))
    canvas.alpha_composite(capture, (x, y))
    ImageDraw.Draw(canvas).rounded_rectangle(
        (x, y, x + width - 1, y + height - 1),
        radius=radius,
        outline=(255, 255, 255, 205),
        width=2,
    )
    return height


def _logical_icon(canvas: Image.Image, xy: tuple[int, int], size: int) -> None:
    icon = Image.open(ICON).convert("RGBA").resize((size, size), Image.Resampling.LANCZOS)
    canvas.alpha_composite(icon, xy)


THEME = {
    "light": {
        "left_top": "#fbfdff",
        "left_bottom": "#f1f8ff",
        "right_top": "#eaf5ff",
        "right_bottom": "#d8ebff",
        "border": "#b9d9f6",
        "text": "#122a3b",
        "secondary": "#486273",
        "accent": "#0078d6",
        "accent_secondary": "#2e657b",
        "rule": "#c9daeb",
        "claim": "#123f52",
        "footer": "#2b6479",
        "orb_a": (104, 178, 255, 34),
        "orb_b": (0, 120, 214, 24),
    },
    "dark": {
        "left_top": "#0d2031",
        "left_bottom": "#102b40",
        "right_top": "#123a56",
        "right_bottom": "#0b1d2c",
        "border": "#2d668c",
        "text": "#f2f8fc",
        "secondary": "#b0c9da",
        "accent": "#4cc2ff",
        "accent_secondary": "#79d5ee",
        "rule": "#31536a",
        "claim": "#e8f5fc",
        "footer": "#9cc6de",
        "orb_a": (76, 194, 255, 44),
        "orb_b": (0, 120, 214, 30),
    },
}


COPY = {
    "theme": {
        "zh": {
            "kicker": "STYLE PROVIDER  /  REAL RENDERS",
            "headline": ["同一套控件，", "三种绘制结果。"],
            "intro": [
                "StyleProvider v2 · 资源 / 模板 / 状态三层",
                "右侧是同一张全控件页面在三个 Provider 下的实际渲染。",
            ],
            "points": [
                ("默认 Fluent Design", "蓝色强调、细边框与标准浅色表面。"),
                ("厂商渐变 Provider", "按钮、输入与开关改用品牌蓝紫渐变。"),
                ("Gallery Provider", "同一控件树改用青绿色表面与深色强调。"),
            ],
            "claim": "变化发生在绘制阶段，布局、命中与动画不变。",
            "footer": "FluentStyleProvider · Vendor Gradient · Gallery Provider",
            "right_label": "STYLE PROVIDER  /  SAME PAGE, THREE PAINTS",
            "bands": [
                ("01  默认 Fluent Design", "gallery-theme.png"),
                ("02  厂商渐变 Provider", "gallery-theme-vendor.png"),
                ("03  Gallery Provider", "gallery-theme-gallery.png"),
            ],
            "footnote": f"同一 Demo 全控件页面 · 真实截图裁切 · 未合成控件外观 · v{PROJECT_VERSION}",
        },
        "en": {
            "kicker": "STYLE PROVIDER  /  REAL RENDERS",
            "headline": ["One control tree,", "three paint results."],
            "intro": [
                "StyleProvider v2 · resource / template / state layers",
                "The same full-controls page rendered under three providers.",
            ],
            "points": [
                ("Default Fluent Design", "Blue accent, fine borders and standard light surfaces."),
                ("Vendor Gradient Provider", "Buttons, inputs and switches use a blue-violet brand gradient."),
                ("Gallery Provider", "The same control tree uses teal surfaces and dark accents."),
            ],
            "claim": "Only paint changes. Layout, hit-testing and motion stay put.",
            "footer": "FluentStyleProvider · Vendor Gradient · Gallery Provider",
            "right_label": "STYLE PROVIDER  /  SAME PAGE, THREE PAINTS",
            "bands": [
                ("01  Default Fluent Design", "gallery-theme.png"),
                ("02  Vendor Gradient Provider", "gallery-theme-vendor.png"),
                ("03  Gallery Provider", "gallery-theme-gallery.png"),
            ],
            "footnote": f"One Demo controls page · real crops · controls are not composited · v{PROJECT_VERSION}",
        },
    },
    "data": {
        "zh": {
            "kicker": "DATA VIEWS  /  FLYOUT EDITING",
            "headline": ["编辑交给 Flyout，", "写回仍由调用方负责。"],
            "intro": [
                "TableView / ListView / TreeView / DataGrid",
                "实拍页面：操作按钮按职责分组，单元格编辑已打开独立 Flyout。",
            ],
            "points": [
                ("任意 UIElement 行内容", "按钮模式、懒加载 provider 与行级悬停联动。"),
                ("虚拟化与列操作", "只绘制可视行；排序、筛选、选择与列显隐。"),
                ("可替换编辑界面", "调用方提供内容与校验，并决定何时写回模型。"),
            ],
            "claim": "Flyout 是独立编辑层，不是单元格内嵌控件。",
            "footer": "ListView  ·  TableView  ·  DataGrid  ·  TreeView",
            "right_label": "DATA VIEW  /  REAL DEMO CAPTURE",
            "caption": f"TableView · 分组操作卡与已打开的姓名编辑 Flyout · v{PROJECT_VERSION}",
        },
        "en": {
            "kicker": "DATA VIEWS  /  FLYOUT EDITING",
            "headline": ["Editing lives in a Flyout.", "The caller owns write-back."],
            "intro": [
                "TableView / ListView / TreeView / DataGrid",
                "Real capture: actions are grouped by purpose and a cell editor is open.",
            ],
            "points": [
                ("Arbitrary UIElement rows", "Button mode, lazy providers and row-level hover coordination."),
                ("Virtualization and columns", "Only visible rows paint; sorting, filtering, selection and visibility stay responsive."),
                ("Replaceable editing surface", "The caller supplies content and validation, then controls model write-back."),
            ],
            "claim": "A Flyout is a separate editing layer, not an inline cell widget.",
            "footer": "ListView  ·  TableView  ·  DataGrid  ·  TreeView",
            "right_label": "DATA VIEW  /  REAL DEMO CAPTURE",
            "caption": f"TableView · grouped action cards and an open name-editing Flyout · v{PROJECT_VERSION}",
        },
    },
    "hwnd": {
        "zh": {
            "kicker": "HWNDVIEW  /  REAL WEBVIEW2 PAGES",
            "headline": ["外部 HWND 是布局成员，", "airspace 边界也写清楚。"],
            "intro": [
                "HwndView · owned 顶层宿主 + WS_CHILD",
                "同一真实 WebView2 Controller：宿主页与 Bilibili / YouTube / Google。",
            ],
            "points": [
                ("真实 Controller，不是截图", "动态 Loader、URL 导航、完成与失败状态。"),
                ("显隐、缩放与视口裁剪", "外部窗口跟随宿主；ZufyUI 内容不会盖在 WebView2 之上。"),
                ("airspace 是明确限制", "高层级遮挡与跨进程边界由调用方规划，文档单列说明。"),
            ],
            "claim": "能嵌入，也如实说明嵌入后的边界。",
            "footer": "HwndView  ·  WebView2  ·  Out-of-process HWND",
            "right_label": "NATIVE HWND  /  REAL WEBVIEW2 CONTROLLER",
            "tiles": [
                ("example.com · 宿主页", "gallery-hwnd-example.png"),
                ("Bilibili · 实际页面", "gallery-hwnd-bilibili.png"),
                ("YouTube · 实际页面", "gallery-hwnd-youtube.png"),
                ("Google · 实际页面", "gallery-hwnd-google.png"),
            ],
            "footnote": "四张均为真实运行截图；保留 HwndView 卡片、地址框、加载按钮与导航状态。",
        },
        "en": {
            "kicker": "HWNDVIEW  /  REAL WEBVIEW2 PAGES",
            "headline": ["External HWNDs are layout members.", "The airspace boundary is explicit."],
            "intro": [
                "HwndView · owned top-level host + WS_CHILD",
                "One real WebView2 Controller: host page plus Bilibili / YouTube / Google.",
            ],
            "points": [
                ("A real Controller, not a picture", "Dynamic Loader, URL navigation and completion or failure states."),
                ("Visibility, resizing and viewport clipping", "The external window follows its host; ZufyUI content cannot paint over WebView2."),
                ("Airspace is an explicit limit", "Higher-level occlusion stays a caller decision and is documented."),
            ],
            "claim": "It embeds honestly, including the boundaries that embedding creates.",
            "footer": "HwndView  ·  WebView2  ·  Out-of-process HWND",
            "right_label": "NATIVE HWND  /  REAL WEBVIEW2 CONTROLLER",
            "tiles": [
                ("example.com · host page", "gallery-hwnd-example.png"),
                ("Bilibili · live page", "gallery-hwnd-bilibili.png"),
                ("YouTube · live page", "gallery-hwnd-youtube.png"),
                ("Google · live page", "gallery-hwnd-google.png"),
            ],
            "footnote": "Four real runtime captures; each retains the HwndView card, address box, load button and navigation state.",
        },
    },
    "charts": {
        "zh": {
            "kicker": "CHARTS  /  NATIVE DIRECT2D",
            "headline": ["LineChart：平滑、面积、", "标记与阴影一起工作。"],
            "intro": [
                "BarChart / LineChart / PieChart",
                "实拍启用 Bézier 平滑、面积填充、数据点标记与控件阴影。",
            ],
            "points": [
                ("曲线与填充", "SetSmooth、SetAreaFill 与系列颜色共同绘制。"),
                ("信息层可单独开关", "图例、标记、数值标签与阴影使用真实控件渲染。"),
                ("外观由主题接管", "颜色、字体、边框与状态跟随 Theme / StyleProvider。"),
            ],
            "claim": "图表不是贴图，是输入、布局与渲染管线的一部分。",
            "footer": "BarChart  ·  LineChart  ·  PieChart",
            "right_label": "LINECHART  /  REAL DEMO CAPTURE",
            "caption": f"LineChart · 平滑曲线 / 面积填充 / 标记 / 阴影 · v{PROJECT_VERSION}",
        },
        "en": {
            "kicker": "CHARTS  /  NATIVE DIRECT2D",
            "headline": ["LineChart: smoothing, area,", "markers and shadow together."],
            "intro": [
                "BarChart / LineChart / PieChart",
                "Real capture with Bézier smoothing, area fill, markers and shadow enabled.",
            ],
            "points": [
                ("Curves and fill", "SetSmooth, SetAreaFill and series colours paint through one control."),
                ("Information layers stay optional", "Legend, markers, value labels and shadow are real control output."),
                ("Appearance follows the theme", "Colours, fonts, borders and states follow Theme / StyleProvider."),
            ],
            "claim": "Charts belong to the input, layout and paint pipeline.",
            "footer": "BarChart  ·  LineChart  ·  PieChart",
            "right_label": "LINECHART  /  REAL DEMO CAPTURE",
            "caption": f"LineChart · smoothed curves / area fill / markers / shadow · v{PROJECT_VERSION}",
        },
    },
}


SHOTS = {
    "data": ("gallery-data.png", "light"),
    "hwnd": ("gallery-hwnd.png", "dark"),
    "charts": ("gallery-charts.png", "dark"),
}


def _draw_left_panel(canvas: Image.Image, feature: str, locale: str, palette: dict) -> ImageDraw.ImageDraw:
    copy = COPY[feature][locale]
    draw = ImageDraw.Draw(canvas)

    _logical_icon(canvas, (MARGIN, 62), 76)
    draw = ImageDraw.Draw(canvas)
    _draw_text(draw, (MARGIN + 92, 76), "ZufyUI", 43, palette["text"], bold=True, latin=True)

    _draw_text(
        draw,
        (MARGIN, 198),
        copy["kicker"],
        20,
        palette["accent_secondary"],
        bold=True,
        latin=True,
        max_width=MAX_TEXT_W,
        min_size=16,
    )

    headline_sizes = [
        _fit_size(draw, line, 64, 28, True, False, MAX_TEXT_W)
        for line in copy["headline"]
    ]
    base_size = min(headline_sizes)
    line_height = base_size + 17
    y = 256
    for line in copy["headline"]:
        _draw_text(
            draw,
            (MARGIN, y),
            line,
            base_size,
            palette["text"],
            bold=True,
            max_width=MAX_TEXT_W,
        )
        y += line_height

    y += 14
    for line in copy["intro"]:
        _draw_text(
            draw,
            (MARGIN, y),
            line,
            23,
            palette["secondary"],
            max_width=MAX_TEXT_W,
            min_size=15,
        )
        y += 35

    y += 12
    draw.line((MARGIN, y, MARGIN + MAX_TEXT_W, y), fill=palette["rule"], width=2)
    y += 28

    for title, desc in copy["points"]:
        draw.ellipse((MARGIN + 3, y + 8, MARGIN + 13, y + 18), fill=palette["accent"])
        _draw_text(
            draw,
            (MARGIN + 28, y),
            title,
            23,
            palette["accent_secondary"],
            bold=True,
            max_width=MAX_TEXT_W - 28,
            min_size=18,
        )
        _draw_text(
            draw,
            (MARGIN + 28, y + 35),
            desc,
            18,
            palette["secondary"],
            max_width=MAX_TEXT_W - 28,
            min_size=14,
        )
        y += 92

    _draw_text(
        draw,
        (MARGIN, 936),
        copy["claim"],
        22,
        palette["claim"],
        bold=True,
        max_width=MAX_TEXT_W,
        min_size=15,
    )
    _draw_text(
        draw,
        (MARGIN, 1018),
        copy["footer"],
        17,
        palette["footer"],
        bold=True,
        max_width=MAX_TEXT_W,
        min_size=14,
    )
    return draw


def _render_theme(canvas: Image.Image, locale: str, palette: dict) -> None:
    copy = COPY["theme"][locale]
    draw = ImageDraw.Draw(canvas)
    _draw_text(
        draw,
        (RIGHT_X + 4, 92),
        copy["right_label"],
        21,
        palette["accent_secondary"],
        bold=True,
        latin=True,
        max_width=RIGHT_W - 8,
        min_size=16,
    )

    # Crop away window chrome and sidebar. All three bands come from the same
    # "All controls" page, so the paint changes are directly comparable.
    # Physical pixels from the native 2000x1332 capture (200% DPI).
    band_crop = (500, 604, 1980, 920)
    band_x = RIGHT_X + 4
    band_w = RIGHT_W - 8
    label_y = [142, 447, 752]
    band_y = [172, 477, 782]
    for index, (label, filename) in enumerate(copy["bands"]):
        _draw_text(
            draw,
            (band_x + 4, label_y[index]),
            label,
            21,
            palette["accent"],
            bold=True,
            max_width=band_w - 8,
            min_size=16,
        )
        _rounded_capture(
            canvas,
            filename,
            (band_x, band_y[index]),
            band_w,
            crop=band_crop,
            radius=15,
            shadow_strength=58,
        )
        draw = ImageDraw.Draw(canvas)

    _draw_text(
        draw,
        (band_x + 4, 1058),
        copy["footnote"],
        15,
        palette["footer"],
        max_width=band_w - 8,
        min_size=12,
    )


def _render_single_shot(
    canvas: Image.Image,
    feature: str,
    locale: str,
    palette: dict,
    shot_name: str,
) -> None:
    copy = COPY[feature][locale]
    draw = ImageDraw.Draw(canvas)
    shot_x = RIGHT_X + 4
    shot_y = 152
    shot_w = RIGHT_W - 8
    _draw_text(
        draw,
        (shot_x + 4, 100),
        copy["right_label"],
        21,
        palette["accent_secondary"],
        bold=True,
        latin=True,
        max_width=shot_w - 8,
        min_size=16,
    )
    shot_h = _rounded_capture(canvas, shot_name, (shot_x, shot_y), shot_w)
    draw = ImageDraw.Draw(canvas)
    caption_y = shot_y + shot_h + 24
    _draw_text(
        draw,
        (shot_x + 4, caption_y),
        copy["caption"],
        20,
        palette["accent_secondary"],
        max_width=shot_w - 8,
        min_size=15,
    )
    draw.line((shot_x + 4, 1004, shot_x + shot_w - 4, 1004), fill=palette["rule"], width=2)
    _draw_text(
        draw,
        (shot_x + 4, 1022),
        f"REAL APPLICATION CAPTURE  ·  ZufyUI v{PROJECT_VERSION}  ·  WINDOWS NATIVE",
        16,
        palette["footer"],
        bold=True,
        latin=True,
        max_width=shot_w - 8,
        min_size=13,
    )


def _render_hwnd(locale: str) -> Path:
    """Render the four native-resolution HWND captures at a legible scale.

    The earlier 1920x1080 split-poster could only give each screenshot a
    528px column, which softened fine text after the page scaled it again.
    This dedicated taller poster removes the side column and gives every
    original PNG an 880px column, retaining materially more source detail.
    """
    palette = THEME["dark"]
    copy = COPY["hwnd"][locale]
    poster_w, poster_h = 1920, 1810
    canvas = _vertical_gradient((poster_w, poster_h), palette["left_top"], palette["left_bottom"])

    ambient = Image.new("RGBA", (poster_w, poster_h), (0, 0, 0, 0))
    ad = ImageDraw.Draw(ambient)
    ad.ellipse((1240, -260, 2100, 520), fill=palette["orb_a"])
    ad.ellipse((-180, 920, 640, 1720), fill=palette["orb_b"])
    canvas.alpha_composite(ambient.filter(ImageFilter.GaussianBlur(72)))

    _logical_icon(canvas, (64, 42), 74)
    draw = ImageDraw.Draw(canvas)
    _draw_text(draw, (152, 54), "ZufyUI", 42, palette["text"], bold=True, latin=True)
    _draw_text(
        draw,
        (64, 130),
        copy["kicker"],
        20,
        palette["accent_secondary"],
        bold=True,
        latin=True,
        max_width=1792,
        min_size=16,
    )
    headline = " ".join(copy["headline"]) if locale == "en" else "".join(copy["headline"])
    _draw_text(
        draw,
        (64, 166),
        headline,
        52,
        palette["text"],
        bold=True,
        max_width=1792,
        min_size=34,
    )
    _draw_text(
        draw,
        (64, 236),
        "  ·  ".join(copy["intro"]),
        22,
        palette["secondary"],
        max_width=1792,
        min_size=16,
    )
    draw.line((64, 278, 1856, 278), fill=palette["rule"], width=2)

    tile_w = 880
    tile_gap_x = 24
    total_w = tile_w * 2 + tile_gap_x
    tile_x = (poster_w - total_w) // 2
    tile_y = (318, 1034)
    for index, (label, filename) in enumerate(copy["tiles"]):
        col = index % 2
        row = index // 2
        x = tile_x + col * (tile_w + tile_gap_x)
        y = tile_y[row]
        _draw_text(
            draw,
            (x + 4, y - 35),
            f"{index + 1:02d}  {label}",
            24,
            palette["accent"],
            bold=True,
            max_width=tile_w - 8,
            min_size=18,
        )
        _rounded_capture(
            canvas,
            filename,
            (x, y),
            tile_w,
            radius=20,
            shadow_strength=74,
        )
        draw = ImageDraw.Draw(canvas)

    _draw_text(
        draw,
        (68, 1750),
        copy["footnote"],
        18,
        palette["footer"],
        max_width=1784,
        min_size=14,
    )
    out = IMAGES / f"promo-hwnd.{locale}.png"
    canvas.convert("RGB").save(out, optimize=True)
    return out


def render(feature: str, locale: str) -> Path:
    if feature == "hwnd":
        return _render_hwnd(locale)

    scheme = "light" if feature in {"theme", "data"} else "dark"
    palette = THEME[scheme]
    canvas = _vertical_gradient((W, H), palette["left_top"], palette["left_bottom"])
    right = _horizontal_gradient(
        (W - LEFT_W, H),
        palette["right_top"],
        palette["right_bottom"],
    )
    canvas.paste(right, (LEFT_W, 0))

    ambient = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ad = ImageDraw.Draw(ambient)
    ad.ellipse((1280, -230, 2020, 510), fill=palette["orb_a"])
    ad.ellipse((LEFT_W + 20, 730, LEFT_W + 560, 1270), fill=palette["orb_b"])
    canvas.alpha_composite(ambient.filter(ImageFilter.GaussianBlur(62)))
    ImageDraw.Draw(canvas).rectangle((LEFT_W, 0, LEFT_W + 8, H), fill=palette["border"])

    _draw_left_panel(canvas, feature, locale, palette)
    if feature == "theme":
        _render_theme(canvas, locale, palette)
    else:
        _render_single_shot(canvas, feature, locale, palette, SHOTS[feature][0])

    out = IMAGES / f"promo-{feature}.{locale}.png"
    canvas.convert("RGB").save(out, optimize=True)
    return out


def main() -> None:
    for feature in ("theme", "data", "hwnd", "charts"):
        for locale in ("zh", "en"):
            path = render(feature, locale)
            print(f"created {path.relative_to(ROOT)} ({path.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
