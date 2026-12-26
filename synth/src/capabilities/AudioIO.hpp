/*
 * Copyright (C) 2025 Jared Burton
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

#ifndef AUDIO_IO_HPP_
#define AUDIO_IO_HPP_

#include "capabilities/Capability.hpp"
#include "capabilities/IO.hpp"
#include "contexts/AudioContext.hpp"
#include "interfaces/AudioProcessor.hpp"
#include "observe/AudioObserver.hpp"
#include "interfaces/BufferRW.hpp"
#include "routing/ConnectionHandler.hpp"
#include "routing/ConnectionHandlerImpl.hpp"

#include <cstddef>

class AudioIO ; 

template <> struct ConnectionTraits<AudioIO> {
    static constexpr bool inputEdge = true ; 
    static constexpr bool outputEdge = true ; 
    static constexpr bool observer = true ; 
    static constexpr bool modulation = false ; 

    using TObserver = AudioObserver ;

    static constexpr std::array supportedTypes {
        ConnectionType::Audio
    };

    static constexpr std::array supportedSockets {
        SocketType::AudioInbound,
        SocketType::AudioOutbound
    };
};

class AudioIO : 
    public Capability,
    public IO,
    public ConnectionHandlerImpl<AudioIO>
{
private:
    AudioProcessor& processor_ ;

    size_t currentFrame_ ;
    double sampleRate_ ;
    size_t bufferSize_ ;

    std::vector<std::vector<double>> input_ ; // aggregated per-sample
    std::vector<std::vector<double>> output_ ;

    std::vector<BufferRead> inputView_ ;
    std::vector<BufferRead> outputView_ ;
    std::vector<BufferWrite> outputWrite_ ;

    AudioAccessor accessor_ ;

public:
    AudioIO(Node& parent, AudioProcessor& processor, size_t inputs, size_t outputs);
    
    AudioIO(const AudioIO&) = delete ;
    AudioIO& operator=(const AudioIO&) = delete ;

    void prepare(AudioContext audio);

    double currentSample(size_t channel) const ;
    double lastSample(size_t channel) const ;

    BufferRead output(size_t channel) const ;

    void processFrame();

    void tick();
    
private:
    friend AudioProcessor ;

    void aggregateInputFrame();
    void notifyObservers();

    template <typename Span>
    static std::vector<Span> makeAccessor(std::vector<std::vector<double>>& src){
        std::vector<Span> views ;
        views.reserve(src.size());
        for (auto& v : src)
            views.emplace_back(v);
        return views ;
    }
};


template<>                                  
struct CapabilityTraits<Capability::AudioIO>{  
    using Type = AudioIO ;                     
};  

#endif // AUDIO_IO_HPP_