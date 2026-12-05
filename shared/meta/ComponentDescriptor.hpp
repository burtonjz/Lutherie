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

#ifndef __SHARED_COMPONENT_DESCRIPTOR_HPP_
#define __SHARED_COMPONENT_DESCRIPTOR_HPP_

#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include "types/ParameterType.hpp"
#include "types/ComponentType.hpp"
#include "meta/CollectionDescriptor.hpp"

struct IODescriptor {
    size_t inputs = 0 ;
    size_t outputs = 0 ;

    bool any() const { return inputs > 0 || outputs > 0 ; }
    bool source() const { return inputs == 0 && outputs > 0 ; }
    bool sink() const { return inputs > 0 && outputs == 0 ; }
};

struct ComponentDescriptor {
    std::string name ;
    ComponentType type ;

    std::vector<ParameterType> modulatableParameters = {};
    std::vector<ParameterType> controllableParameters = {};
    std::optional<CollectionDescriptor> collection = std::nullopt ;

    IODescriptor audio{} ;
    IODescriptor buffer{} ;
    IODescriptor midi{} ;
    
    bool modulator = false ;
    bool fileOwner = false ;

    bool allowMultipleBufferConnections = true ;

    bool isAudioComponent() const { return audio.any(); }
    bool isBufferComponent() const { return buffer.any(); }
    bool isMidiComponent() const { return midi.any(); }
    bool isModulator() const { return modulator ; }
    bool hasCollection() const { return collection.has_value() ;}

    const CollectionDescriptor& collectionDescriptor() const {
        if ( !hasCollection() ){
            std::string msg = fmt::format("No collection found for component {}", name);
            SPDLOG_ERROR(msg);
            throw std::runtime_error(msg);
        }
        return collection.value() ;
    }

    bool shouldShowControlParameters() const {
        return controllableParameters.size() > 0 || fileOwner || hasCollection() ;
    }

    bool shouldShowModulationParameters() const {
        return modulatableParameters.size() > 0 ;
    }

    std::vector<std::string> tags = {}; // optional user-defined tags
    std::vector<std::string> allTags() const {
        std::vector<std::string> t = tags ;

        if ( audio.sink() ) t.push_back("Audio Sink");
        else if ( audio.source() ) t.push_back("Audio Source");
        else if ( audio.any() ) t.push_back("Audio Component");

        if ( buffer.sink() ) t.push_back("Buffer Sink");
        else if ( buffer.source() ) t.push_back("Buffer Source");
        else if ( buffer.any() ) t.push_back("Buffer Component");

        if ( midi.sink() ) t.push_back("MIDI Input");
        else if ( midi.source() ) t.push_back("MIDI Generator");
        else if ( midi.any() ) t.push_back("MIDI Component");

        if ( modulator ) t.push_back("Modulator");
        return t ;
    }
};

#endif // __SHARED_COMPONENT_DESCRIPTOR_HPP_