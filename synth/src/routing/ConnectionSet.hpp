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

#ifndef CONNECTION_SET_HPP_
#define CONNECTION_SET_HPP_

#include "hashing/HashCombine.hpp"

#include <cstddef>
#include <functional>
#include <unordered_set>

// forward declarations 
class IO ;

template<typename T>
struct Connection {
    T* io ;
    size_t channel ;

    bool operator==(const Connection<T>& other) const {
        return io == other.io && channel == other.channel ;
    }
};

namespace std {
    template<typename T>
    struct hash<Connection<T>>{
        size_t operator()(const Connection<T>& conn) const noexcept {
            size_t seed = 0 ;

            shared::hashCombine(seed, std::hash<T*>()(conn.io));
            shared::hashCombine(seed, std::hash<size_t>{}(conn.channel));

            return seed ;
        }
    };
}

template<typename T>
using ConnectionSet = std::unordered_set<Connection<T>> ;

#endif // CONNECTION_SET_HPP_
