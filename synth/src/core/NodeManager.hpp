/*
 * Copyright (C) 2025 Jared Burton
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

#ifndef NODE_MANAGER_HPP_
#define NODE_MANAGER_HPP_

#include "observe/DeviceObserver.hpp"
#include "observe/SignalFlowObserver.hpp"

#include "core/Node.hpp"
#include "capabilities/Capability.hpp"
#include "contexts/NodeContext.hpp"
#include "types/ComponentType.hpp"
#include <unordered_map>

using json = nlohmann::json ;

// forward declarations
class DeviceNode ;
class ComponentNode ;
class NodeObserver ;

class NodeManager : 
    public DeviceObserver,
    public SignalFlowObserver
{
private:
    int nextID_ = 0 ;
    
    std::unordered_map<int, std::unique_ptr<ComponentNode>> components_ ;
    std::unordered_map<int, DeviceNode*> devices_ ;

    // cache some interfaces/capabilities for hot path
    std::unordered_map<NodeContext, Parameters*> parameters_ ;
    std::unordered_map<NodeContext, MidiIO*> midi_ ;

    std::vector<NodeObserver*> observers_ ;
    NodeManager();

public:
    static NodeManager* instance();

    NodeManager(const NodeManager&) = delete ;
    NodeManager& operator=(const NodeManager&) = delete ;
    NodeManager(NodeManager&&) = delete ;
    NodeManager& operator=(NodeManager&&) = delete ;

    void registerObserver(NodeObserver* obs);
    void unregisterObserver(NodeObserver* obs);

    void onDeviceActivated(DeviceNode* dev) override ;
    void onDeviceDeactivated(DeviceNode* dev) override ;

    int createComponent(ComponentType typ);
    
    void removeComponent(int id);

    Node* node(NodeContext ctx);
    ComponentNode* component(int id);
    DeviceNode* device(int id);

    Capability* asCapability(NodeContext ctx, Capability::Flags flag);

    // retrieve first type match. Prioritizes node, then capability
    template<typename T>
    T* asType(NodeContext ctx){
        Node* n = node(ctx);
        if ( !n ) return nullptr ;

        return n->asType<T>();
    }

    // receive all matches to type
    template<typename T>
    std::vector<T*> asTypes(NodeContext ctx){
        Node* n = node(ctx);
        if ( !n ) return {} ;

        return n->asTypes<T>();
    }
    
    template<Capability::Flags flags>
    CapabilityTraits<flags>::Type* asCapability(NodeContext ctx){
        Capability* c = asCapability(ctx, flags);
        return dynamic_cast<CapabilityTraits<flags>::Type*>(c);
    }

    void reset();

    // Capability Management (not owned by other engines)
    void onFrameStart() override ; // modulate parameters

private:
    void cacheNodePointers(Node* n);

    void notifyNodeAdded(Node* n);
    void notifyNodeRemoved(Node* n);
};

#endif // NODE_MANAGER_HPP_
