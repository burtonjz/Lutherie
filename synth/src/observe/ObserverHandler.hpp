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

#ifndef OBSERVER_HANDLER_HPP_
#define OBSERVER_HANDLER_HPP_

#include "observe/ObserverList.hpp"

// forward declarations
class Observer ;

class ObserverHandler {
public:
    virtual ~ObserverHandler() = default ;

    virtual bool addObserver(Observer* obs) = 0 ;
    virtual bool removeObserver(Observer* obs) = 0 ;
};


template<typename TObserver>
class ObserverHandlerImpl :
    public ObserverHandler
{
private:
    ObserverList<TObserver> observers_ ;

    template <typename F>
    constexpr void forEachObserver(F&& func){
        observers_.forEach(func);
    }

public:
    virtual ~ObserverHandlerImpl() = default ;

    bool addObserver(Observer* obs) override {
        return observers_.add(dynamic_cast<TObserver*>(obs));
    }

    bool removeObserver(Observer* obs) override {
        return observers_.add(dynamic_cast<TObserver*>(obs));
    }

protected:
    template<typename... Args>
    void notify(
        void (TObserver::*callback)(Args...), 
        std::type_identity_t<Args>... args
    ){
        forEachObserver([&](auto* obs){
            (obs->*callback)(args...);
        });
    }

    template<typename Func, typename ...Args>
    void notifyIf(
        Func&& func,
        void (TObserver::*callback)(Args...), 
        std::type_identity_t<Args>... args
    ){
        forEachObserver([&](auto* obs) {
            if (func(obs)) {
                (obs->*callback)(args...);
            }
        });
    }
};

#endif // OBSERVER_HANDLER_HPP_