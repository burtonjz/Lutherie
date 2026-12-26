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

#ifndef CONNECTION_HANDLER_HPP_
#define CONNECTION_HANDLER_HPP_

#include "containers/Mask.hpp"
#include "requests/ConnectionRequest.hpp"
#include "status/ConnectionStatus.hpp"
#include "types/ConnectionEndpoint.hpp"
#include "types/SocketType.hpp"

#include <span>

// forward declarations
class Node ;
class ModulationSource ;
class IO ;
class IOObserver ;

// top level interface for handling connection
class ConnectionHandler {
private:
    Mask<ConnectionType::count> types_ ;
    Mask<SocketType::count> sockets_ ;

public:
    ConnectionHandler(
        std::span<const ConnectionType::Value> types,
        std::span<const SocketType::Value> sockets
    ){
        for ( auto t : types ) types_.set(t);
        for ( auto s : sockets ) sockets_.set(s);
    }

    virtual ~ConnectionHandler() = default ;

    virtual ConnectionStatus handleConnection(
        Node& other,
        const ConnectionEndpoint& epMe,
        const ConnectionEndpoint& epOther,
        const ConnectionRequest& req
    ) = 0 ;

    // for filtering of connection types
    bool accepts(const ConnectionEndpoint& other) const {
        return types_.test(other.type()) 
            && sockets_.test(other.socket());
    }
};

#endif // CONNECTION_HANDLER_HPP_