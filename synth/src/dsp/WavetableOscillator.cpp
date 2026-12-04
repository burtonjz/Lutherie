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

#include "dsp/WavetableOscillator.hpp"
#include "dsp/Wavetable.hpp"

double WavetableOscillator::process(Waveform waveform, double frequency, double phaseOffset, double sampleRate) noexcept {
    auto table = Wavetable::get(waveform);

    double lookupPhase = wrap(currentPhase_ + phaseOffset);

    // interpolate
    double idx = lookupPhase * (table.size() - 1);
    int floor = std::floor(idx);
    double frac = idx - floor ;
    
    double sample = (1.0 - frac) * table[floor] 
        + frac * table[floor + 1];

    // tick
    currentPhase_ += frequency / sampleRate ;
    currentPhase_ = wrap(currentPhase_);

    return sample ;
}

double WavetableOscillator::wrap(double phase) noexcept {
    return phase - std::floor(phase);
}

void WavetableOscillator::reset(double phase){
    currentPhase_ = wrap(phase);
}
