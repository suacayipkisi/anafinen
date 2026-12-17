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

#include "beamDiagrams.hpp"
#include "beamSolver/deformationUnderConstForce.hpp"

#include <stdexcept>

namespace FEM::BEAM {

  namespace {
    // Homogeneous bending shape functions for {v1, r1, v2, r2} in one plane (Przemieniecki):
    // phi = 0 gives the Hermite cubics.
    Eigen::Vector4d bendingShape(const double xi, const double length, const double phi) {
      const double xi2 = xi * xi;
      const double xi3 = xi2 * xi;
      const double scale = 1.0 / (1.0 + phi);
      return scale * Eigen::Vector4d(
        1.0 - 3.0 * xi2 + 2.0 * xi3 + phi * (1.0 - xi),
        length * (xi - 2.0 * xi2 + xi3 + 0.5 * phi * (xi - xi2)),
        3.0 * xi2 - 2.0 * xi3 + phi * xi,
        length * (-xi2 + xi3 - 0.5 * phi * (xi - xi2))
      );
    }
  } // namespace end

  std::array<double, 6> sectionForcesAt(
    const std::array<double, 12>& S0,
    const ElementLocalLoad& localLoad,
    const double x,
    const double length
  ) {
    const Eigen::Vector3d& q1 = localLoad.start;
    const Eigen::Vector3d dq = localLoad.end - localLoad.start;
    const double x2 = x * x;
    const double x2Over2L = length > 0.0 ? x2 / (2.0 * length) : 0.0;
    const double x3Over6L = length > 0.0 ? x2 * x / (6.0 * length) : 0.0;
    return {
      S0[0] - q1[0] * x - dq[0] * x2Over2L,
      S0[1] - q1[1] * x - dq[1] * x2Over2L,
      S0[2] - q1[2] * x - dq[2] * x2Over2L,
      S0[3],
      S0[4] + S0[2] * x - 0.5 * q1[2] * x2 - dq[2] * x3Over6L,
      S0[5] - S0[1] * x + 0.5 * q1[1] * x2 + dq[1] * x3Over6L,
    };
  }

  Eigen::Matrix<double, 12, 1> elementEndDisplacements(
    const MeshData& solved,
    const std::size_t element,
    const ElementLocalLoad& localLoad,
    const std::span<const anaf::MATERIAL::Material> materials,
    const std::span<const BeamSection> sections
  ) {
    if (!solved.hasResults) throw std::invalid_argument("the beam model has no results");
    if (element >= solved.elements.size()) throw std::invalid_argument("element index out of range");
    const auto& beam = solved.elements[element];
    if (beam.materialID >= materials.size() || beam.sectionID >= sections.size()) {
      throw std::invalid_argument("material or section index out of range");
    }
    const auto& start = solved.nodes[beam.node1];
    const auto& end = solved.nodes[beam.node2];
    const Eigen::Matrix3d axes = localAxes(start.getLocation(), end.getLocation(), beam.orientation);
    Eigen::Matrix<double, 12, 1> u;
    u.segment<3>(0) = axes * Eigen::Vector3d(start.getDisplacement().data());
    u.segment<3>(3) = axes * Eigen::Vector3d(start.getRotation().data());
    u.segment<3>(6) = axes * Eigen::Vector3d(end.getDisplacement().data());
    u.segment<3>(9) = axes * Eigen::Vector3d(end.getRotation().data());
    if (beam.endReleases == 0) return u;

    const auto& material = materials[beam.materialID];
    const double L = (Eigen::Vector3d(end.getLocation().data()) - Eigen::Vector3d(start.getLocation().data())).norm();
    const SectionProperties s = computeProperties(sections[beam.sectionID].getShape(), material.getPoisson());
    const bool timoshenko = beam.formulation == E_Formulation::Timoshenko;
    const double L2 = L * L;
    const double phiY = timoshenko ? 12.0 * material.getElasticityModulus() * s.secondMomentZ / (material.getShearModulus() * s.shearAreaY * L2) : 0.0;
    const double phiZ = timoshenko ? 12.0 * material.getElasticityModulus() * s.secondMomentY / (material.getShearModulus() * s.shearAreaZ * L2) : 0.0;
    const Eigen::Matrix<double, 12, 12> k = localStiffness(material.getElasticityModulus(), material.getShearModulus(), s, beam.formulation, L);
    Eigen::Matrix<double, 12, 12> condensed = k;
    Eigen::Matrix<double, 12, 1> loads = equivalentNodalLoads(localLoad, L, phiY, phiZ);
    Eigen::Matrix<double, 12, 1> condensedLoads = loads;
    if (!condenseReleases(beam.endReleases, condensed, condensedLoads)) {
      throw std::invalid_argument("the end releases make the element a mechanism");
    }
    recoverReleasedDisplacements(beam.endReleases, k, loads, u);
    return u;
  }

  namespace {
    // Everything of one element that does not depend on the position: built once, then
    // evaluated at any number of points (a released element condenses its stiffness here, not
    // per point).
    struct ElementField {
      Eigen::Vector3d p1;
      Eigen::Vector3d p2;
      double L{};
      Eigen::Matrix3d axes;
      Eigen::Vector3d u1, r1, u2, r2; // end values in local axes
      double E{};
      double G{};
      SectionProperties s;
      bool timoshenko{};
      double phiY{};
      double phiZ{};
      ElementLocalLoad localLoad;
      const std::array<double, 12>* sectionForces{};

      // Exact clamped-clamped particular bending deflection for linearly varying load
      // q(xi) = q1 + (q2 - q1) * xi in one plane (phi = 0 for Euler-Bernoulli).
      double bendingParticular(const double xi, const double q1, const double q2, const double secondMoment, const double phi) const {
        const double qAvg = 0.5 * (q1 + q2);
        const double dq = q2 - q1;
        const double xiProd = xi * (1.0 - xi);
        const double L2 = L * L;
        const double L4 = L2 * L2;
        const double symmetric = qAvg * (xiProd * xiProd + phi * xiProd) / 24.0;
        const double antisymmetric = dq * xiProd * (2.0 * xi - 1.0)
          * (xiProd / 240.0 + phi * (6.0 + 5.0 * phi) / (720.0 * (1.0 + phi)));
        return (L4 / (E * secondMoment)) * (symmetric + antisymmetric);
      }

      SectionState at(const double xi) const {
        const double x = xi * L;
        const double xiProd = xi * (1.0 - xi);
        const Eigen::Vector4d shapeY = bendingShape(xi, L, phiY);
        const Eigen::Vector4d shapeZ = bendingShape(xi, L, phiZ);
        const Eigen::Vector3d& q1 = localLoad.start;
        const Eigen::Vector3d& q2 = localLoad.end;

        Eigen::Vector3d local;
        local[0] = (1.0 - xi) * u1[0] + xi * u2[0]
          + (L * L / (6.0 * E * s.area)) * xiProd * ((2.0 - xi) * q1[0] + (1.0 + xi) * q2[0]);
        local[1] = shapeY.dot(Eigen::Vector4d(u1[1], r1[2], u2[1], r2[2]))
          + bendingParticular(xi, q1[1], q2[1], s.secondMomentZ, phiY);
        // ry = -dw/dx: the rotation terms enter with a minus sign.
        local[2] = shapeZ.dot(Eigen::Vector4d(u1[2], -r1[1], u2[2], -r2[1]))
          + bendingParticular(xi, q1[2], q2[2], s.secondMomentY, phiZ);

        SectionState state;
        state.position = x;
        const Eigen::Vector3d location = p1 + xi * (p2 - p1);
        const Eigen::Vector3d global = axes.transpose() * local;
        for (Eigen::Index i = 0; i < 3; ++i) {
          const auto k = static_cast<std::size_t>(i);
          state.location[k] = location[i];
          state.displacement[k] = global[i];
          state.localDisplacement[k] = local[i];
        }
        state.forces = sectionForcesAt(*sectionForces, localLoad, x, L);
        return state;
      }
    };

    ElementField prepareElement(
      const MeshData& solved,
      const std::size_t element,
      const ElementLocalLoad& localLoad,
      const std::span<const anaf::MATERIAL::Material> materials,
      const std::span<const BeamSection> sections
    ) {
      if (!solved.hasResults) throw std::invalid_argument("the beam model has no results");
      if (element >= solved.elements.size()) throw std::invalid_argument("element index out of range");
      const auto& beam = solved.elements[element];
      if (beam.materialID >= materials.size() || beam.sectionID >= sections.size()) {
        throw std::invalid_argument("material or section index out of range");
      }
      const auto& start = solved.nodes[beam.node1];
      const auto& end = solved.nodes[beam.node2];

      ElementField field;
      field.p1 = Eigen::Vector3d(start.getLocation().data());
      field.p2 = Eigen::Vector3d(end.getLocation().data());
      field.L = (field.p2 - field.p1).norm();
      field.axes = localAxes(start.getLocation(), end.getLocation(), beam.orientation);
      // End values in local axes (released DOFs: the element end's own motion).
      const Eigen::Matrix<double, 12, 1> ends = elementEndDisplacements(solved, element, localLoad, materials, sections);
      field.u1 = ends.segment<3>(0);
      field.r1 = ends.segment<3>(3);
      field.u2 = ends.segment<3>(6);
      field.r2 = ends.segment<3>(9);

      const auto& material = materials[beam.materialID];
      field.E = material.getElasticityModulus();
      field.G = material.getShearModulus();
      field.s = computeProperties(sections[beam.sectionID].getShape(), material.getPoisson());
      field.timoshenko = beam.formulation == E_Formulation::Timoshenko;
      const double L2 = field.L * field.L;
      field.phiY = field.timoshenko ? 12.0 * field.E * field.s.secondMomentZ / (field.G * field.s.shearAreaY * L2) : 0.0;
      field.phiZ = field.timoshenko ? 12.0 * field.E * field.s.secondMomentY / (field.G * field.s.shearAreaZ * L2) : 0.0;
      field.localLoad = localLoad;
      field.sectionForces = &beam.sectionForces;
      return field;
    }
  } // namespace end

  SectionState sectionAt(
    const MeshData& solved,
    const std::size_t element,
    const double xi,
    const ElementLocalLoad& localLoad,
    const std::span<const anaf::MATERIAL::Material> materials,
    const std::span<const BeamSection> sections
  ) {
    if (!(xi >= 0.0 && xi <= 1.0)) throw std::invalid_argument("xi must be in [0, 1]");
    return prepareElement(solved, element, localLoad, materials, sections).at(xi);
  }

  std::vector<SectionState> sampleElement(
    const MeshData& solved,
    const std::size_t element,
    const std::size_t count,
    const ElementLocalLoad& localLoad,
    const std::span<const anaf::MATERIAL::Material> materials,
    const std::span<const BeamSection> sections
  ) {
    if (count < 2) throw std::invalid_argument("an element needs at least two sample points");
    const ElementField field = prepareElement(solved, element, localLoad, materials, sections);
    std::vector<SectionState> states;
    states.reserve(count);
    for (std::size_t i = 0; i < count; ++i) states.push_back(field.at(static_cast<double>(i) / static_cast<double>(count - 1)));
    return states;
  }

  std::vector<std::vector<SectionState>> sampleAllElements(
    const MeshData& solved,
    const std::size_t countPerElement,
    const std::span<const anaf::MATERIAL::Material> materials,
    const std::span<const BeamSection> sections
  ) {
    // Checked here: an exception must not leave the parallel loop below.
    if (!solved.hasResults) throw std::invalid_argument("the beam model has no results");
    if (countPerElement < 2) throw std::invalid_argument("an element needs at least two sample points");
    for (const auto& element : solved.elements) {
      if (element.materialID >= materials.size() || element.sectionID >= sections.size()) {
        throw std::invalid_argument("material or section index out of range");
      }
    }
    const auto properties = elementSectionProperties(solved.elements, sections, materials);
    const auto loads = elementLocalLoads(solved.nodes, solved.elements, properties, solved.distributedLoads, solved.gravity, materials);
    std::vector<std::vector<SectionState>> all(solved.elements.size());
    const auto elementCount = static_cast<long long>(solved.elements.size());
    #pragma omp parallel for schedule(static)
    for (long long index = 0; index < elementCount; ++index) {
      all[index] = sampleElement(solved, static_cast<std::size_t>(index), countPerElement, loads[index], materials, sections);
    }
    return all;
  }

} // namespace FEM::BEAM end
