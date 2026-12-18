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

#ifndef PARAMETER_OBSERVER_HPP_
#define PARAMETER_OBSERVER_HPP_

#include "observe/Observer.hpp"
#include "observe/ObserverHandler.hpp"
#include "types/ParameterType.hpp"
#include <cstdint>

// forward declarations
class ParameterDefinition ;

class ParameterObserver : public Observer {
public:
    virtual ~ParameterObserver() = default ;
    virtual void onParameterChanged(ParameterType, uint16_t /*slot*/){} ;
};

class ParameterObserverHandler : 
    public ObserverHandlerImpl<ParameterObserver>
{
public:
    virtual ~ParameterObserverHandler() = default ;

    void notifyParameterChanged(
        ParameterType p,
        uint16_t slot
    ){
        notify(
            &ParameterObserver::onParameterChanged,
            p, slot
        );
    }
};

#endif // PARAMETER_OBSERVER_HPP_