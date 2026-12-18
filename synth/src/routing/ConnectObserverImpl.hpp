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

#ifndef CONNECT_OBSERVER_IMPL_HPP_
#define CONNECT_OBSERVER_IMPL_HPP_

#include "observe/ObserverList.hpp"
#include "routing/ConnectionTraits.hpp"
#include "status/ConnectionStatus.hpp"
#include <vector>

// base virtual
class IOObserverHandler {
public:
    virtual ConnectionStatus addObserver(
        IOObserver* obs, size_t ch
    ) = 0 ;

    virtual ConnectionStatus removeObserver(
        IOObserver* obs, size_t ch
    ) = 0 ;
};

// conditional template
template<typename T, bool Enabled>
class ConnectObserverImpl {} ;

template<typename T>
class ConnectObserverImpl<T, true> :
    public IOObserverHandler
{
private:
    using Traits = ConnectionTraits<T> ;
    using TObserver = typename Traits::TObserver ;

    std::vector<ObserverList<TObserver*>> observers_ ;

    T& owner() { return static_cast<T&>(*this); }
    
public:
    ConnectObserverImpl(){
        observers_.resize(owner().numOutputs());
    }

    template <typename F>
    constexpr void forEachObserver(size_t ch, F&& func){
        observers_[ch].forEach(func);
    }

    ConnectionStatus addObserver(IOObserver* obs, size_t ch) override {
        if ( ch >= owner().numOutputs() ) return ConnectionStatus::InvalidChannel ;

        TObserver* tobs = dynamic_cast<TObserver*>(obs);
        if ( !tobs ) return ConnectionStatus::InvalidDerivation ;
        
        bool res = observers_[ch].addObserver(tobs);
        if ( res ) return ConnectionStatus::Ok ;
        
        return ConnectionStatus::Ignore ;
    }

    ConnectionStatus removeObserver(IOObserver* obs, size_t ch) override {
        if ( ch >= owner().numOutputs() ) return ConnectionStatus::InvalidChannel ;

        TObserver* tobs = dynamic_cast<TObserver*>(obs);
        if ( !tobs ) return ConnectionStatus::InvalidDerivation ;
        
        bool res = observers_[ch].removeObserver(tobs);
        if ( res ) return ConnectionStatus::Ok ;
        
        return ConnectionStatus::Ignore ;
    }
};

#endif // CONNECT_OBSERVER_IMPL_HPP_