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

#include "log/anaf_info.hpp"
#include <cstdint>
namespace FEM::PLANE {
	
	enum class E_SurfaceBehavior {
		Membrane,          // 2 DOF/node (u, v) - In-plane only
		Plate,             // 3 DOF/node (w, rx, ry) - Out-of-plane bending only
		FlatShell,         // 6 DOF/node - Membrane + Plate superposition in 3D
		DegeneratedShell   // 5/6 DOF/node - Curved/composite (Hughes/Ahmad)
	};

	enum class E_PlaneAssumption {
		PlaneStress,
		PlaneStrain,
		Axisymmetric
	};

	enum class E_PlateTheory {
		KirchhoffLove,
		MindlinReissner
	};


  struct CSTStress {
    bool available{false};
    double maxStress{};
    double minStress{};
    double maxShear{};
  }; 
  
	// 3 node CST element (Constant Stress Triangular)
	class CSTPlaneElement {
	private:
		std::uint32_t m_node1{};
		std::uint32_t m_node2{};
		std::uint32_t m_node3{};
		std::uint32_t m_materialID{};
		E_SurfaceBehavior m_surfaceBehaviour{E_SurfaceBehavior::Membrane};
		E_PlaneAssumption m_planeAssumption{E_PlaneAssumption::PlaneStress};
		
		struct {
		  bool available{false};
		  
		} stress;
	public:
		CSTPlaneElement() = default;
		CSTPlaneElement(
			std::uint32_t node1, std::uint32_t node2, std::uint32_t node3,
			std::uint32_t materialID,
			E_SurfaceBehavior surfaceBehaviour,
			E_PlaneAssumption planeAssumption
		):
		  m_node1(node1), m_node2(node2), m_node3(node3),
		  m_materialID(materialID),
		  m_surfaceBehaviour(surfaceBehaviour),
		  m_planeAssumption(planeAssumption)
		{
		  if (node1 == node2 || node1 == node3 || node2 == node3) {
        anaf::LOG::error("Invalid element: node indices cannot be identical ({}, {}, {})", node1, node2, node3);
        throw std::invalid_argument("An element's nodes cannot be same");
      }
		}
		
	}
	
} // FEM::PLANE end