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

#include "capabilities/AudioIO.hpp"
#include "core/Node.hpp"
#include "interfaces/AudioProcessor.hpp"
#include <spdlog/spdlog.h>

AudioIO::AudioIO(
    Node& parent, 
    AudioProcessor& processor,
    size_t inputs, size_t outputs
):
    Capability(parent),
    IO(inputs, outputs),
    processor_(processor),
    currentFrame_(0),
    sampleRate_(0),
    bufferSize_(0),
    input_(numInputs()),
    output_(numOutputs()),
    inputView_(),
    outputView_(),
    outputWrite_(),
    accessor_(inputView_, outputWrite_, bufferSize_, sampleRate_)
{
    processor_.io_ = this ;
}

void AudioIO::prepare(AudioContext audio){
    sampleRate_ = audio.sampleRate ;
    
    if ( audio.bufferSize == bufferSize_ ){
        processor_.onPrepare(audio);
        return ;
    } 
    bufferSize_ = audio.bufferSize ;

    for ( auto& inp : input_ ){
        inp.resize(audio.bufferSize);
    }

    for ( auto& out : output_ ){
        out.resize(audio.bufferSize);
    }

    inputView_   = makeAccessor<BufferRead>(input_);
    outputView_  = makeAccessor<BufferRead>(input_);
    outputWrite_ = makeAccessor<BufferWrite>(input_);

    accessor_ = AudioAccessor(
        inputView_, outputWrite_, 
        bufferSize_, sampleRate_
    );

    currentFrame_ = 0 ;
    processor_.onPrepare(audio);
}

double AudioIO::currentSample(size_t channel) const {
    return output_[channel][currentFrame_];
}

double AudioIO::lastSample(size_t channel) const {
    size_t last = currentFrame_ == 0
        ? bufferSize_ - 1
        : currentFrame_ - 1 ;

    return output_[channel][last];
}

BufferRead AudioIO::output(size_t channel) const {
    return outputView_[channel];
}

void AudioIO::processFrame(){
    parent()->onAudioIOProcessFrame();
    aggregateInputFrame();
    processor_.processFrame(accessor_, currentFrame_);
}

void AudioIO::tick(){
    bool bufferEnd = ++currentFrame_ == bufferSize_ ;
    if ( bufferEnd )  currentFrame_ = 0 ;
    
    processor_.onTick(currentFrame_);

    if ( bufferEnd ) notifyObservers();
}

void AudioIO::aggregateInputFrame(){
    for ( size_t ch = 0; ch < numInputs(); ++ch ){
        double& out = output_[ch][currentFrame_];
        forEachInputEdge(ch, [&](auto& edge){
            out += edge.io->lastSample(edge.channel);
        });
    } 
}

void AudioIO::notifyObservers(){
    for ( size_t ch = 0; ch < numOutputs(); ++ch ){
        forEachObserver(ch, [&](auto& obs){
             obs->onData(ch, outputView_[ch]);
        });
    }
}