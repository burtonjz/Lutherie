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

#ifndef __HPP_ALL_COMPONENTS_
#define __HPP_ALL_COMPONENTS_

#include "types/ComponentType.hpp"

template <ComponentType Type> 
struct ComponentTypeTraits ;

template<ComponentType Type>
using ComponentType_t = typename ComponentTypeTraits<Type>::type ;

#include "components/ADSREnvelope.hpp"
template <> struct ComponentTypeTraits<ComponentType::ADSREnvelope> {
    using type = ADSREnvelope;
};

#include "components/BiquadFilter.hpp"
template <> struct ComponentTypeTraits<ComponentType::BiquadFilter> {
    using type = BiquadFilter;
};

#include "components/BufferReverser.hpp"
template <> struct ComponentTypeTraits<ComponentType::BufferReverser> {
    using type = BufferReverser;
};

#include "components/BufferStreamer.hpp"
template <> struct ComponentTypeTraits<ComponentType::BufferStreamer> {
    using type = BufferStreamer;
};

#include "components/Chopper.hpp"
template <> struct ComponentTypeTraits<ComponentType::Chopper> {
    using type = Chopper;
};

#include "components/Delay.hpp"
template <> struct ComponentTypeTraits<ComponentType::Delay> {
    using type = Delay;
};

#include "components/FileBuffer.hpp"
template <> struct ComponentTypeTraits<ComponentType::FileBuffer> {
    using type = FileBuffer;
};

#include "components/LinearFader.hpp"
template <> struct ComponentTypeTraits<ComponentType::LinearFader> {
    using type = LinearFader;
};

#include "components/MidiFilter.hpp"
template <> struct ComponentTypeTraits<ComponentType::MidiFilter> {
    using type = MidiFilter;
};

#include "components/MonophonicFilter.hpp"
template <> struct ComponentTypeTraits<ComponentType::MonophonicFilter> {
    using type = MonophonicFilter;
};

#include "components/Multiply.hpp"
template <> struct ComponentTypeTraits<ComponentType::Multiply> {
    using type = Multiply;
};

#include "components/Oscillator.hpp"
template <> struct ComponentTypeTraits<ComponentType::Oscillator> {
    using type = Oscillator;
};

#include "components/Oscilloscope.hpp"
template <> struct ComponentTypeTraits<ComponentType::Oscilloscope> {
    using type = Oscilloscope;
};

#include "components/Panner.hpp"
template <> struct ComponentTypeTraits<ComponentType::Panner> {
    using type = Panner;
};

#include "components/PolyOscillator.hpp"
template <> struct ComponentTypeTraits<ComponentType::PolyOscillator> {
    using type = PolyOscillator;
};

#include "components/Sequencer.hpp"
template <> struct ComponentTypeTraits<ComponentType::Sequencer> {
    using type = Sequencer;
};

#include "components/SpectrumAnalyzer.hpp"
template <> struct ComponentTypeTraits<ComponentType::SpectrumAnalyzer> {
    using type = SpectrumAnalyzer;
};

#include "components/StreamRecorder.hpp"
template <> struct ComponentTypeTraits<ComponentType::StreamRecorder> {
    using type = StreamRecorder;
};


#endif // __HPP_ALL_COMPONENTS_