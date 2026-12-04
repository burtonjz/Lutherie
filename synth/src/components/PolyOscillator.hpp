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

#ifndef __MODULE_POLYOSCILLATOR_HPP_
#define __MODULE_POLYOSCILLATOR_HPP_

#include "core/Node.hpp"
#include "dsp/WavetableOscillator.hpp"
#include "interfaces/ComponentInfo.hpp"
#include "interfaces/MidiObserver.hpp"
#include "interfaces/AudioProcessor.hpp"
#include "interfaces/ParameterAccessor.hpp"
#include "interfaces/ParameterObserver.hpp"
#include "interfaces/SlotManager.hpp"
#include "midi/MidiNote.hpp"

#include "configs/PolyOscillatorConfig.hpp"
#include "params/SlotBank.hpp"

class PolyOscillator : 
    public Node,
    public ComponentInfo,
    public MidiObserver,
    public AudioProcessor,
    public ParameterObserver,
    public SlotManager
{
private:
    size_t sampleRate_ = 0 ;

    // instrument-wide parameters
    SlotAccessor<ParameterType::WAVEFORM> waveform_ ;
    SlotAccessor<ParameterType::GAIN> gain_ ; // auto-gain for perceptual balance between waveforms
    SlotAccessor<ParameterType::DETUNE> detune_ ;

    // pooled parameters
    ParameterAccessor frequency_ ;
    ParameterAccessor phase_ ;
    ParameterAccessor amplitude_ ;

    // cached slots for hot path
    std::array<SlotAccessor<ParameterType::FREQUENCY>, MidiNote::COUNT> freqPool_ ;
    std::array<SlotAccessor<ParameterType::PHASE>, MidiNote::COUNT> phasePool_ ;
    std::array<SlotAccessor<ParameterType::AMPLITUDE>, MidiNote::COUNT> ampPool_ ;


    std::array<WavetableOscillator, MidiNote::COUNT> osc_ ;

    PooledSlotBank* bank_ = nullptr ;

public:
    PolyOscillator(int id, PolyOscillatorConfig cfg);

    // MIDI Observer
    void onKeyPressed(const MidiNote& note) override ; 
    void onKeyReleased(const MidiNote& note) override ;
    void onKeyOff(const MidiNote& note) override ;
    
    // Audio Processor
    void processFrame(const AudioAccessor& accessor, size_t frame) noexcept override ;
    void onPrepare(AudioContext ctx) override ;

    // ParameterObserver
    void onParameterChanged(ParameterType, uint16_t) override ;

    // Slot Manager
    std::optional<SlotIndex> acquire(const SlotBankView&, uint32_t key) override ;

private:
    void updateModulationInitialValue(ParameterAccessor* acc, uint16_t slot);
    void updateModulationMidiNote(ParameterAccessor* acc, uint16_t slot);
    void updateGain();

};  

#endif // __MODULE_POLYOSCILLATOR_HPP_