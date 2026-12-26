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

#include "requests/CollectionRequest.hpp"
#include "meta/CollectionDescriptor.hpp"
#include "requests/CollectionAction.hpp"
#include "types/CollectionAction.hpp"
#include <nlohmann/adl_serializer.hpp>
#include <spdlog/spdlog.h>
#include <stdexcept>


CollectionRequest::CollectionRequest(
    const CollectionDescriptor& cd, 
    const NodeContext& ctx,
    CollectionAction action
):
    descriptor_(cd),
    ctx_(ctx),
    action_(action),
    data_(createCollectionData())
{}

const CollectionDescriptor& CollectionRequest::descriptor() const {
    return descriptor_ ;
}

const NodeContext& CollectionRequest::node() const {
    return ctx_ ;
}

CollectionAction CollectionRequest::action() const {
    return action_ ;
}



std::unique_ptr<CollectionData> CollectionRequest::createCollectionData(){
    switch(action_){
        #define X(ACTION, ...) \
            case CollectionActionId::ACTION: \
                return createCollectionDataInner<CollectionActionId::ACTION>(); 
            COLLECTION_ACTION_LIST(X)
        #undef X 
    }
}

std::string CollectionRequest::toString() const {
    json j = *this ;
    return j ;
}

void nlohmann::adl_serializer<CollectionRequest<CollectionActionId A, CollectionStructureId S>::to_json(json& j, const CollectionRequest& req){
    j["descriptor"] = req.descriptor();
    j["node"] = req.node() ;
    j["action"] = req.actionToJson();
    if ( req.value().has_value() ) j["value"] = *req.value() ;
    if ( req.index().has_value() ) j["index"] = *req.index() ;
}

CollectionRequest nlohmann::adl_serializer<CollectionRequest>::from_json(const json& j){
    CollectionDescriptor desc = j["descriptor"];
    NodeContext ctx = j["node"];
    CollectionAction action = j["action"];
    
    std::optional<CollectionValue> value = j.contains("value")
        ? std::optional<CollectionValue>{j["index"].get<CollectionValue>()}
        : std::nullopt ;

    std::optional<size_t> idx = j.contains("index")
        ? std::optional<size_t>{j["value"].get<size_t>()}
        : std::nullopt ;

    return CollectionRequest(desc, ctx, action, value, idx);
}