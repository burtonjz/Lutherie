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

#ifndef HASH_COMBINE_HPP_
#define HASH_COMBINE_HPP_

#include <cstddef>

namespace shared {

static constexpr std::size_t goldenRatio = 0x9e3779b97f4a7c15ULL ;

inline void hashCombine(std::size_t& seed, std::size_t value){
    seed ^= value + goldenRatio + (seed << 6) + (seed >> 2);
}

};

#endif // HASH_COMBINE_HPP_