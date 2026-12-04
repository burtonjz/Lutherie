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

#ifndef __MODULE_OSCILLATOR_HPP_
#define __MODULE_OSCILLATOR_HPP_

#include "core/Node.hpp"
#include "dsp/WavetableOscillator.hpp"
#include "interfaces/AudioProcessor.hpp"
#include "interfaces/ComponentInfo.hpp"
#include "interfaces/ModulationSource.hpp"
#include "interfaces/ParameterAccessor.hpp"
#include "configs/OscillatorConfig.hpp"

class Oscillator : 
    public Node,
    public ComponentInfo,
    public AudioProcessor,
    public ModulationSource
{

private:
    WavetableOscillator osc_ ;
    size_t sampleRate_ ;
    
    SlotAccessor<ParameterType::WAVEFORM> waveform_ ;
    SlotAccessor<ParameterType::FREQUENCY> frequency_ ;
    SlotAccessor<ParameterType::PHASE> phase_ ;
    SlotAccessor<ParameterType::AMPLITUDE> amplitude_ ;
    

public:
    Oscillator(int id, OscillatorConfig cfg);

    Oscillator(const Oscillator&) = delete ;
    Oscillator& operator=(const Oscillator&) = delete ;
    Oscillator(Oscillator&&) = delete ;
    Oscillator& operator=(Oscillator&&) = delete ;

    // AUDIO PROCESSOR
    void processFrame(const AudioAccessor& accessor, size_t frame) noexcept override ;
    void onPrepare(AudioContext ctx) override ;

    // MODULATION SOURCE
    double modulate(double value, ModulationData* mdat ) const override ;
};

#endif // __MODULE_OSCILLATOR_HPP_