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

#include "signal/SignalChain.hpp"
#include "capabilities/AudioIO.hpp"
#include "types/ConnectionEndpoint.hpp"
#include <stdexcept>

SignalChain::SignalChain():
    sinks_()
{}

std::span<AudioIO* const> SignalChain::signalChain() const {
    return topologicalOrder_ ;
}

const AudioConnectionSet& SignalChain::sinks(const ConnectionEndpoint& device) const {
    if ( !sinks_.contains(device) ){
        auto msg = fmt::format("device endpoint '{}' is not registered in signal chain.", device.toString());
        SPDLOG_ERROR(msg);
        throw std::runtime_error(msg);
    }
    return sinks_.at(device);
}

bool SignalChain::addSink(AudioIO* io, size_t channel, const ConnectionEndpoint& device){
    if ( !io ){
        SPDLOG_WARN("Ignoring nullptr io.");
        return false ;
    }
    if ( channel > io->numOutputs() ){
        SPDLOG_ERROR("channel out of bounds for io.");
        return false ;
    }
    
    sinks_[device].insert({io, channel});
    return true ;
}

bool SignalChain::removeSink(AudioIO* io, size_t channel, const ConnectionEndpoint& device){
    if ( !io ){
        SPDLOG_WARN("Ignoring nullptr io.");
        return false ;
    }
    if ( channel > io->numOutputs() ){
        SPDLOG_ERROR("channel out of bounds for io.");
        return false ;
    }

    sinks_[device].erase({io, channel});
    return true ;
}

bool SignalChain::addPseudoSink(AudioIO* io, size_t channel){
    if ( !io ){
        SPDLOG_WARN("Ignoring nullptr io.");
        return false ;
    }
    if ( channel > io->numOutputs() ){
        SPDLOG_ERROR("channel out of bounds for io.");
        return false ;
    }

    pseudoSinks_.insert({io, channel});
    return true ;
}

bool SignalChain::removePseudoSink(AudioIO* io, size_t channel){
    if ( !io ){
        SPDLOG_WARN("Ignoring nullptr io.");
        return false ;
    }
    if ( channel > io->numOutputs() ){
        SPDLOG_ERROR("channel out of bounds for io.");
        return false ;
    }

    pseudoSinks_.erase({io, channel});
    return true ;
}

void SignalChain::calculateTopologicalOrder(){
    visited_.clear();
    topologicalOrder_.clear();
    
    // global post-order depth-first search
    for ( const auto& [channel, connections]: sinks_ ){
        for ( const auto conn : connections ){
            topologicalSort(conn.audio, visited_, topologicalOrder_);
        }
    }

    for ( const auto& conn: pseudoSinks_ ){
        topologicalSort(conn.audio, visited_, topologicalOrder_);
    }

    std::string debug = "Current Topological Order: " ;
    for ( const auto c : topologicalOrder_ ){
        debug += fmt::format("{}, ", fmt::ptr(c));
    }
    SPDLOG_DEBUG(debug);
}

void SignalChain::reset(){
    sinks_.clear();
    visited_.clear();
    topologicalOrder_.clear();
}

void SignalChain::topologicalSort(
    AudioIO* module, 
    std::unordered_set<AudioIO*>& visited,
    std::vector<AudioIO*>& result    
){
    if ( visited.count(module) ) return ;
    visited.insert(module);

    // Process stateful modulators in signal chain (e.g., Oscillator)
    for ( AudioIO* m : module->getModulationInputs() ){
        topologicalSort(m, visited, result);
    }

    // Now process normal signal chain
    for ( size_t i = 0; i < module->numInputs(); ++i ){
        for ( const auto& conn : module->getInputs(i)){
            topologicalSort(conn.io, visited, result);
        }
    }
    
    result.push_back(module); // post-order traversal (only insert once all inputs are  visited)
}