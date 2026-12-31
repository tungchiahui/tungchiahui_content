#include <cassert>
#include <iostream>
#include "wheel_demo/model.hpp"
#include "wheel_demo/odometry.hpp"
using namespace wheel_demo;
void near(double x, double y) { assert(std::abs(x-y) < 1e-9); }
int main() {
  const double pi = std::acos(-1.0);
  Model m;
  auto run = [&](double x, double y, double z, int steps, double dt) {
    const auto t = Clock::now();
    m.command = targets({x,y,z,t}, t, t - std::chrono::milliseconds(1));
    m.write();
    Pose p;
    for (int i=0; i<steps; ++i) {
      m.read(dt);
      p.step(forward(m.velocity),dt);
    }
    std::cout << p.x << " " << p.y << " " << p.yaw << "\n";
    return p;
  };
  auto a=run(.375,0,0,500,.004); near(a.x,.75); near(a.y,0);
  auto b=run(0,.375,0,250,.004); near(b.x,0); near(b.y,.375);
  auto c=run(0,0,1,250,.004); near(c.x,0); near(c.y,0); near(c.yaw,1);
  auto d=run(.2,0,1,500,pi/1000); near(d.x,.2); near(d.y,.2); near(d.yaw,pi/2);
  auto e=run(.2,.1,1,1,pi/2); near(e.x,.1); near(e.y,.3);
  Pose p{0,0,pi/2}; p.step({.375,0,0},1); near(p.x,0); near(p.y,.375);
  auto v=forward({8,10,10,10}); near(v.vx,.35625); near(v.vy,.01875); near(v.wz,.01875/.178);
  std::cout << "PASS\n";
}
