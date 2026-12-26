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

#include "core/AudioDevice.hpp"
#include "capabilities/AudioIO.hpp" // IWYU pragma: keep
#include "containers/LockFreeRingBuffer.hpp"
#include "config/Config.hpp"
#include "interfaces/AudioProcessor.hpp"

#include <nlohmann/adl_serializer.hpp>
#include <spdlog/spdlog.h> 
#include <samplerate.h>

AudioDevice::AudioDevice(const RtAudio::DeviceInfo& info, Mode mode):
    DeviceNode(info.ID),
    AudioProcessor(),
    mode_(mode),
    itf_(),
    info_(info),
    inputParams_(std::nullopt),
    outputParams_(std::nullopt),
    options_(),
    bufferSize_(Config::get<uint32_t>("audio.buffer_size").value()),
    sampleRate_(0),
    globalRate_(Config::get<uint32_t>("audio.sample_rate").value()),
    matchesGlobalRate_(true),
    resampleRatio_(1.0)
{
    switch (mode_){
    case ADC:
        setDefaultInputParams();
        break;
    case DAC:
        setDefaultOutputParams();
        break;
    case ADAC:
        setDefaultInputParams();
        setDefaultOutputParams();
        break;
    }

    addCapability<Capability::AudioIO>(*this, inboundChannels(), outboundChannels());
}

const RtAudio::DeviceInfo& AudioDevice::info() const {
    return info_ ;
}

AudioDevice::Mode AudioDevice::mode() const {
    return mode_ ;
}

bool AudioDevice::isOutputDevice() const {
    return mode_ == DAC || mode_ == ADAC ;
}

bool AudioDevice::isInputDevice() const {
    return mode_ == ADC || mode_ == ADAC ;
}

uint32_t AudioDevice::inboundChannels() const {
    return inputParams_ ? inputParams_->nChannels : 0 ;
}

uint32_t AudioDevice::outboundChannels() const {
    return outputParams_ ? outputParams_->nChannels : 0 ;
}

uint32_t AudioDevice::bufferSize() const {
    return bufferSize_ ;
}

uint32_t AudioDevice::sampleRate() const {
    return sampleRate_ ;
}

bool AudioDevice::isGlobalSampleRate() const {
    return matchesGlobalRate_ ;
}

void AudioDevice::setDefaultInputParams(){
    if ( !inputParams_ ) inputParams_.emplace();

    inputParams_->deviceId = info_.ID ;
    inputParams_->nChannels = info_.inputChannels ;
    inputParams_->firstChannel = 0 ;

    if ( inputParams_->nChannels > 8 ){
        SPDLOG_WARN(
            "Selected device '{}' reported {} input channels. "
            "Limiting to one channel.",
            info_.name,
            inputParams_->nChannels
        );

        inputParams_->nChannels = 1 ;
    }
}

void AudioDevice::setDefaultOutputParams(){
    if ( !outputParams_ ) outputParams_.emplace();

    outputParams_->deviceId = info_.ID ;
    outputParams_->nChannels = info_.outputChannels ;
    outputParams_->firstChannel = 0 ;

    if ( outputParams_->nChannels > 8 ){
        SPDLOG_WARN(
            "Selected device '{}' reported {} output channels. "
            "Limiting to two channels.",
            info_.name,
            outputParams_->nChannels
        );

        outputParams_->nChannels = 2 ;
    }
}

LockFreeRingBuffer<double>& AudioDevice::inboundBuffer(size_t channel){
    return inboundStorage_.at(channel);
}

LockFreeRingBuffer<double>& AudioDevice::outboundBuffer(size_t channel){
    return outboundStorage_.at(channel);
}

std::vector<double>& AudioDevice::outboundScratch(size_t channel){
    return outboundScratch_.at(channel);
}

bool AudioDevice::init(){
    if ( running_ ) return false ;

    globalRate_ = Config::get<uint32_t>("audio.sample_rate").value();

    if ( globalRate_ == 0 ){
        SPDLOG_ERROR("Global sample rate cannot be zero.");
        return false ;
    }

    const auto& rates = info_.sampleRates ;

    matchesGlobalRate_ = std::find(
        rates.begin(), 
        rates.end(), 
        globalRate_
    ) != rates.end();

    if ( matchesGlobalRate_ ){
        sampleRate_ = globalRate_ ;
    } else {
        sampleRate_ = info_.preferredSampleRate ;

        if ( sampleRate_ == 0 ){
            SPDLOG_ERROR(
                "Device '{}' has no valid preferred sample rate.",
                info_.name
            );
            return false ;
        }

        SPDLOG_WARN(
            "Global sample rate of {} is not supported by device '{}'. "
            "Using preferred rate {} and enabling resampling.",
            globalRate_,
            info_.name,
            sampleRate_
        );

        if ( isInputDevice() && !initResample() ) return false ;
    }

    options_.flags = RTAUDIO_SCHEDULE_REALTIME ;
    options_.priority = 50 ;

    return true ;
}

bool AudioDevice::initResample(){
    const size_t channels = inboundChannels();

    if ( channels == 0 ){
        SPDLOG_ERROR(
            "Cannot initialize resampler for '{}': no input channels.",
            info_.name
        );
        return false ;
    }

    resampleRatio_ = static_cast<double>(globalRate_) / sampleRate_;

    int err = 0 ;
    resampleSrc_.reset(
        src_new(
            SRC_SINC_MEDIUM_QUALITY,
            static_cast<int>(channels),
            &err
        )
    );

    if ( !resampleSrc_ ){
        SPDLOG_ERROR(
            "src_new failed for '{}': {}",
            info_.name,
            src_strerror(err)
        );
        return false ;
    }

    return true ;
}

void AudioDevice::allocateBuffers(){
    const size_t inChannels = inboundChannels();
    const size_t outChannels = outboundChannels();

    const size_t ringBufferSize = Config::get<size_t>("audio.input_ring_size").value();

    inboundStorage_.clear();
    outboundStorage_.clear();

    for ( size_t i = 0; i < inChannels; ++i ){
        inboundStorage_.emplace_back(ringBufferSize);
    }
        
    for ( size_t i = 0; i < outChannels; ++i ){
        outboundStorage_.emplace_back(ringBufferSize);
    }
        
    outboundScratch_.assign(
        outChannels,
        std::vector<double>(MAX_CALLBACK_FRAMES, 0.0)
    );

    if ( isInputDevice() ){
        resampleScratchInp_.assign(
            bufferSize_ * inChannels,
            0.0f
        );

        const size_t maxOut = static_cast<size_t>(
            std::ceil(
                MAX_CALLBACK_FRAMES * resampleRatio_ *
                (1.0 + MAX_RESAMPLE_RATIO_DEVIATION)
            )
        ) + NUM_RESAMPLE_SLACK_FRAMES ;

        resampleScratchOut_.assign(
            maxOut * inChannels,
            0.0f
        );
    }
}

bool AudioDevice::start(RtAudioCallback callback){
    if ( running_ ) return false ;

    try {
        itf_.openStream(
            outputParams_ ? &outputParams_.value() : nullptr,
            inputParams_ ? &inputParams_.value() : nullptr,
            RTAUDIO_FLOAT64,
            sampleRate_,
            &bufferSize_,
            callback,
            this,
            &options_
        );

        if ( bufferSize_ == 0 || bufferSize_ > MAX_CALLBACK_FRAMES ){
            SPDLOG_ERROR(
                "Device '{}' negotiated unsupported buffer size: {}",
                info_.name, bufferSize_
            );
            itf_.closeStream();
            return false ;
        }

        allocateBuffers();
        running_ = true ;
        itf_.startStream();
        return true ;
    } catch (const RtAudioErrorType& e){
        running_ = false ;

        SPDLOG_ERROR(
            "Failed to start device '{}'",
            info_.name
        );

        try {
            if ( itf_.isStreamOpen() ) itf_.closeStream();
        } catch (const std::exception& e){
            SPDLOG_ERROR(
                "Failed to close stream for '{}'.",
                info_.name
            );
        }

        return false ;

    } catch (const std::exception& e){
        running_ = false ;

        SPDLOG_ERROR(
            "Unexpected error starting '{}': {}",
            info_.name,
            e.what()
        );

        try {
            if ( itf_.isStreamOpen() ) itf_.closeStream();
        } catch (const std::exception& e){}

        return false ;
    }
}

void AudioDevice::stop(){
    running_ = false ;

    try {
        if ( itf_.isStreamRunning() ) itf_.stopStream();
        if ( itf_.isStreamOpen() ) itf_.closeStream();
    } catch (const RtAudioErrorType& e){
        SPDLOG_ERROR(
            "Error stopping device '{}'",
            info_.name
        );
    }
}

bool AudioDevice::running() const {
    return running_.load(std::memory_order_relaxed);
}

size_t AudioDevice::resample(
    const double* in,
    size_t frames,
    size_t nChannels
){
    if (
        !in ||
        !resampleSrc_ ||
        nChannels == 0 ||
        frames > MAX_CALLBACK_FRAMES
    ){
        return 0 ;
    }

    const size_t inputSamples = frames * nChannels ;

    if ( inputSamples > resampleScratchInp_.size() ) return 0 ;

    std::transform(
        in,
        in + inputSamples,
        resampleScratchInp_.begin(),
        [](double sample){
            return static_cast<float>(sample);
        }
    );

    SRC_DATA data{};

    data.data_in = resampleScratchInp_.data();
    data.input_frames = static_cast<long>(frames);

    data.data_out = resampleScratchOut_.data();

    data.output_frames = static_cast<long>(
        resampleScratchOut_.size() / nChannels
    );

    data.src_ratio = resampleRatio_ ;
    data.end_of_input = 0 ;

    const int err = src_process(resampleSrc_.get(), &data);

    if ( err != 0 ) return 0 ;

    if ( data.input_frames_used != static_cast<long>(frames) ) return 0 ;

    return static_cast<size_t>(data.output_frames_gen);
}

void AudioDevice::pushToRingBuffer(
    const auto* data,
    size_t frames
){
    const size_t channels = inboundChannels();

    if (!data || channels == 0) return ;

    for ( auto& buffer : inboundStorage_ ){
        if ( buffer.writeSpace() < frames ) return ;
    }

    for ( size_t i = 0; i < channels; ++i ){
        inboundStorage_[i].pushStrided(
            data + i,
            channels,
            frames
        );
    }
}

void AudioDevice::processFrame(AudioAccessor&, size_t) noexcept {
}

void AudioDevice::flushOutputBlock(size_t frames){
    AudioAccessor& acc = accessor();
    
    for ( size_t ch = 0; ch < acc.numOutputs(); ++ch ){
        auto buf = acc.output(ch);    
        auto& ring = outboundStorage_[ch];

        const size_t available = ring.pop(buf.data(), frames);
        
        // handle underrun
        if ( available < frames ){
            std::fill(
                buf.begin() + available,
                buf.begin() + frames,
                0.0
            );
        }
    }
}

void nlohmann::adl_serializer<AudioDevice>::to_json(json& j, const AudioDevice& dev){
    j["node"]            = dev.nodeContext();
    j["input_channels"]  = dev.inboundChannels();
    j["output_channels"] = dev.outboundChannels();
    
    uint32_t sampleRate = dev.sampleRate();
    if ( sampleRate ) j["sampleRate"] = sampleRate ;

    uint32_t bufSize = dev.bufferSize();
    if ( bufSize ) j["bufferSize"] = bufSize ;
}