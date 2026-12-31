#pragma once
#include "wheel_demo/mecanum.hpp"

namespace wheel_demo {
struct Motion { double vx{}, vy{}, wz{}; };

inline Motion forward(const Speeds & w) {
  const auto [fl, fr, rl, rr] = w;
  return {radius * (fl + fr + rl + rr) / 4,
          radius * (-fl + fr + rl - rr) / 4,
          radius * (-fl + fr - rl + rr) / (4 * lever)};
}

struct Pose {
  double x{}, y{}, yaw{};
  void step(Motion v, double dt) {
    const double h = v.wz * dt / 2;
    const double gain = dt * (std::abs(h) < 1e-8 ? 1.0 : std::sin(h) / h);
    const double c = std::cos(yaw + h), s = std::sin(yaw + h);
    x += gain * (c * v.vx - s * v.vy);
    y += gain * (s * v.vx + c * v.vy);
    yaw += 2 * h;
  }
};
}  // namespace wheel_demo
