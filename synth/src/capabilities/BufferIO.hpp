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

#ifndef BUFFER_IO_HPP_
#define BUFFER_IO_HPP_

#include "capabilities/Capability.hpp"
#include "capabilities/IO.hpp"
#include "interfaces/BufferProcessor.hpp"
#include "observe/BufferObserver.hpp"
#include "routing/ConnectionHandlerImpl.hpp"
#include "routing/ConnectionTraits.hpp"
#include "status/FileStatus.hpp"
#include <sndfile.h>

// forward declarations
class BufferIO ; 

template <> struct ConnectionTraits<BufferIO> {
    static constexpr bool inputEdge = true ; 
    static constexpr bool outputEdge = true ; 
    static constexpr bool observer = true ; 
    static constexpr bool modulation = false ; 

    using TObserver = BufferObserver ;

    static constexpr std::array supportedTypes {
        ConnectionType::Buffer
    };

    static constexpr std::array supportedSockets {
        SocketType::BufferInbound,
        SocketType::BufferOutbound
    };
};

class BufferIO : 
    public Capability,
    public IO,
    public ConnectionHandlerImpl<BufferIO>
{
private:
    enum class Event { Connected, Disconnected, Updated};

    BufferProcessor& processor_ ;
    std::vector<std::vector<BufferObserver*>> observers_ ;

    std::vector<std::vector<double>> outputs_ ;
    std::vector<BufferStatus> status_ ;

    std::vector<std::vector<BufferRead>> inputViews_ ;
    std::vector<BufferRead>              outputViews_ ;

    double sampleRate_ ;

public:
    // constructor for standard object. processor as reference to force valid
    BufferIO(Node& parent, BufferProcessor& processor, size_t inputs, size_t outputs);

    void prepare(AudioContext audio);

    BufferIO(const BufferIO&) = delete ;
    BufferIO& operator=(const BufferIO&) = delete ;

    FileStatus exportBuffer(std::string savePath);

private:
    friend class BufferProcessor ;
    friend class BufferObserver ;

    // start friend methods
    std::span<const BufferRead> inputView(size_t channel) const ;
    void rebuildInputViews(size_t channel);

    BufferRead outputView(size_t channel) const ;
    void rebuildOutputView(size_t channel);

    BufferResize outputResize(size_t channel);
    // end friend methods

    void process(Event e, size_t changedInput);
    void notifyObservers(Event e, size_t changedInput) const ;
    
    void publishOutputs();
    void notifyDownstream(); 
    

    size_t maxBufferFrames() const ;
    std::vector<double> interleavedBuffers(const SF_INFO& info) const ;

    void setStatus(size_t channel, BufferStatus s);
    void setAllStatus(BufferStatus s);
};

template<>                                  
struct CapabilityTraits<Capability::BufferIO>{  
    using Type = BufferIO ;
};


#endif // BUFFER_IO_HPP_