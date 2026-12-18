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

#ifndef SLOT_BANK_OBSERVER_HPP_
#define SLOT_BANK_OBSERVER_HPP_

#include "observe/Observer.hpp"
#include "observe/ObserverHandler.hpp"
#include "params/SlotBankConfig.hpp"

// forward declarations
class SlotBank ;

class SlotBankObserver : public Observer {
public:
    virtual ~SlotBankObserver() = default ;
    virtual void onSlotsChanged(const SlotBank&, SlotOp, SlotIndex) = 0 ;
};

class SlotBankObserverHandler : 
    public ObserverHandlerImpl<SlotBankObserver>
{
public:
    virtual ~SlotBankObserverHandler() = default ;

    void notifySlotsChanged(
        const SlotBank& bank, SlotOp op, SlotIndex idx
    ){
        notify(
            &SlotBankObserver::onSlotsChanged,
            bank, op, idx
        );
    }
};

#endif // SLOT_BANK_OBSERVER_HPP_