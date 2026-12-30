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

#ifndef REQUEST_HPP_
#define REQUEST_HPP_

#include "status/RequestStatus.hpp"
#include "types/RequestType.hpp"

#include <nlohmann/json.hpp>
using json = nlohmann::json ;

template<RequestTypeId R>
struct RequestTraits ;

class RequestBase {
private:
    RequestType type_{RequestType::Unknown}; 
    RequestStatus status_{RequestStatus::Pending};

public:
    RequestBase(RequestType typ):
        type_(typ)
    {}

    virtual ~RequestBase() = default ;
    
    RequestType type() const { return type_ ; }
    RequestStatus status() const { return status_ ; }

    void serializeBase(json& j) const {
        j["action"] = type_ ;
        j["status"] = status_ ;
    }

    void deserializeBase(const json& j){
        type_ = j["action"];
        status_ = j["status"];
    }

protected:
    void setStatus(RequestStatus st){ status_ = st ; }
};

template<RequestTypeId R>
class Request {};




#endif // REQUEST_HPP_