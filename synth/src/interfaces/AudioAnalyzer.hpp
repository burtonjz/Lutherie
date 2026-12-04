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


#ifndef PROBE_HPP_
#define PROBE_HPP_

#include "contexts/AudioContext.hpp"

#include <cstddef>
#include <cstring>
#include <span>
#include <stdexcept>

class AudioAnalyzer {
public:
    AudioAnalyzer(size_t captureSize, size_t resultSize, size_t hopSize = 0, size_t windowStride = 0):
        captureSize_(captureSize),
        hopSize_(hopSize ? hopSize : captureSize),
        windowStride_(windowStride ? windowStride : captureSize),
        resultSize_(resultSize)
    {
        if ( hopSize_ == 0 ){
            throw std::invalid_argument("hop size must be greater than 0.");
        }

        if ( captureSize_ == 0 ){
            throw std::invalid_argument("capture size must be greater than 0.");
        }

        if ( captureSize_ % hopSize_ != 0){
            throw std::invalid_argument("capture size must be a multiple of hop size.");
        }

        if ( windowStride_ == 0 ){
            throw std::invalid_argument("window stride must be greater than 0.");
        }

        if ( windowStride_ > captureSize_ ){
            throw std::invalid_argument("window stride must be smaller than capture size.");
        }

        if ( windowStride_ % hopSize_ != 0 ){
            throw std::invalid_argument("window stride must be a multiple of hop size.");
        }
    }

    virtual ~AudioAnalyzer() = default ;

    virtual void onPrepare(AudioContext){}

    virtual size_t analyze(
        size_t ch, 
        std::span<const float> input,
        std::span<float> output
    ) = 0 ;

    size_t captureSize()  const { return captureSize_ ; }
    size_t hopSize()      const { return hopSize_ ; }
    size_t resultSize()   const { return resultSize_ ; }
    size_t windowStride() const { return windowStride_ ; }
    size_t overlapSize()  const { return captureSize_ - windowStride_ ; }
    
private:
    size_t captureSize_ ;
    size_t hopSize_ ;
    size_t windowStride_ ;
    size_t resultSize_ ;

};

#endif // PROBE_HPP_