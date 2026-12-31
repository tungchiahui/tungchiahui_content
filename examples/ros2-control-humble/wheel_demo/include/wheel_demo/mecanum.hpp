#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>

namespace wheel_demo {
using Clock = std::chrono::steady_clock;
using Speeds = std::array<double, 4>;
inline constexpr double radius = 0.0375, lever = 0.085 + 0.093;
struct TwistSample {
  double vx{}, vy{}, wz{};
  Clock::time_point received{};
};

inline Speeds targets(const TwistSample & cmd, Clock::time_point now,
                      Clock::time_point activated) {
  if (cmd.received <= activated || cmd.received > now ||
      now - cmd.received >= std::chrono::milliseconds(300)) {
    return {};
  }
  constexpr double r = radius;
  constexpr double k = lever;
  constexpr double limit = 20.0;  // rad/s, demo only
  const double x = cmd.vx, y = cmd.vy, z = k * cmd.wz;
  Speeds w{(x-y-z)/r, (x+y+z)/r, (x+y-z)/r, (x-y+z)/r};
  double peak = 0.0;
  for (double value : w) {
    if (!std::isfinite(value)) return {};
    peak = std::max(peak, std::abs(value));
  }
  if (peak > limit) {
    for (double & value : w) value *= limit / peak;
  }
  return w;
}
}  // namespace wheel_demo
