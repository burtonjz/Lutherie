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

#include "routing/SignalChain.hpp"
#include "capabilities/AudioIO.hpp"
#include "core/AudioDevice.hpp"

#include <spdlog/spdlog.h>

SignalChain::SignalChain():
    sinks_()
{}

std::span<AudioIO* const> SignalChain::signalChain() const noexcept {
    return topologicalOrder_ ;
}

const ConnectionSet<AudioIO>* SignalChain::sinks(const Connection<AudioDevice>& dev) const noexcept {
    auto it = sinks_.find(dev);
    return it != sinks_.end() ? &it->second : nullptr ;
}

bool SignalChain::addSink(Connection<AudioIO> io, Connection<AudioDevice> dev){
    if ( !io.io ){
        SPDLOG_WARN("Ignoring nullptr io.");
        return false ;
    }
    if ( io.channel > io.io->numOutputs() ){
        SPDLOG_ERROR("channel out of bounds for io.");
        return false ;
    }
    
    sinks_[std::move(dev)].insert(std::move(io));
    return true ;
}

bool SignalChain::removeSink(Connection<AudioIO> io, Connection<AudioDevice> dev){
    if ( !io.io ){
        SPDLOG_WARN("Ignoring nullptr io.");
        return false ;
    }
    if ( io.channel > io.io->numOutputs() ){
        SPDLOG_ERROR("channel out of bounds for io.");
        return false ;
    }

    sinks_[std::move(dev)].erase(std::move(io));
    return true ;
}

bool SignalChain::addPseudoSink(Connection<AudioIO> io){
    if ( !io.io ){
        SPDLOG_WARN("Ignoring nullptr io.");
        return false ;
    }
    if ( io.channel > io.io->numOutputs() ){
        SPDLOG_ERROR("channel out of bounds for io.");
        return false ;
    }

    pseudoSinks_.insert(std::move(io));
    return true ;
}

bool SignalChain::removePseudoSink(Connection<AudioIO> io){
    if ( !io.io ){
        SPDLOG_WARN("Ignoring nullptr io.");
        return false ;
    }
    if ( io.channel > io.io->numOutputs() ){
        SPDLOG_ERROR("channel out of bounds for io.");
        return false ;
    }

    pseudoSinks_.erase(std::move(io));
    return true ;
}

bool SignalChain::setDependency(AudioIO* src, AudioIO* dest){
    if ( !src || !dest ){
        SPDLOG_WARN("ignoring nullptr io, will not set dependency");
        return false ;
    }
    dependencies_[dest].insert(src);
    return true ;
}

bool SignalChain::removeDependency(AudioIO* src, AudioIO* dest){
    if ( !src || !dest ){
        SPDLOG_WARN("ignoring nullptr io, will not set dependency");
        return false ;
    }
    dependencies_[dest].erase(src);
    return true ;
}

void SignalChain::calculateTopologicalOrder(){
    visited_.clear();
    topologicalOrder_.clear();
    
    // global post-order depth-first search
    for ( const auto& [_, edges]: sinks_ ){
        for ( const auto& edge : edges ){
            topologicalSort(edge.io, visited_, topologicalOrder_);
        }
    }

    for ( const auto& conn: pseudoSinks_ ){
        topologicalSort(conn.io, visited_, topologicalOrder_);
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
    AudioIO* io, 
    std::unordered_set<AudioIO*>& visited,
    std::vector<AudioIO*>& result    
){
    if ( visited.count(io) ) return ;
    visited.insert(io);

    // Process stateful modulators in signal chain (e.g., Oscillator)
    for ( AudioIO* dep : dependencies_[io] ){
        topologicalSort(dep, visited, result);
    }

    // Now process normal signal chain
    for ( size_t ch = 0; ch < io->numInputs(); ++ch ){
        io->forEachInputEdge(ch, [&](auto& edge){
            topologicalSort(edge.io, visited, result);
        });
    }
    
    result.push_back(io); // post-order traversal (only insert once all inputs are visited)
}