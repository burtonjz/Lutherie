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

#include "interfaces/BufferProcessor.hpp"
#include "capabilities/BufferIO.hpp"


size_t BufferProcessor::numInputs() const {
    return io_->numInputs();
}

size_t BufferProcessor::numOutputs() const {
    return io_->numOutputs();
}

std::span<const BufferRead> BufferProcessor::bufferInputs(size_t channel) const {
    return io_->inputView(channel);
}

size_t BufferProcessor::maxInputSize(size_t channel) const {
    size_t max = 0 ;
    for ( auto buf : bufferInputs(channel) ){
        max = std::max(max, buf.size());
    }
    return max ;
}

BufferResize BufferProcessor::bufferOutput(size_t channel) const {
    return io_->outputResize(channel);
}

void BufferProcessor::setBufferStatus(size_t channel, BufferStatus s){
    io_->setStatus(channel, s);
}

void BufferProcessor::setAllBufferStatus(BufferStatus s){
    io_->setAllStatus(s);
}

void BufferProcessor::publishOutputs(){
    io_->publishOutputs();
}