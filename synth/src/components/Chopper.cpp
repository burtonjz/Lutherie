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

#include "components/Chopper.hpp"
#include "capabilities/BufferIO.hpp"   // IWYU pragma: keep
#include "capabilities/Parameters.hpp" // IWYU pragma: keep
#include "meta/ComponentRegistry.hpp"
#include "types/ComponentType.hpp"

Chopper::Chopper(int id):
    ComponentNode(id),
    ComponentInfo(ComponentType::Chopper),
    BufferProcessor(),
    ParameterObserver(),
    sample_(createParameterAccessor()),
    begin_(createSlotAccessor<ParameterType::SAMPLE>()),
    end_(createSlotAccessor<ParameterType::SAMPLE>())
{
    addCapability<Capability::BufferIO>(*this, 1, 1);

    auto& params = addCapability<Capability::Parameters>(this);

    params.addCollection(
        ComponentRegistry
            ::getComponentDescriptor(ComponentType::Chopper)
            .collection.value()
    );

    params.bindParameter(sample_, ParameterType::SAMPLE);
    params.observe(ParameterType::SAMPLE);

    sample_.bindSlot(begin_, 0);
    sample_.bindSlot(end_, 1);

    params.freezeParameterCreation();
}

void Chopper::processBuffer(){
    static constexpr ParameterType p = ParameterType::SAMPLE ;
    using ValueType = ParameterTraits<p>::ValueType ;

    setAllBufferStatus(BufferStatus::NotReady);

    auto inpSize = bufferInputs(0).size();

    // this will trigger on parameter changed to repopulate buffer
    if ( inpSize > 0 ){
        ValueType lastSample = inpSize - 1 ;
        sample_.setLimits({0, lastSample});
        begin_.setValue(0, false);
        end_.setValue(lastSample, true);
    } else {
        sample_.setLimits({0, 0});
        begin_.setValue(0, false);
        end_.setValue(0, true);
    }
}


void Chopper::onParameterChanged(ParameterType p, uint16_t){
    if ( p != ParameterType::SAMPLE ) return ;
    
    auto inp = bufferInputs(0);
    auto out = bufferOutput(0);

    size_t start =  begin_.value();
    size_t end = end_.value();

    if ( inp.empty() || end <= start ){
        SPDLOG_WARN("parameter update received, but inbound buffer is empty.");
        out.clear();
        setAllBufferStatus(BufferStatus::Ready);
        return ;
    }

    size_t outSize = std::min(end - start, maxInputSize(0));

    out.resize(outSize);
    BufferWrite outBuf = out.write();

    std::fill(outBuf.begin(), outBuf.end(), 0.0);
    for ( const auto& buf : inp ){
        size_t bufSize = buf.size();
        if ( bufSize <= start ) continue ;

        size_t count = std::min(outSize, bufSize - start);
        for ( size_t i = 0; i < count; ++i ){
            outBuf[i] += buf[start + i];
        }
    }

    SPDLOG_DEBUG(
        "Chopper buffer updated: startSample={}, endSample={}, size={}", 
        start, end, out.size()
    );
    setAllBufferStatus(BufferStatus::Ready);
}