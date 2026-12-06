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

#include "core/Node.hpp"
#include "components/Components.hpp"
#include "capabilities/Capability.hpp"
#include "types/NodeType.hpp"
#include "types/ComponentType.hpp"

using json = nlohmann::json ;

class NodeManager {
private:
    int nextID_ = 0 ;
    
    std::unordered_map<int, std::unique_ptr<Node>> components_ ;

    NodeManager();

public:
    static NodeManager* instance();

    NodeManager(const NodeManager&) = delete ;
    NodeManager& operator=(const NodeManager&) = delete ;
    NodeManager(NodeManager&&) = delete ;
    NodeManager& operator=(NodeManager&&) = delete ;

    template<ComponentType T>
    int createComponent(){
        int id = nextID_++ ;
        components_.emplace(id, std::make_unique<ComponentType_t<T>>(id));
        return id ;
    }

    void remove(int id);
    void reset();

    Node* node(int id) const ;

    // for retrieving a particular interface
    template<typename T>
    T* asType(int id) const {
        Node* n = node(id);
        return dynamic_cast<T*>(n);
    }
    
    Capability* asCapability(int id, Capability::Flags flag) const ;

    template<Capability::Flags flags>
    CapabilityTraits<flags>::Type* asCapability(int id) const {
        Capability* c = asCapability(id, flags);
        return dynamic_cast<CapabilityTraits<flags>::Type*>(c);
    }

    // saving / loading
    json serializeNode(int id) const ;
    json serialize() const ;
    
};

#endif // NODE_MANAGER_HPP_
