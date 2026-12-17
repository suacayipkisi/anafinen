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

// Results along a solved beam element: displacement, axial and shear force, torque and
// bending moments at any point, for diagrams and for the deformed shape between the nodes.
//
// The two-node elements are exact at the nodes for nodal, uniform and linearly varying loads,
// and the fields below are the exact solution between them, not an interpolation:
//   displacement = homogeneous solution through the nodal values (Hermite cubic for
//                  Euler-Bernoulli, the interdependent interpolation for Timoshenko, linear
//                  axial) + the clamped-clamped particular solution of q(x) = q1 + (q2 - q1) x/L
//   forces       = statics of the part [0, x] from the node 1 section forces S0 and q(x):
//                  N  = N0 - qx1 x - (qx2 - qx1) x^2 / (2 L)
//                  Vy = Vy0 - qy1 x - (qy2 - qy1) x^2 / (2 L)
//                  Vz = Vz0 - qz1 x - (qz2 - qz1) x^2 / (2 L),  T = T0
//                  My = My0 + Vz0 x - qz1 x^2 / 2 - (qz2 - qz1) x^3 / (6 L)
//                  Mz = Mz0 - Vy0 x + qy1 x^2 / 2 + (qy2 - qy1) x^3 / (6 L)
// so dMz/dx = -Vy and dMy/dx = Vz, and the values at x = L are the node 2 section forces.
// At a released element end (BeamElement::endReleases) the nodal value of that DOF is replaced
// by the element end's own motion (recoverReleasedDisplacements()), e.g. the rotation on the
// beam's side of a hinge.

#include <beam/beamEngine/beamSolver/deformationUnderConstForce.hpp>
#include <beam/beamProperties/meshData.hpp>
#include <beam/beamSection/beamSection.hpp>
#include <material/properties.hpp>

#include <Eigen/Core>
#include <array>
#include <cstddef>
#include <span>
#include <vector>

namespace FEM::BEAM {

  // State of one cross-section of an element.
  struct SectionState {
    double position{};                         // x from node 1 along the element, m
    std::array<double, 3> location{};          // undeformed global position
    std::array<double, 3> displacement{};      // global, m
    std::array<double, 3> localDisplacement{}; // u, v, w along local x, y, z, m
    // {N, Vy, Vz, T, My, Mz}, local axes, section sign convention (same as BeamElement::sectionForces).
    std::array<double, 6> forces{};
  };

  // {N, Vy, Vz, T, My, Mz} at x from node 1, from the element's section forces and its total
  // local distributed load (the statics formulas above).
  std::array<double, 6> sectionForcesAt(
    const std::array<double, 12>& sectionForces,
    const ElementLocalLoad& localLoad,
    double x,
    double length
  );

  // Local end displacements {u1, r1, u2, r2} of element `element` of a solved model, local axes:
  // the nodes' values, with released DOFs replaced by the element end's own motion. localLoad
  // as in sectionAt(). Throws std::invalid_argument like sectionAt().
  Eigen::Matrix<double, 12, 1> elementEndDisplacements(
    const MeshData& solved,
    std::size_t element,
    const ElementLocalLoad& localLoad,
    std::span<const anaf::MATERIAL::Material> materials,
    std::span<const BeamSection> sections
  );

  // State at xi = x / L in [0, 1] of element `element` of a solved model (MeshData from
  // solveStatic, hasResults = true) with the material and section lists of the solve.
  // localLoad is the element's total distributed load in local axes, from elementLocalLoads().
  // Throws std::invalid_argument for a model without results, an element, material or
  // section index out of range or xi outside [0, 1].
  SectionState sectionAt(
    const MeshData& solved,
    std::size_t element,
    double xi,
    const ElementLocalLoad& localLoad,
    std::span<const anaf::MATERIAL::Material> materials,
    std::span<const BeamSection> sections
  );

  // `count` (>= 2) evenly spaced sections of one element, both ends included.
  std::vector<SectionState> sampleElement(
    const MeshData& solved,
    std::size_t element,
    std::size_t count,
    const ElementLocalLoad& localLoad,
    std::span<const anaf::MATERIAL::Material> materials,
    std::span<const BeamSection> sections
  );

  // sampleElement() for every element; the local loads are computed once.
  std::vector<std::vector<SectionState>> sampleAllElements(
    const MeshData& solved,
    std::size_t countPerElement,
    std::span<const anaf::MATERIAL::Material> materials,
    std::span<const BeamSection> sections
  );

} // namespace FEM::BEAM end
