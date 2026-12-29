#pragma once
#include <array>

namespace wheel_demo {
struct Model {
  using Wheels = std::array<double, 4>;
  Wheels command{};   // 控制器想要的速度
  Wheels applied{};   // 上次 write() 锁存的速度
  Wheels velocity{};  // 本次 read() 反馈的速度
  Wheels position{};  // 累计角度

  void write() { applied = command; }

  void read(double dt) {
    velocity = applied;
    for (std::size_t i = 0; i < position.size(); ++i) {
      position[i] += velocity[i] * dt;
    }
  }

  void stop() {
    command.fill(0.0);
    applied.fill(0.0);
    velocity.fill(0.0);
  }
};
}  // namespace wheel_demo
