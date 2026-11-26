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

`Options::blurFraction` sets the blur standard deviation (σ) as a fraction of the shorter tile side. The default is 0.025, rounded to 13 pixels for a 512×512 tile.

### QML/QtQuick

Link Qt Quick and register the provider before loading QML:

```cpp
#include "IconEdgeImageProvider.h"

engine.addImageProvider("edge-extended", new IconEdgeImageProvider("/path/to/icons"));
```

```qml
Image { source: "image://edge-extended/steam.png" }
```

## Algorithm

1. Scale the icon to the tile size with `Qt::SmoothTransformation`. Qt may use premultiplied alpha internally.
2. Fill pixels with alpha ≤ 128 from the nearest pixel with alpha > 128, using chamfer distance.
3. Blur the fill with the Young–van Vliet recursive Gaussian filter and Triggs–Sdika boundary conditions.
4. Composite the sharp icon over the fill.

## Notes

The renderer uses `QImage` and `QPainter` and does not require OpenGL.

GPU is possible: jump flooding for the nearest-color fill, a separable shader blur, and alpha compositing via Qt Quick ShaderEffect with GLSL ES. Kept on CPU because in tasks like an icon launcher each icon is rendered once and cached, so there is no per-frame cost to recover, and the CPU path avoids a GPU dependency.

If a glyph reaches the edge of the circle, nearest-color fill pulls its color into the corner and creates a visible transition. Soften it by slightly blurring the source icon before the fill.

## References

- [G. Borgefors, *Distance transformations in digital images* (1986)](https://doi.org/10.1016/S0734-189X%2886%2980047-0)
- [I. T. Young and L. J. van Vliet, *Recursive implementation of the Gaussian filter* (1995)](https://doi.org/10.1016/0165-1684%2895%2900020-E)
- [B. Triggs and M. Sdika, *Boundary conditions for Young–van Vliet recursive filtering* (2006)](https://doi.org/10.1109/TSP.2006.871980)
