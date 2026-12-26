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

#ifndef REQUEST_STATUS_HPP_
#define REQUEST_STATUS_HPP_

#include "types/EnumWrapper.hpp"
#include <cstddef>
#include <cstdint>

#define REQUEST_STATUS_LIST \
    X(Pending)   \
    X(Fulfilled) \
    X(Ignored)   \
    X(Error )    

enum class RequestStatusValue : uint8_t {
    #define X(name) \
        name,
    REQUEST_STATUS_LIST
    #undef X
};

class RequestStatus : 
    public EnumWrapper<
        RequestStatus, 
        RequestStatusValue, 
        static_cast<size_t>(
        0 
        #define X(name) + 1 
            REQUEST_STATUS_LIST
        #undef X
    )>
{
public:
    #define X(name) \
        static constexpr RequestStatusValue name = RequestStatusValue::name ;
        REQUEST_STATUS_LIST
    #undef X

    static constexpr std::array<std::string_view, count> names = {
        #define X(name) #name,
            REQUEST_STATUS_LIST
        #undef X
    };
};

#endif // REQUEST_STATUS_HPP_