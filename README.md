# Icon Edge Extension

EN | [RU](README.ru.md)

Fills an icon's transparent corners with its own edge colors. No visible corners or circle. Works the same for circles and multicolor gradients.

## Preview

| Before | After |
|---|---|
| ![Steam icon](screenshots/steam.png) | ![Edge-extended](screenshots/steam-edge-extended-example.png) |

## Usage

### C++/Qt

```cpp
#include "IconEdgeExtension.h"

QImage tile = IconEdgeExtension::render(QImage("icon.png"), QSize(96, 96));
// cache the result as a QPixmap and draw it like a regular icon
```

`Options::blurFraction` sets the fill blur radius as a fraction of the tile, default 0.025 (13px at 512px).

### QML/QtQuick

Wrap in a QQuickImageProvider:

```cpp
engine.addImageProvider("edge-extended", new IconEdgeImageProvider("/path/to/icons"));
```

```qml
Image { source: "image://edge-extended/steam.png" }
```

## Algorithm

1. Scale the icon to the tile size in straight alpha (SmoothTransformation).
2. Chamfer nearest-color fill: give each transparent pixel the color of the nearest opaque pixel.
3. Blur the fill, 3 passes of a separable box blur.
4. Composite the sharp icon over the fill.

## Notes

Do not convert to premultiplied alpha, it shifts the edge colors.

Scale only with bilinear filtering (Qt::SmoothTransformation or PIL BILINEAR). LANCZOS and bicubic create a white halo on edges due to ringing.

Runs on QImage/QPainter without OpenGL, so Linux BSP and Android BSP behave identically.

GPU is possible: jump flooding for the nearest-color fill, a separable shader blur, and alpha compositing via Qt Quick ShaderEffect with GLSL ES. Kept on CPU because in tasks like an icon launcher each icon is rendered once and cached, so there is no per-frame cost to recover, and the CPU path avoids a GPU dependency.

If a glyph reaches the edge of the circle, nearest-color fill pulls its color into the corner and creates a visible transition. Soften it by slightly blurring the source icon before the fill.

## References

Edge extension (outpainting), the same technique as the nearest-color fill:

- [LumaBrowser: OutpaintCanvas.md](https://github.com/amurgola/LumaBrowser/blob/fddb7c311b8e4cc0c33627d3dce6fed5ec913429/Documentation/core/image-server/region/OutpaintCanvas.md)
- [Fooocus: modules/async_worker.py](https://github.com/lllyasviel/Fooocus/blob/main/modules/async_worker.py)
- [ComfyUI: ImagePadForOutpaint](https://docs.comfy.org/built-in-nodes/ImagePadForOutpaint)
- [Krita: plugins/tools/tool_crop/kis_tool_crop.cc](https://github.com/KDE/krita/blob/master/plugins/tools/tool_crop/kis_tool_crop.cc)

Chamfer distance transform: [ScienceDirect](https://www.sciencedirect.com/topics/engineering/distance-propagation)
