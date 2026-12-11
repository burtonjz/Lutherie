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

#include "core/Node.hpp"
#include "capabilities/Capability.hpp"

Node::Node(int id, NodeType typ):
    ctx_({.type = typ, .id = id})
{}

NodeType Node::nodeType() const { 
    return ctx_.type ; 
}

int Node::nodeId() const { 
    return ctx_.id ; 
}

const NodeContext& Node::nodeContext() const { 
    return ctx_ ; 
}

ParameterAccessor Node::createParameterAccessor() const {
    return ParameterAccessor();
}

Capability::Flags Node::capabilities() const {
    return flags_ ;
}

Capability* Node::capability(Capability::Flags flag){
    assert(Capability::isSingleFlag(flag));
    return capabilities_[Capability::index(flag)].get();
}