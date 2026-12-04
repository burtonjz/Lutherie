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

#include "components/Oscillator.hpp"

#include "capabilities/AudioIO.hpp"    // IWYU pragma: keep
#include "capabilities/Modulator.hpp"  // IWYU pragma: keep
#include "capabilities/Parameters.hpp" // IWYU pragma: keep

#include "dsp/NoiseGenerator.hpp"

Oscillator::Oscillator(int id, OscillatorConfig):
    Node(id, NodeType::COMPONENT),
    ComponentInfo(ComponentType::Oscillator),
    AudioProcessor(),
    ModulationSource(ModulatorRange::BIPOLAR, {}),
    osc_(),
    sampleRate_(0),
    waveform_(createSlotAccessor<ParameterType::WAVEFORM>()),
    frequency_(createSlotAccessor<ParameterType::FREQUENCY>()),
    phase_(createSlotAccessor<ParameterType::PHASE>()),
    amplitude_(createSlotAccessor<ParameterType::AMPLITUDE>())
{
    addCapability<Capability::AudioIO>(*this, 0, 1);
    addCapability<Capability::Modulator>(*this);

    auto& params = addCapability<Capability::Parameters>();

    params.addUnitParameter(ParameterType::WAVEFORM);
    params.addUnitParameter(ParameterType::FREQUENCY);
    params.addUnitParameter(ParameterType::PHASE);
    params.addUnitParameter(ParameterType::AMPLITUDE);

    params.bindSlot<ParameterType::WAVEFORM>(waveform_, 0);
    params.bindSlot<ParameterType::FREQUENCY>(frequency_, 0);
    params.bindSlot<ParameterType::PHASE>(phase_, 0);
    params.bindSlot<ParameterType::AMPLITUDE>(amplitude_, 0);

    params.freezeParameterCreation();
}

void Oscillator::onPrepare(AudioContext ctx){
    sampleRate_ = ctx.sampleRate ;
    auto* params = getCapability<Capability::Parameters>();
    params->setLimits(ParameterType::FREQUENCY, {0.0, sampleRate_ * 0.495} );
}

void Oscillator::processFrame(const AudioAccessor& accessor, size_t frame) noexcept {
    Waveform wf = Waveform::from_uint8(waveform_.value());
    double sample ;
    
    if ( wf == Waveform::NOISE ){
        sample = NoiseGenerator::sample();
    } else {
        sample = osc_.process(
            wf,
            frequency_.modulatedValue(),
            phase_.modulatedValue(),
            sampleRate_
        );
    }
    
    sample *= amplitude_.modulatedValue();
    accessor.output(0)[frame] = sample ;
}

double Oscillator::modulate(double, ModulationData*) const { 
    return currentSample();
}