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

#ifndef CONNECT_OUTPUT_EDGE_IMPL_HPP_
#define CONNECT_OUTPUT_EDGE_IMPL_HPP_

#include "routing/ConnectionSet.hpp"
#include "routing/ConnectionTraits.hpp"
#include "status/ConnectionStatus.hpp"
#include <vector>

// base virtual
class OutputEdgeHandler {
public:
    virtual ConnectionStatus addOutputEdge(
        IO* other, size_t otherChannel, size_t ch
    ) = 0 ;

    virtual ConnectionStatus removeOutputEdge(
        IO* other, size_t otherChannel, size_t ch
    ) = 0 ;
};

// conditional template
template<typename T, bool Enabled>
class ConnectOutputEdgeImpl {} ;

template<typename T>
class ConnectOutputEdgeImpl<T, true> :
    public OutputEdgeHandler
{
private:
    using Traits = ConnectionTraits<T> ;
    std::vector<ConnectionSet<T>> edges_ ;

    T& owner() { return static_cast<T&>(*this); }

public:
    ConnectOutputEdgeImpl(){
        edges_.resize(owner().numOutputs());
    }

    template <typename F>
    constexpr void forEachOutputEdge(size_t ch, F&& func){
        for ( auto& edge : edges_[ch] ){
            func(edge);
        }
    }

    ConnectionStatus addOutputEdge(IO* other, size_t otherChannel, size_t ch) override {
        T* io = dynamic_cast<T*>(other);
        if ( !io ) return ConnectionStatus::InvalidDerivation ;
        if ( ch >= owner().numOutputs() || otherChannel >= io->numInputs() ){
            return ConnectionStatus::InvalidChannel ;
        }
        edges_[ch].insert({io, otherChannel});
        return ConnectionStatus::Ok ;
    }

    ConnectionStatus removeOutputEdge(IO* other, size_t otherChannel, size_t ch) override {
        T* io = dynamic_cast<T*>(other);
        if ( !io ) return ConnectionStatus::InvalidDerivation ;
        if ( ch >= owner().numOutputs() || otherChannel >= io->numInputs() ){
            return ConnectionStatus::InvalidChannel ;
        }
        
        edges_(ch).erase({io, otherChannel});
        return ConnectionStatus::Ok ;
    }
};

#endif // CONNECT_OUTPUT_EDGE_IMPL_HPP_