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

#ifndef SIGNAL_FLOW_OBSERVER_HPP_
#define SIGNAL_FLOW_OBSERVER_HPP_

#include "contexts/AudioContext.hpp"
#include "observe/Observer.hpp"
#include "observe/ObserverHandler.hpp"

class SignalFlowObserver : public Observer {
public:
    virtual ~SignalFlowObserver() = default ;

    virtual void onBlockStart(const AudioContext&){}
    virtual void onBlockEnd(){}
    virtual void onFrameStart(){}
    virtual void onFrameEnd(){}

};

class SignalFlowObserverHandler : 
    public ObserverHandlerImpl<SignalFlowObserver>
{
public:
    virtual ~SignalFlowObserverHandler() = default ;

    void notifyBlockStart(const AudioContext& ctx){ notify(&SignalFlowObserver::onBlockStart, ctx); }
    void notifyBlockEnd(){ notify(&SignalFlowObserver::onBlockEnd); }
    void notifyFrameStart(){ notify(&SignalFlowObserver::onFrameStart); }
    void notifyFrameEnd(){ notify(&SignalFlowObserver::onFrameEnd); }
};

#endif // SIGNAL_FLOW_OBSERVER_HPP_