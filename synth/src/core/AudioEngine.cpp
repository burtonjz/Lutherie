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

#include "core/AudioEngine.hpp"
#include "core/AudioDevice.hpp"
#include "core/NodeManager.hpp"
#include "capabilities/AudioIO.hpp"
#include "config/Config.hpp"
#include "types/ConnectionEndpoint.hpp"
#include "types/ConnectionType.hpp"
#include "types/NodeType.hpp"

#include <spdlog/spdlog.h>

AudioEngine* AudioEngine::instance(){
    static AudioEngine engine ;
    return &engine ;
}

AudioEngine::AudioEngine():
    chain_(),
    active_()
{}

AudioEngine::~AudioEngine(){
    stop();
    active_.clear();
    inputs_.clear();
    primary_ = nullptr ;
}

bool AudioEngine::prepare(){
    if ( !primary_ ){
        SPDLOG_ERROR(
            "Cannot prepare audio engine: primary device not set."
        );
        return false ;
    }

    // Preserve the configured rate if the primary device supports it.
    // Otherwise, fall back to its preferred sample rate.
    auto globalRate = Config::get<uint32_t>("audio.sample_rate").value();
    const auto& rates = primary_->info().sampleRates ;

    if (
        globalRate == 0 ||
        std::find(rates.begin(), rates.end(), globalRate) == rates.end()
    ){
        globalRate = primary_->info().preferredSampleRate ;
    }

    if ( globalRate == 0 ){
        SPDLOG_ERROR(
            "Primary device '{}' has no valid sample rate.",
            primary_->info().name
        );
        return false ;
    }
    Config::set("audio.sample_rate", globalRate);

    for ( auto& dev : active_ ){
        if ( !dev->init() ){
            SPDLOG_ERROR(
                "Failed to initialize audio device '{}'.",
                dev->info().name
            );
            return false ;
        }
    }

    initialized_ = true ;
    return true ;
}

void AudioEngine::start(){
    if ( running_ ) return ;

    if ( !prepare() ){
        SPDLOG_ERROR(
            "Cannot start engine. Prerequisites are not met."
        );
        return ;
    }

    // Start devices one by one.
    // If any device fails, stop everything already started.
    for ( auto& dev : active_ ){
        bool success = false ;
        switch (dev->mode()){
        case AudioDevice::ADAC:
            success = dev->start(AudioEngine::duplexCallback);
            break ;
        case AudioDevice::DAC:
            success = dev->start(AudioEngine::playbackCallback);
            break ;
        case AudioDevice::ADC:
            success = dev->start(AudioEngine::recordCallback);
            break ;
        }

        if ( !success ){
            SPDLOG_ERROR(
                "Failed to start audio device '{}'. "
                "Rolling back engine startup.",
                dev->info().name
            );

            stop();
            return ;
        }
    }

    running_ = true ;
}

void AudioEngine::stop(){
    for ( auto& dev : active_ ) dev->stop();
    running_ = false ;
}

void AudioEngine::reset(){
    chain_.reset();
}

bool AudioEngine::started() const {
    return running_ ;
}

AudioDevice::Mode AudioEngine::fromInfo(const RtAudio::DeviceInfo& info) const {
    if ( info.duplexChannels > 0 ) return AudioDevice::ADAC ;
    if ( info.outputChannels > 0 ) return AudioDevice::DAC ;
    return AudioDevice::ADC ;
}

AudioDevice* AudioEngine::activateDevice(uint32_t id, bool /*preferred*/){
    if ( started() ){
        SPDLOG_ERROR("Cannot activate new device while engine is running.");
        return nullptr ;
    }

    if ( !available_.contains(id) ){
        SPDLOG_ERROR(
            "Cannot activate device id {}. Device unknown or unavailable.",
            id
        );
        return nullptr ;
    }

    const auto& info = available_.at(id);
    AudioDevice::Mode mode = fromInfo(info);

    // Currently, only one output device is supported.
    // It serves as our global sampling rate.
    if ( primary_ ){
        switch (mode){
        case AudioDevice::DAC:
            SPDLOG_ERROR(
                "Cannot activate device '{}'. "
                "Primary output already set and device has no inputs.",
                info.name
            );
            return nullptr ;
        case AudioDevice::ADAC:
            SPDLOG_INFO(
                "Primary output already set. Device '{}' supports Duplex, "
                "but will be used for input only.",
                info.name
            );
            mode = AudioDevice::ADC ;
            break ;
        default:
            break ;
        }
    }

    active_.push_back(std::make_unique<AudioDevice>(info, mode));
    auto* dev = active_.back().get();

    if ( !primary_ && dev->isOutputDevice() ) primary_ = dev ;
    if ( dev->isInputDevice() ) inputs_.push_back(dev);
    initialized_ = false ;

    // TODO: Support a list of preferred devices.
    notifyDeviceActivated(dev);
    return dev ;
}

bool AudioEngine::deactivateDevice(uint32_t id){
    if ( started() ){
        SPDLOG_ERROR("Cannot deactivate device while engine is running.");
        return false ;
    }

    auto it = std::find_if(
        active_.begin(),
        active_.end(),
        [id](const auto& dev){
            return dev->info().ID == id ;
        }
    );

    if ( it == active_.end() ){
        SPDLOG_ERROR(
            "Cannot deactivate device id {}. "
            "Device not currently active.",
            id
        );
        return false ;
    }

    auto* dev = it->get();

    if ( dev == primary_ ) primary_ = nullptr ;

    // Remove non-owning input reference before destroying the device.
    std::erase(inputs_, dev);

    notifyDeviceDeactivated(dev);

    active_.erase(it);
    initialized_ = false ;
    return true ;
}

DeviceView AudioEngine::availableDevices(){
    RtAudio itf ;

    available_.clear();

    for ( auto id : itf.getDeviceIds() ){
        available_[id] = itf.getDeviceInfo(id);
    }

    return std::views::values(available_);
}

AudioDevice* AudioEngine::primaryDevice(){
    return primary_ ;
}

const std::vector<AudioDevice*>& AudioEngine::inputDevices() const {
    return inputs_ ;
}

int AudioEngine::duplexCallback(
    void* outputBuffer,
    void* inputBuffer,
    uint32_t nBufferFrames,
    [[maybe_unused]] double streamTime,
    [[maybe_unused]] RtAudioStreamStatus status,
    void* userData
){
    auto* dev = static_cast<AudioDevice*>(userData);

    if ( !dev->running() || nBufferFrames > dev->MAX_CALLBACK_FRAMES ){
        if ( outputBuffer ){
            std::fill_n(
                static_cast<double*>(outputBuffer),
                nBufferFrames * dev->outboundChannels(),
                0.0
            );
        }
        return 1 ;
    }

    if ( dev->isInputDevice() && inputBuffer ){
        const auto* input = static_cast<const double*>(inputBuffer);
        const size_t channels = dev->inboundChannels();

        auto pushToRing = [&](const auto* data, size_t frames){
            // Check all channels before writing any of them.
            for ( size_t c = 0; c < channels; ++c ){
                if ( dev->inboundBuffer(c).writeSpace() < frames ) return ;
            }

            for ( size_t c = 0; c < channels; ++c ){
                dev->inboundBuffer(c).pushStrided(
                    data + c,
                    channels,
                    frames
                );
            }
        };

        if ( dev->isGlobalSampleRate() ){
            pushToRing(input, nBufferFrames);
        } else {
            const size_t frames = dev->resample(
                input, 
                nBufferFrames, 
                channels
            );
            pushToRing(
                dev->resampleScratchOut_.data(),
                frames
            );
        }
    }

    if ( dev->isOutputDevice() && outputBuffer ){
        auto* output = static_cast<double*>(outputBuffer);
        if ( dev == AudioEngine::instance()->primaryDevice() ){
            processSignal(
                output,
                nBufferFrames,
                static_cast<int>(dev->sampleRate()),
                dev->outboundChannels()
            );
        } else {
            std::fill_n(
                output,
                nBufferFrames * dev->outboundChannels(),
                0.0
            );
        }
    }

    return 0 ;
}

int AudioEngine::playbackCallback(
    void* outputBuffer,
    [[maybe_unused]] void* inputBuffer,
    uint32_t nBufferFrames,
    [[maybe_unused]] double streamTime,
    [[maybe_unused]] RtAudioStreamStatus status,
    void* userData
){
    auto* dev = static_cast<AudioDevice*>(userData);
    auto* output = static_cast<double*>(outputBuffer);

    if ( !dev->running() || nBufferFrames > dev->MAX_CALLBACK_FRAMES ){
        if ( output ){
            std::fill_n(
                output,
                nBufferFrames * dev->outboundChannels(),
                0.0
            );
        }

        return 1 ;
    }

    if ( !output ) return 0 ;

    if ( dev == AudioEngine::instance()->primaryDevice() ){
        processSignal(
            output,
            nBufferFrames,
            static_cast<int>(dev->sampleRate()),
            dev->outboundChannels()
        );
    } else {
        std::fill_n(
            output,
            nBufferFrames * dev->outboundChannels(),
            0.0
        );
    }

    return 0 ;
}

int AudioEngine::recordCallback(
    [[maybe_unused]] void* outputBuffer,
    void* inputBuffer,
    uint32_t nBufferFrames,
    [[maybe_unused]] double streamTime,
    [[maybe_unused]] RtAudioStreamStatus status,
    void* userData
){
    auto* dev = static_cast<AudioDevice*>(userData);

    if ( !dev->running() ) return 1 ;
    if ( !inputBuffer ) return 0 ;

    const auto* input = static_cast<const double*>(inputBuffer);
    const size_t channels = dev->inboundChannels();

    auto pushToRing = [&](const auto* data, size_t frames){
        for ( size_t c = 0; c < channels; ++c ){
            if ( dev->inboundBuffer(c).writeSpace() < frames ) return ;
        }

        for ( size_t c = 0; c < channels; ++c ){
            dev->inboundBuffer(c).pushStrided(
                data + c,
                channels,
                frames
            );
        }
    };

    if ( dev->isGlobalSampleRate() ){
        pushToRing(input, nBufferFrames);
    } else {
        const size_t frames = dev->resample(
            input, 
            nBufferFrames, 
            channels
        );
        pushToRing(
            dev->resampleScratchOut_.data(),
            frames
        );
    }

    return 0 ;
}

void AudioEngine::onConnectionAdded(Node* ob, Node* ib, const ConnectionRequest& req){
    NodeManager* nm = NodeManager::instance();

    if ( req.type() != ConnectionType::Modulation ) return ;

    auto* obIO = nm->asCapability<Capability::AudioIO>(ob->nodeContext());
    auto* ibIO = nm->asCapability<Capability::AudioIO>(ib->nodeContext());

    if ( !obIO || !ibIO ) return ;

    chain_.setDependency(obIO, ibIO);
}

void AudioEngine::onConnectionRemoved(Node* ob, Node* ib, const ConnectionRequest& req){
    NodeManager* nm = NodeManager::instance();

    if ( req.type() != ConnectionType::Modulation ) return ;

    auto* obIO = nm->asCapability<Capability::AudioIO>(ob->nodeContext());
    auto* ibIO = nm->asCapability<Capability::AudioIO>(ib->nodeContext());

    if ( !obIO || !ibIO ) return ;

    chain_.removeDependency(obIO, ibIO);
}

void AudioEngine::processSignal(
    double* output,
    size_t frames,
    int sampleRate,
    size_t outputChannels
) noexcept {
    auto* engine = AudioEngine::instance();

    if ( !output || outputChannels == 0 || sampleRate <= 0 ) return ;

    // Start with silence. Any channels not written by the
    // signal graph remain silent.
    std::fill_n(
        output,
        frames * outputChannels,
        0.0
    );

    engine->prepareSourceDevices(frames);
    engine->processSignalChain(output, frames);
}

void AudioEngine::prepareSourceDevices(size_t frames) noexcept {
    for ( auto* dev : inputDevices() ){
        for ( size_t i = 0; i < dev->inboundChannels(); ++i ){
            auto& ring = dev->inboundBuffer(i);
            auto& scratch = dev->outboundScratch(i);

            const size_t size = ring.pop(
                scratch.data(),
                frames
            );

            if ( size < frames ){
                std::fill(
                    scratch.begin() + size,
                    scratch.begin() + frames,
                    0.0
                );
            }
        }
        dev->flushOutputBlock(frames);
    }
}

void AudioEngine::processSignalChain(double* output, size_t frames) noexcept {
    auto chain = chain_.signalChain();
    const size_t numOutputs = primary_->outboundChannels();
    
    notifyBlockStart({
        .sampleRate = primary_->sampleRate(), 
        .bufferSize = primary_->bufferSize()
    });

    for ( size_t frame = 0; frame < frames; ++frame ){
        notifyFrameStart();
        for ( AudioIO*  io : chain ){
            io->processFrame();
            io->tick();
        }

        for ( size_t ch = 0 ; ch < numOutputs; ++ch ){
            double& o = output[frame * numOutputs + ch];
            const ConnectionSet<AudioIO>* sinks = chain_.sinks({.io=primary_, .channel=ch});
            if ( !sinks ) continue ;
            for ( const auto& [io, ioCh] : *sinks ){
                o += io->lastSample(ioCh);
            }
        }
        notifyFrameEnd();
    }
    notifyBlockEnd();
}