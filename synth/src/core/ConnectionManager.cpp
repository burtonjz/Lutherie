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

#include "core/ConnectionManager.hpp"
#include "core/Node.hpp"
#include "core/NodeManager.hpp"
#include "observe/ConnectionObserver.hpp"
#include "routing/ConnectionHandler.hpp"
#include "status/ConnectionStatus.hpp"

ConnectionManager* ConnectionManager::instance(){
    static ConnectionManager manager ;
    if ( !manager.nm_ ) manager.nm_ = NodeManager::instance();
    return &manager ;
}

ConnectionManager::ConnectionManager()
{}

void ConnectionManager::onNodeRemoved(Node* node){
    if ( !node ) return ;
    auto connections = nodeConnections(node->nodeContext());
    for ( auto& c : connections ){
        c.setRemove(true);
        handleRequest(std::move(c));
    }
}

void ConnectionManager::registerObserver(ConnectionObserver* obs){
    if ( !obs ) return ;
    auto it = std::find(observers_.begin(), observers_.end(), obs);
    if ( it != observers_.end() ) return ;
    observers_.push_back(obs);
}

void ConnectionManager::unregisterObserver(ConnectionObserver* obs){
    if ( !obs ) return ;
    auto it = std::find(observers_.begin(), observers_.end(), obs);
    if ( it == observers_.end() ) return ;
    observers_.erase(it);
}

ConnectionStatus ConnectionManager::handleRequest(ConnectionRequest&& req){
    const ConnectionEndpoint& ob = req.outbound();
    const ConnectionEndpoint& ib = req.inbound();

    Node* obNode = nm_->node({.type=ob.type(), .id=ob.id()});
    Node* ibNode = nm_->node({.type=ib.type(), .id=ib.id()});

    if ( !obNode || !ibNode ) return ConnectionStatus::InvalidNode ;
    
    ConnectionStatus stIb = notifyHandlers(*obNode, *ibNode, ib, ob, req);
    if ( stIb != ConnectionStatus::Ok && stIb != ConnectionStatus::Ignore ) return stIb ;
    
    ConnectionStatus stOb = notifyHandlers(*ibNode, *obNode, ob, ib, req);
    if ( stOb != ConnectionStatus::Ok && stOb != ConnectionStatus::Ignore ){
        // have to rollback all ib handlers
        ConnectionRequest rollback = req ;
        req.setRemove(!req.remove());
        notifyHandlers(*obNode, *ibNode, ib, ob, rollback);
        return stOb ;
    }

    connections_.emplace_back(
        std::make_unique<ConnectionRequest>(std::move(req))
    );

    if ( 
        stIb == ConnectionStatus::Ignore &&
        stOb == ConnectionStatus::Ignore
    ){
        SPDLOG_WARN(
            "No handlers responded to the connection request. "
            "Request is currently unsupported."
        );
        return ConnectionStatus::Ignore ;
    }

    notifyObservers(*obNode, *ibNode, req);
    return ConnectionStatus::Ok ;
}

ConnectionStatus ConnectionManager::notifyHandlers(
    Node& me,
    Node& other,
    const ConnectionEndpoint& epMe,
    const ConnectionEndpoint& epOther,
    const ConnectionRequest& req
){
    auto handlers = nm_->asTypes<ConnectionHandler>(
        me.nodeContext()
    );
    std::vector<ConnectionHandler*> notified ;

    for ( ConnectionHandler* handler : handlers ){
        if ( !handler->accepts(epOther) ) continue ;
        
        ConnectionStatus st = handler->handleConnection(other, epMe, epOther, req);

        if ( st == ConnectionStatus::Ignore ) continue ;
            
        if ( st != ConnectionStatus::Ok ){
            ConnectionRequest rollback = req ;
            rollback.setRemove(!req.remove());

            for ( auto it = notified.rbegin(); it != notified.rend(); ++it ){
                ConnectionHandler* previous = *it ;
                previous->handleConnection(other, epMe, epOther, rollback);
            }

            return st ;
        }

        notified.push_back(handler);
    }

    return notified.empty()
        ? ConnectionStatus::Ignore
        : ConnectionStatus::Ok ;
}

void ConnectionManager::notifyObservers(
    Node& ob,
    Node& ib,
    const ConnectionRequest& req
) const {
    for ( auto* obs : observers_ ){
        if ( req.remove() ) obs->onConnectionRemoved(&ob, &ib, req);
        else                obs->onConnectionAdded(&ob, &ib, req);
    }
}