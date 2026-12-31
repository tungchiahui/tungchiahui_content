#include <cassert>
#include <iostream>
#include <limits>
#include "wheel_demo/model.hpp"
#include "wheel_demo/mecanum.hpp"
using namespace wheel_demo;
using namespace std::chrono_literals;
int main() {
  const auto t = Clock::time_point{} + 1s;
  Model m;
  auto check = [&](const char * label, TwistSample cmd, int ms, Speeds expected) {
    m.command = targets(cmd, t + std::chrono::milliseconds(ms), t - 1ms);
    m.write();
    m.read(0.004);
    std::cout << label;
    for (std::size_t i = 0; i < 4; ++i) {
      assert(std::abs(m.velocity[i] - expected[i]) < 1e-8);
      std::cout << " " << m.velocity[i];
    }
    std::cout << '\n';
  };
  check("forward", {0.375,0,0,t}, 0, {10,10,10,10});
  check("left", {0,0.375,0,t}, 0, {-10,10,10,-10});
  const double v = 0.178 / 0.0375;
  check("yaw", {0,0,1,t}, 0, {-v,v,-v,v});
  check("mixed", {0.2,0.05,0.5,t}, 0, {0.061/0.0375,0.339/0.0375,0.161/0.0375,0.239/0.0375});
  check("scaled", {0.75,0.375,0,t}, 0, {20.0/3,20,20,20.0/3});
  check("299ms", {0.375,0,0,t}, 299, {10,10,10,10});
  check("300ms", {0.375,0,0,t}, 300, {});
  check("old", {0.375,0,0,t-2ms}, 0, {});
  check("invalid", {std::numeric_limits<double>::quiet_NaN(),0,0,t}, 0, {});
}
