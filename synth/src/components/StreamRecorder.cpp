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

#include "components/StreamRecorder.hpp"

#include "capabilities/BufferIO.hpp" // IWYU pragma: keep
#include "capabilities/AudioProbe.hpp" // IWYU pragma: keep
#include "capabilities/Parameters.hpp" // IWYU pragma: keep

#include "meta/ComponentRegistry.hpp"
#include "api/StreamingApiHandler.hpp"
#include "config/Config.hpp"

StreamRecorder::StreamRecorder(int id, [[maybe_unused]] StreamRecorderConfig):
    Node(id, NodeType::COMPONENT),
    ComponentInfo(ComponentType::StreamRecorder),
    AudioAnalyzer(
        Config::get<unsigned int>("analysis.stream_recorder.capture_size").value(),
        Config::get<unsigned int>("analysis.stream_recorder.result_size").value()
    ),
    BufferProcessor(),
    ParameterObserver(),
    record_(createSlotAccessor<ParameterType::RECORD>())
{
    addCapability<Capability::BufferIO>(*this, 0, 1);

    size_t inputs = ComponentRegistry::getComponentDescriptor(componentType()).numSignalInputs ;
    size_t bufSize = Config::get<int>("analysis.ring_buffer_size").value_or(480000);
    addCapability<Capability::AudioProbe>(
        nodeContext(), *this, 
        *StreamingApiHandler::instance(),
        inputs, bufSize
    );

    auto& params = addCapability<Capability::Parameters>(this);
    params.addUnitParameter(ParameterType::RECORD); 
    params.bindSlot<ParameterType::RECORD>(record_, 0);
    params.observe(ParameterType::RECORD);
    params.freezeParameterCreation();
}

size_t StreamRecorder::analyze(size_t, std::span<const float> input, std::span<float> output){
    if ( !record_.value() ) return 0 ;

    // samples go straight in to output
    std::copy(input.begin(), input.end(), output.begin());

    // also copy it into our output buffer
    auto out = bufferOutput(0);
    size_t currentSize = out.size();
    size_t newFrames = input.size();
    size_t newSize = currentSize + newFrames ; 
    out.resize(newSize);
    std::copy(input.begin(), input.end(), out.begin() + currentSize);
    return output.size();
}

void StreamRecorder::processBuffer(){
    // this is a no-op, buffer is filled during analysis, buffer is sent downstream on parameter change
}

void StreamRecorder::onParameterChanged(ParameterType p, uint16_t slot){
    bool recording = record_.value();

    if ( recording ){
        setAllBufferStatus(BufferStatus::NotReady);
    } else {
        setAllBufferStatus(BufferStatus::Ready);
    }
    publishOutputs();
}