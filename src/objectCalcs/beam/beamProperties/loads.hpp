// Copyright (c) 2026 Abdurrahman Konuk (professionally known as Ufuk Deniz Konuk)
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace FEM::BEAM {

  // Concentrated force and moment on a node, global axes.
  struct NodalLoad {
    std::uint32_t node{};
    std::array<double, 3> force{};  // N
    std::array<double, 3> moment{}; // N m, moment vector (right-hand rule)
  };

  enum class E_LoadFrame : std::uint8_t {
    Global, // components along the global X / Y / Z axes
    Local   // components along the element's local x / y / z axes
  };

  // Distributed load per unit length over a whole element (N/m): `value` at node 1 and
  // `endValue` at node 2 (linearly varying along the element). When `endValue` is unset or
  // equals `value`, the load is uniform; when one end is zero, it is triangular. It enters
  // the solve as its work-equivalent nodal loads, and section forces and diagrams are exact
  // along the element.
  struct DistributedLoad {
    std::uint32_t element{};                         // index into MeshData::elements
    std::array<double, 3> value{};                   // N/m at node 1 (uniform when endValue is unset)
    E_LoadFrame frame{E_LoadFrame::Global};
    std::optional<std::array<double, 3>> endValue{}; // N/m at node 2; unset = uniform (= value)

    std::array<double, 3> start() const { return value; }
    std::array<double, 3> end() const { return endValue.value_or(value); }
    bool isUniform() const { return !endValue.has_value() || *endValue == value; }
  };

} // namespace FEM::BEAM end
