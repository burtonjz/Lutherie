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
#include "core/DeviceNode.hpp"
#include "components/Components.hpp" // IWYU pragma: keep
#include "capabilities/Parameters.hpp" // IWYU pragma: keep
#include "capabilities/MidiIO.hpp" // IWYU pragma: keep
#include "observe/NodeObserver.hpp"
#include <stdexcept>

NodeManager* NodeManager::instance(){
    static NodeManager manager ;
    return &manager ;
}

NodeManager::NodeManager()
{}

void NodeManager::registerObserver(NodeObserver* obs){
    if ( !obs ) return ;

    auto it = std::find(
        observers_.begin(), 
        observers_.end(),
        obs
    );

    if ( it != observers_.end() ) return ;
    observers_.push_back(obs);
}

void NodeManager::unregisterObserver(NodeObserver* obs){
    if ( !obs ) return ;

    auto it = std::find(
        observers_.begin(), 
        observers_.end(),
        obs
    );

    if ( it == observers_.end() ) return ;
    observers_.erase(it);
}

void NodeManager::notifyNodeAdded(Node* n){
    for ( auto& obs: observers_ ){
        obs->onNodeAdded(n);
    }
}

void NodeManager::notifyNodeRemoved(Node* n){
    for ( auto& obs : observers_ ){
        obs->onNodeRemoved(n);
    }
}

void NodeManager::cacheNodePointers(Node* n){
    if ( !n ) return ;

    if ( n->capabilities() & Capability::Parameters ){
        parameters_[n->nodeContext()] = n->capability<Capability::Parameters>();
    }
}

void NodeManager::onDeviceActivated(DeviceNode* dev){
    if ( !dev ) return ;
    devices_[dev->nodeId()] = dev ;
    cacheNodePointers(dev);
    notifyNodeAdded(dev);
}

void NodeManager::onDeviceDeactivated(DeviceNode* dev){
    if ( !dev ) return ;
    notifyNodeRemoved(dev);
    devices_.erase(dev->nodeId());

}

Node* NodeManager::node(NodeContext ctx){
    switch (ctx.type){
    case NodeType::COMPONENT:
        return component(ctx.id);
    case NodeType::DEVICE:
        return device(ctx.id);
    default:
        throw std::invalid_argument("invalid Node Type specified.");
    }

    if ( !components_.contains(ctx.id) ) return nullptr ;
    return components_.at(ctx.id).get();
}

NodeContext NodeManager::createComponent(ComponentType typ){
    int id = nextID_++ ;

    // dispatch component
    auto dispatch = [typ, id]() -> std::unique_ptr<ComponentNode> {
        switch(typ){
        #define X(NAME) \
            case ComponentType::NAME: \
                return std::make_unique<ComponentType_t<ComponentType::NAME>>(id); 
            COMPONENT_TYPE_LIST
        #undef X
        default:
            throw std::invalid_argument("Invalid component type");
        }
    };
    components_.emplace(id, dispatch());

    // cache pointers
    Node* n = components_[id].get();
    cacheNodePointers(n);
    notifyNodeAdded(n);

    return n->nodeContext() ;
}

bool NodeManager::removeComponent(NodeContext ctx){
    if ( ctx.type != NodeType::COMPONENT ){
        SPDLOG_ERROR("Cannot remove component: Context is not for component.");
        return false ;
    }

    auto* c = component(ctx.id);
    if ( !c ){
        SPDLOG_ERROR("Cannot remove component: component not found.");
        return false ;
    }

    notifyNodeRemoved(c);

    components_.erase(ctx.id);
    parameters_.erase(ctx);
    return true ;
}

Capability* NodeManager::asCapability(NodeContext ctx, Capability::Flags flag){
    Node* n = node(ctx);
    if ( !n ) return nullptr ;
    return n->capability(flag);
}

void NodeManager::reset(){
    nextID_ = 0 ;
    components_.clear();
}

void NodeManager::onFrameStart(){
    for ( auto [_, p] : parameters_ ){
        p->modulate();
    }
}