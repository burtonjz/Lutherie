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

#ifndef WAVETABLE_OSCILLATOR_HPP_
#define WAVETABLE_OSCILLATOR_HPP_

#include "types/Waveform.hpp"

class WavetableOscillator {
private:
    double currentPhase_ = 0.0 ;
    double currentOutput_ = 0.0 ;

public:
    WavetableOscillator();

    double process(Waveform waveform, double frequency, double phaseOffset, double sampleRate) noexcept ;
    void reset(double phase = 0.0);

private:
    static double wrap(double phase) noexcept ;

};

#endif // WAVETABLE_OSCILLATOR_HPP_