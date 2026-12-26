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

#ifndef BUFFER_PROCESSOR_HPP_
#define BUFFER_PROCESSOR_HPP_

#include "contexts/AudioContext.hpp"
#include "interfaces/BufferRW.hpp"
#include "status/BufferStatus.hpp"

class BufferProcessor {
public:
    /* 
    process can be called from BufferIO (on a notifyDownstream event)
    it is expected that a processor sets the BufferStatus in this function.

    process can also be called directly (e.g., a source buffer)
    in this case, the caller should also call publishOutputs itself
    if it wants to inform downstream objects.
    */
    virtual void processBuffer() = 0 ;

    virtual void onInputUpdated(size_t /*ch*/){
        return processBuffer();
    }

    virtual void onInputConnected(size_t /*ch*/){
        return processBuffer();
    }

    virtual void onInputDisconnected(size_t /*ch*/){
        return processBuffer();
    }

    virtual void onPrepare(AudioContext){}
    
    size_t numInputs() const ;
    size_t numOutputs() const ;

    std::span<const BufferRead> bufferInputs(size_t channel) const ;
    size_t maxInputSize(size_t channel) const ;
    BufferResize bufferOutput(size_t channel) const ;

    void setBufferStatus(size_t channel, BufferStatus s);
    void setAllBufferStatus(BufferStatus s);


    void publishOutputs();

    virtual ~BufferProcessor() = default ;

private:
    friend class BufferIO ;
    BufferIO* io_ ;
 
};



#endif // BUFFER_PROCESSOR_HPP_