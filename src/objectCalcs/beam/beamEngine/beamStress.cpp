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

#include "beamStress.hpp"
#include "beamDiagrams.hpp"
#include <beam/beamSection/sectionStress.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace FEM::BEAM {

  BeamStress elementStress(
    const BeamElement& element,
    const ElementLocalLoad& localLoad,
    const double length,
    const SectionShape& shape,
    const double yieldStrength,
    const std::size_t samples
  ) {
    BeamStress result;
    if (std::holds_alternative<GeneralSection>(shape)) return result;

    const auto& S0 = element.sectionForces;
    const SectionProperties properties = computeProperties(shape, 0.0); // once per element, not per position
    result.available = true;
    result.maxNormal = -std::numeric_limits<double>::infinity();
    result.minNormal = std::numeric_limits<double>::infinity();
    const auto visit = [&](const double x) {
      if (!(x >= 0.0 && x <= length)) return;
      const auto stress = sectionStress(shape, properties, sectionForcesAt(S0, localLoad, x, length));
      result.maxNormal = std::max(result.maxNormal, stress->maxNormal);
      result.minNormal = std::min(result.minNormal, stress->minNormal);
      result.maxShear = std::max(result.maxShear, stress->shearFromForce + stress->shearFromTorsion);
      if (stress->vonMises > result.maxVonMises) {
        result.maxVonMises = stress->vonMises;
        result.vonMisesPosition = x;
      }
    };
    const auto visitShearRoots = [&](const double v0, const double q1, const double q2) {
      const double dq = q2 - q1;
      if (std::abs(dq) <= 1e-12 * std::max({std::abs(q1), std::abs(q2), 1.0})) {
        if (q1 != 0.0) visit(v0 / q1);
        return;
      }
      if (!(length > 0.0)) return;
      const double a = dq / (2.0 * length);
      const double disc = q1 * q1 + 4.0 * a * v0;
      if (disc < 0.0) return;
      const double root = std::sqrt(disc);
      visit((-q1 + root) / (2.0 * a));
      visit((-q1 - root) / (2.0 * a));
    };
    // Ends, interior samples, then the moment extremes where Vy(x) = 0 and Vz(x) = 0
    // (this order decides the reported position on a tie).
    visit(0.0);
    visit(length);
    for (std::size_t i = 1; i < samples; ++i) visit(length * static_cast<double>(i) / static_cast<double>(samples));
    visitShearRoots(S0[1], localLoad.start[1], localLoad.end[1]);
    visitShearRoots(S0[2], localLoad.start[2], localLoad.end[2]);
    const double dqx = localLoad.end[0] - localLoad.start[0];
    if (dqx != 0.0 && length > 0.0) visit(-localLoad.start[0] * length / dqx);
    result.isStressExceeded = result.maxVonMises > yieldStrength;
    return result;
  }

} // namespace FEM::BEAM end
