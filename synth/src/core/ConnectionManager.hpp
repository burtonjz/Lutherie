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

#ifndef CONNECTION_MANAGER_HPP_
#define CONNECTION_MANAGER_HPP_

#include "contexts/NodeContext.hpp"
#include "observe/NodeObserver.hpp"
#include "requests/ConnectionRequest.hpp"
#include "status/ConnectionStatus.hpp"
#include "types/ConnectionEndpoint.hpp"

#include <vector>
#include <memory>

// forward declarations
class NodeManager ;
class Node ;
class ConnectionObserver ;

class ConnectionManager : public NodeObserver {
private:
    NodeManager* nm_ = nullptr ;
    std::vector<std::unique_ptr<ConnectionRequest>> connections_ ;

    std::vector<ConnectionObserver*> observers_ ; // non-node observers only
    
    ConnectionManager();
public:
    static ConnectionManager* instance();

    ConnectionManager(const ConnectionManager&) = delete ;
    ConnectionManager& operator=(const ConnectionManager&) = delete ;
    ConnectionManager(ConnectionManager&&) = delete ;
    ConnectionManager& operator=(ConnectionManager&&) = delete ;

    // Node Observer
    void onNodeRemoved(Node* node) override ;

    void registerObserver(ConnectionObserver* obs);
    void unregisterObserver(ConnectionObserver* obs);

    std::vector<ConnectionRequest> nodeConnections(NodeContext ctx) const ;

    ConnectionStatus handleRequest(ConnectionRequest&& req);

private:
    ConnectionStatus notifyHandlers(
        Node& me, 
        Node& other, 
        const ConnectionEndpoint& epMe,
        const ConnectionEndpoint& epOther,
        const ConnectionRequest& req
    );

    void notifyObservers(
        Node& ob,
        Node& ib,
        const ConnectionRequest& req
    ) const ;
};

#endif // CONNECTION_MANAGER_HPP_