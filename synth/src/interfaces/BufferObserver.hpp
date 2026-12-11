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

#ifndef BUFFER_OBSERVER_HPP_
#define BUFFER_OBSERVER_HPP_

#include "interfaces/BufferRW.hpp"
#include "interfaces/IOObserver.hpp"
#include "routing/ConnectionSet.hpp"

// forward declarations
class BufferIO ;

class BufferObserver : public IOObserver {
public:
    // public event handles
    virtual void onBufferConnected(){ onBufferUpdated(); }
    virtual void onBufferDisconnected(){ onBufferUpdated(); }
    virtual void onBufferUpdated(){}

    virtual void onOutputChannelReady(){};
    
    virtual ~BufferObserver() = default ;

protected:
    BufferObserver();

    size_t maxBufferSize() const ;
    double aggregateBuffers(size_t position) const ;

private:
    friend BufferIO ;
    ConnectionSet<BufferIO> buffers_ ;

};

#endif // BUFFER_OBSERVER_HPP_