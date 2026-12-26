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

#ifndef AUDIO_PROBE_HPP_
#define AUDIO_PROBE_HPP_

#include "observe/AudioObserver.hpp"
#include "interfaces/AudioAnalyzer.hpp"
#include "capabilities/Capability.hpp"
#include "interfaces/DataSink.hpp"
#include "containers/CaptureBuffer.hpp"
#include "containers/LockFreeRingBuffer.hpp" 

class AudioProbe : 
    public Capability, 
    public AudioObserver 

{
private:
    AudioAnalyzer& analyzer_ ;
    DataSink& sink_ ;

    size_t numInputs_ ;

    // per input channel
    std::vector<std::unique_ptr<LockFreeRingBuffer<float>>> buffer_ ;
    std::vector<std::vector<float>> captureStorage_ ;
    std::vector<CaptureBuffer> capture_ ;
    std::vector<std::vector<float>> scratch_ ;
    std::vector<std::vector<float>> result_ ;

public:
    explicit AudioProbe(
        Node& parent,
        AudioAnalyzer& analyzer, 
        DataSink& sink,
        size_t numInputs, 
        size_t bufferSize
    );

    void onData(size_t ch, std::span<const double> data) noexcept override ;

private:
    void processLoop();
  
};

template<>                                  
struct CapabilityTraits<Capability::AudioProbe>{  
    using Type = AudioProbe ; 
}; 

#endif // AUDIO_PROBE_HPP_