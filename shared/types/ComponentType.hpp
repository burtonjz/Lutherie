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

#ifndef __COMPONENT_TYPE_HPP_
#define __COMPONENT_TYPE_HPP_

// X-Macro for components
#define COMPONENT_TYPE_LIST \
    X(ADSREnvelope) \
    X(BiquadFilter) \
    X(BufferReverser) \
    X(BufferStreamer) \
    X(Chopper) \
    X(Delay) \
    X(FileBuffer) \
    X(LinearFader) \
    X(MidiFilter) \
    X(MonophonicFilter) \
    X(Multiply) \
    X(Oscillator) \
    X(Oscilloscope) \
    X(Panner) \
    X(PolyOscillator) \
    X(Sequencer) \
    X(SpectrumAnalyzer) \
    X(StreamRecorder) \

enum class ComponentType {
    #define X(name) \
        name,
    COMPONENT_TYPE_LIST
    #undef X
    Unknown,
    N_COMPONENTS
};

constexpr int N_COMPONENT_TYPES = static_cast<int>(ComponentType::N_COMPONENTS) - 1 ;

#endif // __COMPONENT_TYPE_HPP_