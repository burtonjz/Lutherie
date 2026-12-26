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

#ifndef AUDIO_DEVICE_HPP_
#define AUDIO_DEVICE_HPP_

#include "core/DeviceNode.hpp"
#include "containers/LockFreeRingBuffer.hpp"
#include "interfaces/AudioProcessor.hpp"

#include <rtaudio/RtAudio.h>
#include <deque>
#include <cstdint>
#include <optional>
#include <samplerate.h>

// forward declarations 
class AudioEngine ;

struct SrcDeleter {
    void operator()(SRC_STATE* state) const {
        if (state){
            src_delete(state);
        }
    }
};
using SrcPtr = std::unique_ptr<SRC_STATE, SrcDeleter> ;

class AudioDevice : 
    public DeviceNode,
    public AudioProcessor
{
public:
    enum Mode { DAC, ADC, ADAC };

private:
    Mode mode_ ;

    // rtaudio config
    RtAudio itf_ ;
    RtAudio::DeviceInfo info_ ;
    std::optional<RtAudio::StreamParameters> inputParams_ = std::nullopt ;
    std::optional<RtAudio::StreamParameters> outputParams_ = std::nullopt ;
    RtAudio::StreamOptions options_ ;

    // audio buffer / resampling
    uint32_t bufferSize_ = 0 ;
    uint32_t sampleRate_ = 0 ;
    uint32_t globalRate_ = 0 ;
    bool matchesGlobalRate_ = true ;
    std::atomic<bool> running_ = false ;

    double resampleRatio_ = 1.0 ;
    std::vector<float> resampleScratchInp_ ;
    std::vector<float> resampleScratchOut_ ;
    std::vector<std::vector<double>> outboundScratch_ ;
    SrcPtr resampleSrc_ ;

    // lock free queues for each channel
    std::deque<LockFreeRingBuffer<double>> outboundStorage_ ;
    std::deque<LockFreeRingBuffer<double>> inboundStorage_ ;

    static constexpr double MAX_RESAMPLE_RATIO_DEVIATION = 0.005 ; // extra room in resample output based on real time sample deviations
    static constexpr size_t NUM_RESAMPLE_SLACK_FRAMES = 16 ; // extra samples for carrying t
    static constexpr uint32_t MAX_CALLBACK_FRAMES = 8192 ; // application level authoritative max for buffer size

public:
    AudioDevice(const RtAudio::DeviceInfo& info, Mode conv);

    AudioDevice(const AudioDevice&) = delete ; 
    AudioDevice& operator=(const AudioDevice&) = delete ;

    AudioDevice(AudioDevice&&) = delete ;
    AudioDevice& operator=(AudioDevice&&) = delete ;

    Mode mode() const ;

    const RtAudio::DeviceInfo& info() const ;

    bool isInputDevice() const ;
    bool isOutputDevice() const ;

    uint32_t inboundChannels() const ;
    uint32_t outboundChannels() const ;

    uint32_t bufferSize() const ;
    uint32_t sampleRate() const ;
    bool isGlobalSampleRate() const ;

    std::vector<double>& outboundScratch(size_t channel);
    
    // state functions
    bool init();
    bool start(RtAudioCallback callback);
    void stop();
    bool running() const ;

    // AudioProcessor
    // this is a no-op. Inputs are handled by flushOutputBlock. Outputs go straight into callback buffer
    void processFrame(AudioAccessor& accessor, size_t frame) noexcept ;
    
private:
    friend AudioEngine ;
    LockFreeRingBuffer<double>& inboundBuffer(size_t channel);
    LockFreeRingBuffer<double>& outboundBuffer(size_t channel);

    void flushOutputBlock(size_t frames);

    bool initResample();
    
    void allocateBuffers();
    size_t resample(const double* in, size_t frames, size_t nChannels);
    void pushToRingBuffer(const auto* data, size_t frames);

    void setType(const RtAudio::DeviceInfo& info); 
    void setDefaultInputParams();
    void setDefaultOutputParams();
};

namespace nlohmann {
template <>
struct adl_serializer<AudioDevice> {
    static void to_json(json& j, const AudioDevice& dev);
};
} 

#endif // AUDIO_DEVICE_HPP_