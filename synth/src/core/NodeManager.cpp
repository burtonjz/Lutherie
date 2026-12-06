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

#include "core/NodeManager.hpp"
#include "core/ConnectionManager.hpp"

NodeManager* NodeManager::instance(){
    static NodeManager manager ;
    return &manager ;
}

NodeManager::NodeManager()
{}


Node* NodeManager::node(int id) const {
    if ( !components_.contains(id) ) return nullptr ;
    return components_.at(id).get();
}

Capability* NodeManager::asCapability(int id, Capability::Flags flag) const {
    Node* n = node(id);
    if ( !n ) return nullptr ;
    return n->capability(flag);
}

void NodeManager::remove(int id){
    auto* n = node(id);
    if ( !n ) return ;

    ConnectionManager::instance()->onNodeRemoved(n);

    SPDLOG_DEBUG("deleting node with id {} at address {}.", id, fmt::ptr(n));
    components_.erase(id);
}

void NodeManager::reset(){
    nextID_ = 0 ;
    components_.clear();
}

json NodeManager::serializeNode(int id) const {
    Node* n = node(id);
    if ( !n ) return {};
    return n->serialize();
}

json NodeManager::serialize() const {
    json output ;
    for ( auto& [id, n] : components_ ){
        output.push_back(n->serialize());
    }
    return output ;
}