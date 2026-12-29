#include <cassert>
#include <cmath>
#include "wheel_demo/model.hpp"

int main() {
  wheel_demo::Model m;
  m.command = {10.0, -5.0, 0.0, 2.0};
  m.read(0.004);
  assert(m.velocity[0] == 0.0);
  m.write();
  m.command[0] = 20.0;
  m.read(0.004);
  assert(m.velocity[0] == 10.0);
  assert(std::abs(m.position[0] - 0.04) < 1e-12);
  assert(std::abs(m.position[1] + 0.02) < 1e-12);
  assert(m.position[2] == 0.0);
  assert(std::abs(m.position[3] - 0.008) < 1e-12);
  m.write();
  m.read(0.005);
  assert(std::abs(m.position[0] - 0.14) < 1e-12);
  m.stop();
  m.read(0.004);
  assert(m.velocity[0] == 0.0);
  assert(std::abs(m.position[0] - 0.14) < 1e-12);
}
