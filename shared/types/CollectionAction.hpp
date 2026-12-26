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

#ifndef COLLECTION_ACTION_HPP_
#define COLLECTION_ACTION_HPP_

#include "types/EnumWrapper.hpp"
#include <cstdint>

/*
CollectionAction is responsible for informing what inputs / outputs (if any)
are needed for any given CollectionRequest.
*/

#define COLLECTION_ACTION_LIST(X)      \
    X(ADD, add_collection_value)       \
    X(REMOVE, remove_collection_value) \
    X(GET, get_collection_value)       \
    X(GET_ALL, get_collection_values)  \
    X(SET, set_collection_value)       \
    X(ADD_ALL, add_collection_values)  \
    X(RESET, reset_collection) 

GENERATE_NAMED_ENUM_CLASS(CollectionAction, uint8_t, COLLECTION_ACTION_LIST)

#endif // COLLECTION_ACTION_HPP_