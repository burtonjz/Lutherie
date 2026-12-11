/*
 * Copyright (C) 2026 Jared Burton
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef MODULATION_TARGET_HPP_
#define MODULATION_TARGET_HPP_

#include "types/ParameterType.hpp"

// forward declarations
class ComponentNode ;

struct ModulationTarget {
    ComponentNode* node ;
    ParameterType param ;
    bool depth = false ;
};

inline bool operator<(const ModulationTarget& a, const ModulationTarget& b){
    if ( a.node != b.node ){
        return a.node < b.node ;
    }

    if ( a.param != b.param ){
        return a.param < b.param ;
    }

    return a.depth < b.depth ;
}

#endif // MODULATION_TARGET_HPP_