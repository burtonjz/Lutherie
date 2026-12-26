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

#ifndef AUDIO_ENGINE_HPP_
#define AUDIO_ENGINE_HPP_

#include "core/AudioDevice.hpp"
#include "observe/ConnectionObserver.hpp"
#include "observe/DeviceObserver.hpp"
#include "observe/SignalFlowObserver.hpp"
#include "routing/SignalChain.hpp"

#include <cstdint>
#include <rtaudio/RtAudio.h>

using DeviceMap = std::unordered_map<uint32_t, RtAudio::DeviceInfo> ;
using DeviceView = std::ranges::values_view<std::ranges::ref_view<DeviceMap>> ;

class AudioEngine : 
    public ConnectionObserver,
    public DeviceObserverHandler,
    public SignalFlowObserverHandler
{
private:
    SignalChain chain_ ;

    AudioDevice* primary_ = nullptr ; // playback device, responsible for global sample rate
    std::vector<std::unique_ptr<AudioDevice>> active_ ;
    std::vector<AudioDevice*> inputs_ ;

    DeviceMap available_ ;

    bool initialized_ = false ;
    bool running_ = false ;

    explicit AudioEngine();
    ~AudioEngine();

public:
    static AudioEngine* instance();

    AudioEngine(const AudioEngine&) = delete ;
    AudioEngine& operator=(const AudioEngine&) = delete ;
    AudioEngine(AudioEngine&&) = delete ;
    AudioEngine& operator=(AudioEngine&&) = delete ;

    // void initialize();
    void start();
    void stop();
    void reset();

    bool started() const ;

    DeviceView availableDevices();
    AudioDevice* primaryDevice();
    const std::vector<AudioDevice*>& inputDevices() const ;

    AudioDevice* activateDevice(uint32_t id, bool preferred = false);
    bool deactivateDevice(uint32_t id);
    

    // callbacks based on device type
    static int duplexCallback(
        void* outputBuffer,
        void* inputBuffer,
        uint32_t nBufferFrames,
        double streamTime,
        RtAudioStreamStatus status,
        void* userData
    );

    static int playbackCallback(
        void* outputBuffer,
        void* inputBuffer,
        uint32_t nBufferFrames,
        double streamTime,
        RtAudioStreamStatus status,
        void* userData
    );

    static int recordCallback(
        void* outputBuffer,
        void* inputBuffer,
        uint32_t nBufferFrames,
        double streamTime,
        RtAudioStreamStatus status,
        void* userData
    );

    // Connection Observer
    void onConnectionAdded(Node* ob, Node* ib, const ConnectionRequest& req) override ;
    void onConnectionRemoved(Node* ob, Node* ib, const ConnectionRequest& req) override ;

private:
    bool prepare();

    static void processSignal(
        double* output,
        size_t frames,
        int sampleRate,
        size_t outputChannels
    ) noexcept ;

    void prepareSourceDevices(size_t frames) noexcept ;
    void processSignalChain(double* output, size_t frames) noexcept ;
    void startup(AudioDevice* dev);
    void cleanup(AudioDevice* dev);

    AudioDevice::Mode fromInfo(const RtAudio::DeviceInfo& info) const ;
};

#endif // AUDIO_ENGINE_HPP_