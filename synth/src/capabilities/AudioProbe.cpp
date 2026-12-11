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

#include "capabilities/AudioProbe.hpp"

AudioProbe::AudioProbe(
    Node& parent,
    AudioAnalyzer& analyzer, DataSink& sink, 
    size_t numInputs, size_t bufferSize
):
    Capability(parent),
    analyzer_(analyzer),
    sink_(sink),
    numInputs_(numInputs),
    buffer_(),
    captureStorage_(numInputs, std::vector<float>(analyzer_.captureSize())),
    capture_(),
    scratch_(numInputs, std::vector<float>(analyzer_.hopSize())),
    result_(numInputs, std::vector<float>(analyzer_.resultSize()))
{
    for ( size_t ch = 0; ch < numInputs_; ++ch ){
        buffer_.emplace_back(
            std::make_unique<LockFreeRingBuffer<float>>(bufferSize)
        );

        capture_.emplace_back(
            std::span<float>{captureStorage_[ch]}
        );
    }
}

void AudioProbe::onData(size_t ch, std::span<const double> data) noexcept {
    buffer_[ch]->push(data.data(), data.size());
}

void AudioProbe::processLoop(){
    size_t hopSize = analyzer_.hopSize();
    size_t windowStride = analyzer_.windowStride();

    for (size_t ch = 0; ch < numInputs_; ++ch){
        auto& buf = *buffer_[ch].get();
        auto& scratch = scratch_[ch];
        CaptureBuffer capture(capture_[ch]);
        auto& result = result_[ch];

        if ( buf.available() < hopSize ) continue ;
        if ( buf.pop(scratch.data(), hopSize) != hopSize ) continue ;

        assert(
            capture.append(
                std::span<const float>(scratch.data(), 
                hopSize)
            ) == hopSize
        );

        if ( !capture.full() ) continue ;

        size_t numProcessed = analyzer_.analyze(
            ch,
            capture.data(),
            result
        );

        // shift capture window (if no overlap, just resets capture)
        capture.advance(windowStride);

        if ( numProcessed == 0 ) continue ;

        const NodeContext& ctx = parentContext();
        DataApiHeader header = {
            .type = ctx.type,
            .id = static_cast<uint32_t>(ctx.id),
            .channel = static_cast<uint32_t>(ch),
            .size = numProcessed
        };

        sink_.onResult(header, result);
    }
}
