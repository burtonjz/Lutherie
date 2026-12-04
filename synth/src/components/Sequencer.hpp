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

#ifndef SEQUENCER_HPP_
#define SEQUENCER_HPP_

#include "core/Node.hpp"
#include "interfaces/ComponentInfo.hpp"
#include "interfaces/ParameterAccessor.hpp"
#include "interfaces/ParameterObserver.hpp"
#include "interfaces/MidiProcessor.hpp"
#include "configs/SequencerConfig.hpp"

class Sequencer :
    public Node,
    public ComponentInfo,
    public MidiProcessor,
    public ParameterObserver
{
private:
    SlotAccessor<ParameterType::STATUS> status_ ;
    SlotAccessor<ParameterType::BPM> bpm_ ;
    SlotAccessor<ParameterType::DURATION> duration_ ;

    ParameterAccessor midiValue_ ;
    ParameterAccessor midiVelocity_ ;
    ParameterAccessor midiStart_ ;
    ParameterAccessor midiEnd_ ;

    float currentTime_ ;
    float lastQueriedBeat_ ;
    bool  lastStatus_ ;

public:
    Sequencer(int id, SequencerConfig cfg);

    // Midi Processor
    void onTick(float dt) override ;
    void onReset() override ;

    // Parameter Observer
    void onParameterChanged(ParameterType p, uint16_t slot) override ;

private:
    bool crossedBeat(float beat, float previous, float current, bool looped);
    
};

#endif // SEQUENCER_HPP_