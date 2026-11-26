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

`Options::blurFraction` задаёт стандартное отклонение (σ) размытия как долю короткой стороны плитки. По умолчанию 0.025: для 512×512 это 13 пикселей после округления.

### QML/QtQuick

Подключите провайдер изображений из Qt Quick и зарегистрируйте его до загрузки QML:

```cpp
#include "IconEdgeImageProvider.h"

engine.addImageProvider("edge-extended", new IconEdgeImageProvider("/path/to/icons"));
```

```qml
Image { source: "image://edge-extended/steam.png" }
```

## Алгоритм

1. Масштабируем иконку до размера плитки через `Qt::SmoothTransformation`; Qt может использовать внутри преумноженную альфу.
2. Заполняем пиксели с альфой ≤ 128 цветом ближайшего пикселя с альфой > 128 по chamfer-расстоянию.
3. Размываем заливку рекурсивным фильтром Гаусса Янга и ван Влита, с граничными условиями Триггса и Шдики.
4. Накладываем чёткую иконку поверх заливки.

## Замечания

Для обработки достаточно `QImage` и `QPainter`; OpenGL не нужен.

Можно и на GPU: jump flooding для заливки ближайшим цветом, размытие в шейдере и альфа-наложение через Qt Quick ShaderEffect с GLSL ES. Оставлено на CPU, потому что в задачах вроде лаунчера иконка считается один раз и кешируется, покадровой работы нет, а CPU-путь не зависит от графического драйвера.

Если глиф доходит до края круга, заливка ближайшим цветом тянет его цвет в угол и появляется заметный переход. Смягчается лёгким размытием исходной иконки перед заливкой.

## Ссылки

- [G. Borgefors, *Distance transformations in digital images* (1986)](https://doi.org/10.1016/S0734-189X%2886%2980047-0)
- [I. T. Young and L. J. van Vliet, *Recursive implementation of the Gaussian filter* (1995)](https://doi.org/10.1016/0165-1684%2895%2900020-E)
- [B. Triggs and M. Sdika, *Boundary conditions for Young–van Vliet recursive filtering* (2006)](https://doi.org/10.1109/TSP.2006.871980)
