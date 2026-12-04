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

#include "components/PolyOscillator.hpp"

#include "capabilities/AudioIO.hpp" // IWYU pragma: keep
#include "capabilities/Parameters.hpp"

#include "config/Config.hpp"

PolyOscillator::PolyOscillator(int id, PolyOscillatorConfig):
    Node(id, NodeType::COMPONENT),
    ComponentInfo(ComponentType::PolyOscillator),
    MidiObserver(),
    AudioProcessor(),
    waveform_(createSlotAccessor<ParameterType::WAVEFORM>()),
    gain_(createSlotAccessor<ParameterType::GAIN>()),
    detune_(createSlotAccessor<ParameterType::DETUNE>()),
    frequency_(createParameterAccessor()),
    phase_(createParameterAccessor()),
    amplitude_(createParameterAccessor()),
    freqPool_(createSlotArray<ParameterType::FREQUENCY, MidiNote::COUNT>()),
    phasePool_(createSlotArray<ParameterType::PHASE, MidiNote::COUNT>()),
    ampPool_(createSlotArray<ParameterType::AMPLITUDE, MidiNote::COUNT>()),
    osc_()
{
    addCapability<Capability::AudioIO>(*this, 0, 1);

    auto& params = addCapability<Capability::Parameters>(this);

    params.addUnitParameter(ParameterType::WAVEFORM);
    params.addUnitParameter(ParameterType::GAIN);
    params.addUnitParameter(ParameterType::DETUNE);
    
    bank_ = &params.addPooledGroup(
        {ParameterType::FREQUENCY, ParameterType::PHASE, ParameterType::AMPLITUDE},
        {.capacity = MidiNote::COUNT, .manager = *this}
    );

    params.bindParameter(frequency_, ParameterType::FREQUENCY);
    params.bindParameter(phase_, ParameterType::PHASE);
    params.bindParameter(amplitude_, ParameterType::AMPLITUDE);

    params.bindSlot<ParameterType::WAVEFORM>(waveform_, 0);
    params.bindSlot<ParameterType::GAIN>(gain_, 0);
    params.bindSlot<ParameterType::DETUNE>(detune_, 0);

    // cache all slots in pool
    for ( size_t i = 0; i < MidiNote::COUNT; ++i ){
        params.bindSlot<ParameterType::FREQUENCY>(freqPool_[i], i);
        params.bindSlot<ParameterType::PHASE>(phasePool_[i], i);
        params.bindSlot<ParameterType::AMPLITUDE>(ampPool_[i], i);
    }

    // observe to set auto-gain
    params.observe(ParameterType::WAVEFORM);

    params.freezeParameterCreation();
}

void PolyOscillator::onPrepare(AudioContext ctx){
    sampleRate_ = ctx.sampleRate ;
}

void PolyOscillator::onParameterChanged(ParameterType, uint16_t){
    updateGain();
}

void PolyOscillator::updateModulationInitialValue(ParameterAccessor* accessor, uint16_t slot){
    auto& modData = accessor->modulationData(slot);
    if ( 
        modData.has(ModulationParameter::INITIAL_VALUE) &&
        modData.has(ModulationParameter::LAST_OUTPUT)
    ){
        modData.set(
            ModulationParameter::INITIAL_VALUE, 
            modData.get(ModulationParameter::LAST_OUTPUT)
        );
    }
}

void PolyOscillator::updateModulationMidiNote(ParameterAccessor* accessor, uint16_t slot){
    auto& modData = accessor->modulationData(slot);
    if ( modData.has(ModulationParameter::MIDI_NOTE) ){
        modData.set(ModulationParameter::MIDI_NOTE, slot);
    }
}

void PolyOscillator::onKeyPressed(const MidiNote& note){
    SlotIndex idx = bank_->acquire(note.note()).value(); 
    freqPool_[idx].setValue(note.frequency(), false);
    ampPool_[idx].setValue(note.velocity() / 127.0);

    if ( note.status() == NoteStatus::REPRESSED ){
        updateModulationInitialValue(&frequency_, idx);
        updateModulationInitialValue(&phase_, idx);
        updateModulationInitialValue(&amplitude_, idx);
    }

    updateModulationMidiNote(&frequency_, idx);
    updateModulationMidiNote(&phase_, idx);
    updateModulationMidiNote(&amplitude_, idx);
}

void PolyOscillator::onKeyReleased(const MidiNote& note){
    bank_->release(note.note());
}

void PolyOscillator::onKeyOff(const MidiNote& note){
    bank_->free(note.note());
}

void PolyOscillator::processFrame(const AudioAccessor& accessor, size_t frame) noexcept {
    double v = 0.0 ;
    Waveform wf = Waveform::from_uint8(waveform_.value());
    for ( SlotIndex slot : bank_->active() ){
        v += osc_[slot].process(
            wf, 
            freqPool_[slot].modulatedValue(), 
            phasePool_[slot].modulatedValue(), 
            sampleRate_
        );
    }
    accessor.output(0)[frame] = v ;
}

void PolyOscillator::updateGain(){
    Waveform wf = Waveform::from_uint8(waveform_.value());
    auto s = std::string(Waveform::getNames()[wf]);

    float v = Config::get<float>("oscillator." + s + ".auto_gain").value() / 
        std::sqrt(Config::get<int>("oscillator.expected_voices").value()) ;
    gain_.setValue(v, false);
}

std::optional<SlotIndex> PolyOscillator::acquire(const SlotBankView&, uint32_t key){
    // We are configured for unlimited polyphony, so we will just acquire the slot index matching the midi note.
    return key ;
}