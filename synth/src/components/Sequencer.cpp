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

#include "components/Sequencer.hpp"
#include "capabilities/MidiIO.hpp" // IWYU pragma: keep
#include "capabilities/Parameters.hpp" // IWYU pragma: keep
#include "meta/ComponentRegistry.hpp"

#include <spdlog/spdlog.h>

Sequencer::Sequencer(int id, SequencerConfig):
    Node(id, NodeType::COMPONENT),
    ComponentInfo(ComponentType::Sequencer),
    MidiProcessor(),
    ParameterObserver(),
    status_(createSlotAccessor<ParameterType::STATUS>()),
    bpm_(createSlotAccessor<ParameterType::BPM>()),
    duration_(createSlotAccessor<ParameterType::DURATION>()),
    midiValue_(createParameterAccessor()),
    midiVelocity_(createParameterAccessor()),
    midiStart_(createParameterAccessor()),
    midiEnd_(createParameterAccessor()),
    currentTime_(0),
    lastQueriedBeat_(-1),
    lastStatus_(true)
{
    addCapability<Capability::MidiIO>(*this, 0, 1);

    auto& params = addCapability<Capability::Parameters>(this);

    params.addUnitParameter(ParameterType::STATUS);
    params.addUnitParameter(ParameterType::BPM);
    params.addUnitParameter(ParameterType::DURATION);

    params.bindSlot<ParameterType::STATUS>(status_, 0);
    params.bindSlot<ParameterType::BPM>(bpm_, 0);
    params.bindSlot<ParameterType::DURATION>(duration_, 0);

    const auto& cd = ComponentRegistry
        ::getComponentDescriptor(componentType())
        .collectionDescriptor();

    params.addCollection(cd);

    params.bindParameter(midiValue_, ParameterType::MIDI);
    params.bindParameter(midiVelocity_, ParameterType::VELOCITY);
    params.bindParameter(midiStart_, ParameterType::START);
    params.bindParameter(midiEnd_, ParameterType::END);

    params.observe(ParameterType::BPM);
    params.observe(ParameterType::DURATION);
}

void Sequencer::onTick(float dt){
    // handle status resets
    if ( !status_.value() ){
        if ( lastStatus_ ){
            SPDLOG_DEBUG("Status switched off. Resetting sequencer");
            triggerReset();
        }
        lastStatus_ = false ;
        return ;
    }
    lastStatus_ = true ;

    int bpm = bpm_.modulatedValue();
    float maxBeats = duration_.value();
    
    // Tick
    currentTime_ += dt ;
    float currentBeat = std::fmod((currentTime_ * bpm ) / 60.0f , maxBeats);

    
    size_t numSlots = midiValue_.slotCount();
    assert(midiVelocity_.slotCount() == numSlots);
    assert(midiStart_.slotCount() == numSlots);
    assert(midiEnd_.slotCount() == numSlots);

    for ( size_t i = 0; i < numSlots; ++i){
        auto start = midiStart_.createBoundSlot<ParameterType::START>(i).value();
        auto end = midiEnd_.createBoundSlot<ParameterType::END>(i).value();

        if ( end > maxBeats ) end = maxBeats ;
        if ( std::abs(start - end) < 0.001 ) continue ; // skip notes near 0 length

        bool looped = currentBeat < lastQueriedBeat_ ;

        bool started = crossedBeat(
            start, lastQueriedBeat_, 
            currentBeat, looped
        );
        bool ended = crossedBeat(
            end, lastQueriedBeat_, 
            currentBeat, looped
        );

        if ( !started && !ended ) continue ;

        auto note = midiValue_.createBoundSlot<ParameterType::MIDI>(i).value();
        auto vel = midiVelocity_.createBoundSlot<ParameterType::VELOCITY>(i).value();

        if ( started ){
            push(MidiNote(0, note, vel, NoteStatus::PRESSED));
        }

        if ( ended ){
            push(MidiNote(0, note, vel, NoteStatus::RELEASED));
        }
    }

    lastQueriedBeat_ = currentBeat ;
}

void Sequencer::onReset(){
    currentTime_ = 0 ;
    lastQueriedBeat_ = -1 ;
}

void Sequencer::onParameterChanged(ParameterType, uint16_t){
    triggerReset();  
}

bool Sequencer::crossedBeat(float beat, float previous, float current, bool looped){
    return looped 
        ? (beat > previous || beat <= current)
        : (beat > previous && beat <= current);
}