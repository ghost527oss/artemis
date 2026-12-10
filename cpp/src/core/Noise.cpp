#include "Noise.h"
#include <cmath>

namespace wc {

double noise2(double x, double y) {
    double n = 0.0;
    n += std::sin(x * 0.12 + 1.3) * std::cos(y * 0.12 + 2.1) * 1.0;
    n += std::sin(x * 0.31 + 0.5) * std::cos(y * 0.31 + 1.1) * 0.55;
    n += std::sin((x + y) * 0.18 + 4.0) * 0.45;
    n += std::fabs(std::sin(x * 0.09 + y * 0.09)) * 0.6;
    return n;
}

} // namespace wc
