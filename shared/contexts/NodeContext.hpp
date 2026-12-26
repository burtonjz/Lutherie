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

#ifndef NODE_CONTEXT_HPP_
#define NODE_CONTEXT_HPP_

#include "hashing/HashCombine.hpp"
#include "types/NodeType.hpp"

struct NodeContext {
    NodeType type ;
    int id ;

    auto operator<=>(const NodeContext& other) const  = default ;
};

namespace nlohmann {
template <>
struct adl_serializer<NodeContext> {
    static NodeContext from_json(const json& j){
        return {
            .type = j["type"],
            .id = j["id"]
        };
    }

    static void to_json(json& j, const NodeContext& ctx){
        j["type"] = ctx.type ;
        j["id"] = ctx.id ;
    }
};
} 

namespace std {
    template<>
    struct hash<NodeContext>{
        size_t operator()(const NodeContext& ctx) const noexcept {
            size_t seed = 0 ;
            shared::hashCombine(seed, std::hash<uint8_t>{}(ctx.type.to_uint8()));
            shared::hashCombine(seed, std::hash<int>{}(ctx.id));
            return seed ;
        }
    };
}

#endif // NODE_CONTEXT_HPP_