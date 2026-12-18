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

#include "routing/ConnectionSet.hpp"

#include <unordered_set>
#include <vector>
#include <span>

// forward declarations
class AudioDevice ;
class AudioIO ;

class SignalChain {
private:
    std::unordered_map<Connection<AudioDevice>, ConnectionSet<AudioIO>> sinks_ ; 
    ConnectionSet<AudioIO> pseudoSinks_ ;  
    std::unordered_map<AudioIO*, std::unordered_set<AudioIO*>> dependencies_ ;

    std::vector<AudioIO*> topologicalOrder_ ;
    std::unordered_set<AudioIO*> visited_  ;
    std::unordered_set<AudioIO*> modulatorOnly_ ;

public:
    SignalChain();

    std::span<AudioIO* const> signalChain() const noexcept ;

    const ConnectionSet<AudioIO>* sinks(const Connection<AudioDevice>& conn) const noexcept ;

    /*
    sinks are audio capabilities that are connected to device endpoints 
    */
    bool addSink(Connection<AudioIO> io, Connection<AudioDevice> dev);
    bool removeSink(Connection<AudioIO> io, Connection<AudioDevice> dev);

    /*
    pseudo-sinks are audio capabilities that connect to non-device endpoints that
    end a signal flow (e.g., audio observers)
    */
    bool addPseudoSink(Connection<AudioIO> io);
    bool removePseudoSink(Connection<AudioIO> io);

    /*
    dependencies are audio capabilities that need to enforce processing
    order but are not connected. (e.g., src modulation -> dest parameters, where
    src and dest both have audio capabilitiy)
    */
    bool setDependency(AudioIO* src, AudioIO* dest);
    bool removeDependency(AudioIO* src, AudioIO* dest);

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