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

#ifndef SEQUENCE_DATA_HPP_
#define SEQUENCE_DATA_HPP_

#include "types/ParameterType.hpp"
#include <cstdint>
#include <spdlog/spdlog.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json ;

struct SequenceNote {
    uint8_t pitch ;
    uint8_t velocity = 100 ;
    float startBeat ; 
    float endBeat ;

    float duration() const {
        return endBeat - startBeat ;
    }

    auto operator<=>(const SequenceNote&) const = default ;
};

inline void to_json(json& j, const SequenceNote& note){
    j[ParameterType::toString(ParameterType::MIDI)]     = note.pitch ;
    j[ParameterType::toString(ParameterType::VELOCITY)] = note.velocity ;
    j[ParameterType::toString(ParameterType::START)]    = note.startBeat ;
    j[ParameterType::toString(ParameterType::END)]      = note.endBeat ;
}

inline void from_json(const json& j, SequenceNote& note){
    note.pitch     = j[ParameterType::toString(ParameterType::MIDI)];
    note.velocity  = j[ParameterType::toString(ParameterType::VELOCITY)];
    note.startBeat = j[ParameterType::toString(ParameterType::START)];
    note.endBeat   = j[ParameterType::toString(ParameterType::END)];
}

#endif // SEQUENCE_DATA_HPP_