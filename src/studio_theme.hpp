#pragma once
#include "common.hpp"
namespace kg {
struct Theme {
    D2D1_COLOR_F bg{0.025f,0.028f,0.034f,1};
    D2D1_COLOR_F panel{0.055f,0.060f,0.071f,0.96f};
    D2D1_COLOR_F panel2{0.080f,0.086f,0.100f,1};
    D2D1_COLOR_F line{0.18f,0.20f,0.24f,1};
    D2D1_COLOR_F text{0.91f,0.93f,0.96f,1};
    D2D1_COLOR_F muted{0.52f,0.56f,0.62f,1};
    D2D1_COLOR_F cyan{0.12f,0.78f,0.92f,1};
    D2D1_COLOR_F violet{0.55f,0.30f,0.95f,1};
    D2D1_COLOR_F danger{0.95f,0.26f,0.36f,1};
    D2D1_COLOR_F warn{0.95f,0.69f,0.20f,1};
    D2D1_COLOR_F ok{0.24f,0.82f,0.54f,1};
};

}
