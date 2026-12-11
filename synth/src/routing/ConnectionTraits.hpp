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

#ifndef CONNECTION_TRAITS_HPP_
#define CONNECTION_TRAITS_HPP_

// specialized by each interface/capability that implements a connection handler
#include "interfaces/IOObserver.hpp"
#include "types/ConnectionType.hpp"
#include "types/SocketType.hpp"

// connection traits should be defined next to the concrete handler object
template<typename T>
struct ConnectionTraits {
    // Connection Handlers
    static constexpr bool inputEdge = false ;
    static constexpr bool outputEdge = false ;
    static constexpr bool observer = false ;
    static constexpr bool modulation = false ;

    using TObserver = IOObserver ; // must be defined if observer true
    
    // connection filtering (runs on other ConnectionEndpoint)
    static constexpr std::array supportedTypes {
        ConnectionType::Audio,
    };

    static constexpr std::array supportedSockets {
        SocketType::AudioInbound,
        SocketType::AudioOutbound
    };
};

#endif // CONNECTION_TRAITS_HPP_