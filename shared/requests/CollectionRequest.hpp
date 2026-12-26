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

#ifndef __COLLECTION_REQUEST_HPP_
#define __COLLECTION_REQUEST_HPP_

#include "meta/CollectionDescriptor.hpp"
#include "contexts/NodeContext.hpp"
#include "requests/Request.hpp"
#include "types/CollectionAction.hpp"
#include "status/RequestStatus.hpp"
#include "types/CollectionStructure.hpp"
#include "types/CollectionTraits.hpp"

#include <nlohmann/json.hpp>

using json = nlohmann::json ;

class BaseCollectionRequest : public Request {
private:
    CollectionDescriptor descriptor_ ;
    NodeContext ctx_ ;
    CollectionAction action_ ;
    
public:
    BaseCollectionRequest(
        const CollectionDescriptor& cd, 
        const NodeContext& ctx,
        CollectionAction action
    );

    ~BaseCollectionRequest() = default ;

    const CollectionDescriptor& descriptor() const ;
    const NodeContext& node() const ;
    CollectionAction action() const ;

};

template <CollectionActionId A, CollectionStructureId S>
class CollectionRequest :
    public BaseCollectionRequest,
    public CollectionValueStorage<S, CollectionActionTraits<A>::hasValue>,
    public CollectionContainerStorage<S, CollectionActionTraits<A>::hasContainer>,
    public CollectionIndexStorage<CollectionActionTraits<A>::hasIndex>
{
    using ATraits = CollectionActionTraits<A> ;
    using STraits = CollectionStructureTraits<S> ;

    using Value = CollectionValueStorage<S, ATraits::hasValue>;
    using Container = CollectionContainerStorage<S, ATraits::hasContainer>;
    using Index = CollectionIndexStorage<ATraits::hasIndex>;

    /*
    Templated constructors use C++20 requires so only the trait-defined constructor inputs
    is compiled for any given template. It's a lot of boilerplate but ensures only the 
    correct definitions are present (unlike using a conditional/monostate solution)
    */

    // Base constructor (GET_ALL + RESET Actions)
    CollectionRequest() 
    requires (
        !ATraits::valueInput() && !ATraits::containerInput() && !ATraits::indexInput()
    ){}

    // Value-only constructor (ADD Action)
    CollectionRequest(
        const CollectionDescriptor& cd, 
        const NodeContext& ctx,
        typename STraits::ValueType value
    ) requires ( 
        ATraits::valueInput() && !ATraits::containerInput() && !ATraits::indexInput()
    ):
        BaseCollectionRequest(cd, ctx, A),
        Value(std::move(value))
    {}

    // Index-only constructor (REMOVE + GET Actions)
    CollectionRequest(
        const CollectionDescriptor& cd, 
        const NodeContext& ctx,
        size_t idx
    ) requires ( 
        ATraits::indexInput() && !ATraits::valueInput() && !ATraits::containerInput()
    ):
        BaseCollectionRequest(cd, ctx, A),
        Index(std::move(idx))
    {}

    // Container-only constructor (ADD_ALL Action)
    CollectionRequest(
        const CollectionDescriptor& cd, 
        const NodeContext& ctx,
        typename STraits::ContainerType values
    ) requires ( 
        ATraits::containerInput() && !ATraits::valueInput() && !ATraits::indexInput()
    ):
        BaseCollectionRequest(cd, ctx, A),
        Container(std::move(values))
    {}

    // Value+Index constructor (SET Action)
    CollectionRequest(
        const CollectionDescriptor& cd, 
        const NodeContext& ctx,
        typename STraits::ValueType value,
        size_t idx
    ) requires ( 
        ATraits::valueInput() && ATraits::indexInput() && !ATraits::containerInput()
    ):
        BaseCollectionRequest(cd, ctx, A),
        Value(std::move(value)),
        Index(std::move(idx))
    {}
};

using CollectionRequest

#endif // __COLLECTION_REQUEST_HPP_