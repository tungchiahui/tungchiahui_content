#include <iostream>
#include <iterator>
#include <string>
#include "hardware_interface/component_parser.hpp"

int main() {
  std::string xml(std::istreambuf_iterator<char>{std::cin}, {});
  const auto systems = hardware_interface::parse_control_resources_from_urdf(xml);
  for (const auto & hw : systems) {
    std::cout << hw.name << " " << hw.type << " " << hw.hardware_class_type << '\n';
    for (const auto & j : hw.joints) {
      std::cout << j.name;
      for (const auto & c : j.command_interfaces) std::cout << " cmd=" << c.name;
      for (const auto & s : j.state_interfaces) std::cout << " state=" << s.name;
      std::cout << '\n';
    }
  }
}
