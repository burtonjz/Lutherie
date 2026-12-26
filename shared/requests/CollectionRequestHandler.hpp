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

#ifndef COLLECTION_REQUEST_HANDLER_HPP_
#define COLLECTION_REQUEST_HANDLER_HPP_

#include "meta/CollectionDescriptor.hpp"
#include "requests/CollectionRequest.hpp"
#include "status/RequestStatus.hpp"

class CollectionRequestHandler {
public:
    virtual RequestStatus handleRequest(CollectionRequest&& req) = 0 ;
};

class CollectionRequestHandlerImpl : 
    public RequestHandlerImpl<CollectionRequest> {
public:
    RequestStatus handleRequestImpl(CollectionRequest&& req) override {
        switch (req.action()){
        case CollectionAction::ADD:
            return handleAdd()
            
        case CollectionAction::REMOVE:
            break ;
        case CollectionAction::GET:
            break ;
        case CollectionAction::GET_ALL:
            break ;
        case CollectionAction::SET:
            break ;
        case CollectionAction::ADD_ALL:
            break ;
        case CollectionAction::RESET:
            break ;
        }
    }

private:
    RequestStatus handleAdd(const CollectionDescriptor& cd, CollectionValue&& v);
    RequestStatus handleRemove(const CollectionDescriptor& cd, );
    RequestStatus handleGet(const CollectionDescriptor& cd, );
    RequestStatus handleGetAll(const CollectionDescriptor& cd, );
    RequestStatus handleSet(const CollectionDescriptor& cd, );
    RequestStatus handleAddAll(const CollectionDescriptor& cd, );
    RequestStatus handleReset(const CollectionDescriptor& cd, );
};


#endif // COLLECTION_REQUEST_HANDLER_HPP_