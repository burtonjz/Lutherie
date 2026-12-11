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

#ifndef CONNECTION_TYPE_HPP_
#define CONNECTION_TYPE_HPP_

#include <cstdint>
#include <string>
#include <stdexcept>
#include <nlohmann/json.hpp>

using json = nlohmann::json ;

class ConnectionType {
public:
    enum Value : uint8_t {
        Audio,
        Buffer,
        Midi,
        Modulation,
        N_CONNECTION_TYPES
    };

    ConnectionType() = default ;
    constexpr ConnectionType(Value v) : value_(v){}

    constexpr operator Value() const { return value_ ; }

    std::string toString() const {
        return std::string(names_[value_]);
    }

    static ConnectionType fromString(std::string_view str){
        for (int i = 0; i < N_CONNECTION_TYPES; ++i){
            if ( names_[i] == str){
                return static_cast<Value>(i);
            }
        }   
        throw std::invalid_argument("unknown ConnectionType: " + std::string(str));
    }

    uint8_t to_uint8() const {
        return value_ ;
    }

    static ConnectionType from_uint8(uint8_t val){
        return ConnectionType(static_cast<Value>(val));
    }

    static const std::array<std::string_view, N_CONNECTION_TYPES>& getNames(){
        return names_ ;
    }

    static constexpr int count = N_CONNECTION_TYPES ;

private:
    Value value_{Audio};

    static constexpr std::array<std::string_view, N_CONNECTION_TYPES> names_{
        "Audio",
        "Buffer",
        "MIDI",
        "Modulation"
    };
};

inline void from_json(const json& j, ConnectionType& t){
    t = ConnectionType::fromString(j.get_ref<const std::string&>());
}

inline void to_json(json& j, const ConnectionType& t){
    j = t.toString();
}


#endif // CONNECTION_TYPE_HPP_