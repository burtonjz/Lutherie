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

#ifndef __SIGNAL_CHAIN_HPP_
#define __SIGNAL_CHAIN_HPP_

#include "routing/AudioConnection.hpp"
#include "types/ConnectionEndpoint.hpp"

#include <unordered_set>
#include <vector>
#include <spdlog/spdlog.h>

// forward declarations
class AudioDevice ;
class AudioIO ;

class SignalChain {
private:
    std::unordered_map<ConnectionEndpoint, AudioConnectionSet> sinks_ ; 
    AudioConnectionSet pseudoSinks_ ;  // topographical endpoints not connected to device (e.g., analysis, audio->buffer)) 
    
    std::vector<AudioIO*> topologicalOrder_ ;
    std::unordered_set<AudioIO*> visited_  ;
    std::unordered_set<AudioIO*> modulatorOnly_ ;

public:
    SignalChain();

    std::span<AudioIO* const> signalChain() const ;

    const AudioConnectionSet& sinks(const ConnectionEndpoint& device) const ;

    bool addSink(AudioIO* io, size_t channel, const ConnectionEndpoint& device);
    bool removeSink(AudioIO* io, size_t channel, const ConnectionEndpoint& device);

    bool addPseudoSink(AudioIO* io, size_t channel);
    bool removePseudoSink(AudioIO* io, size_t channel);

    void calculateTopologicalOrder();
    void reset();

private:
    void topologicalSort(
        AudioIO* io, 
        std::unordered_set<AudioIO*>& visited,
        std::vector<AudioIO*>& result    
    );
};

#endif // __SIGNAL_CHAIN_HPP_