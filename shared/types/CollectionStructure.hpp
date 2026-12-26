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

#ifndef COLLECTION_STRUCTURE_HPP_
#define COLLECTION_STRUCTURE_HPP_

#include "types/EnumWrapper.hpp"
#include <cstdint>

/*
CollectionStructure is responsible for informing how a collection's data are
to be stored for any given request. 

Independent: each element may be updated independently
Grouped: elements within collection are treated as groups of N
Synchronized: multiple collections must have same length and parallel indices
*/

#define COLLECTION_STRUCTURE_LIST(X) \
    X(Independent)                   \
    X(Grouped)                       \
    X(Synchronized) 

GENERATE_ENUM_CLASS(CollectionStructure, uint8_t, COLLECTION_STRUCTURE_LIST)

#endif // COLLECTION_STRUCTURE_HPP_