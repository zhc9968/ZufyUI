# README 图片原图

本目录保存用户提供的 **2000×1400** 完整窗口截图，字节内容保持不变，未做海报排版或顶部标题栏裁切。

- `theme-fluent.png`：默认 Fluent Provider，全控件总览页
- `theme-vendor.png`：厂商渐变 Provider，全控件总览页
- `theme-gallery.png`：Gallery Provider，全控件总览页
- `data-flyout.png`：Fluent 表格视图，姓名单元格 Flyout 已打开
- `charts-line.png`：Fluent 折线图，平滑曲线、面积填充、标记与阴影已开启

截图环境为 Windows 11、200% DPI、浅色 Windows 11 Bloom 壁纸和 Acrylic 窗口背景。
裁剪后的源图保存在正式目录 `docs/images/`：

| 原图 | 无损裁剪图（2000×1332） | README 成品 |
| --- | --- | --- |
| `theme-fluent.png` | `gallery-theme.png` | `promo-theme.zh.png` / `promo-theme.en.png` |
| `theme-vendor.png` | `gallery-theme-vendor.png` | 同上 |
| `theme-gallery.png` | `gallery-theme-gallery.png` | 同上 |
| `data-flyout.png` | `gallery-data.png` | `promo-data.zh.png` / `promo-data.en.png` |
| `charts-line.png` | `gallery-charts.png` | `promo-charts.zh.png` / `promo-charts.en.png` |

裁剪只截取 `(0, 68) - (2000, 1400)`，没有任何缩放、重采样或颜色修改；裁剪前后对应区域逐像素一致。
`tools/build_readme_media.py` 读取 `docs/images/gallery-*.png` 生成 1920×1080 的中英文 `promo-*.png`。
