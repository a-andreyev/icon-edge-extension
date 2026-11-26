# Продление краёв иконки

[EN](README.md) | RU

Заполняет прозрачные углы иконки её же цветами. Без видимых углов и кружка. Одинаково для кругов и многоцветных градиентов.

## Превью

| До | После |
|---|---|
| ![Иконка Steam](screenshots/steam.png) | ![С продлёнными краями](screenshots/steam-edge-extended-example.png) |

## Применение

### C++/Qt

```cpp
#include "IconEdgeExtension.h"

QImage tile = IconEdgeExtension::render(QImage("icon.png"), QSize(96, 96));
// закешировать результат в QPixmap и рисовать как обычную иконку
```

`Options::blurFraction` задаёт радиус размытия заливки как долю плитки, по умолчанию 0.025 (13px на 512px).

### QML/QtQuick

Оборачиваем в QQuickImageProvider:

```cpp
engine.addImageProvider("edge-extended", new IconEdgeImageProvider("/path/to/icons"));
```

```qml
Image { source: "image://edge-extended/steam.png" }
```

## Алгоритм

1. Масштабируем иконку до размера плитки с непреумноженной альфой (SmoothTransformation).
2. Заливка цветом ближайшего пикселя (chamfer distance transform): каждому прозрачному пикселю ставим цвет ближайшего непрозрачного.
3. Размываем заливку, 3 прохода разделимого размытия прямоугольным ядром.
4. Накладываем чёткую иконку поверх заливки.

## Замечания

Не переводить в преумноженную альфу, это сдвигает цвета на кромке.

Масштабировать только билинейно (Qt::SmoothTransformation или PIL BILINEAR). LANCZOS и бикубический фильтр дают белый ореол по кромке.

Работает на QImage/QPainter без OpenGL, одинаково на Linux BSP и Android BSP.

Можно и на GPU: jump flooding для заливки ближайшим цветом, размытие в шейдере и альфа-наложение через Qt Quick ShaderEffect с GLSL ES. Оставлено на CPU, потому что в задачах вроде лаунчера иконка считается один раз и кешируется, покадровой работы нет, а CPU-путь не зависит от графического драйвера.

Если глиф доходит до края круга, заливка ближайшим цветом тянет его цвет в угол и появляется заметный переход. Смягчается лёгким размытием исходной иконки перед заливкой.

## Ссылки

Достраивание краёв (edge extension, outpainting), тот же приём, что наша заливка ближайшим цветом:

- [LumaBrowser: OutpaintCanvas.md](https://github.com/amurgola/LumaBrowser/blob/fddb7c311b8e4cc0c33627d3dce6fed5ec913429/Documentation/core/image-server/region/OutpaintCanvas.md)
- [Fooocus: modules/async_worker.py](https://github.com/lllyasviel/Fooocus/blob/main/modules/async_worker.py)
- [ComfyUI: ImagePadForOutpaint](https://docs.comfy.org/built-in-nodes/ImagePadForOutpaint)
- [Krita: plugins/tools/tool_crop/kis_tool_crop.cc](https://github.com/KDE/krita/blob/master/plugins/tools/tool_crop/kis_tool_crop.cc)

Chamfer distance transform: [ScienceDirect](https://www.sciencedirect.com/topics/engineering/distance-propagation)
