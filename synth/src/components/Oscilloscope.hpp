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

#ifndef OSCILLOSCOPE_COMPONENT_HPP_
#define OSCILLOSCOPE_COMPONENT_HPP_

#include "core/Node.hpp"
#include "interfaces/ComponentInfo.hpp"
#include "interfaces/AudioAnalyzer.hpp"
#include "configs/OscilloscopeConfig.hpp"

class Oscilloscope : 
    public Node,
    public ComponentInfo,
    public AudioAnalyzer
{
private:
    double sampleRate_ ;
    size_t searchRegion_ ;           // samples to scan for trigger
    double hysteresisRatio_ ;        // fraction of signal range (to ignore false triggers)
    double silenceThreshold_ ;       // min peak-to-peak to attempt trigger
    
    std::vector<std::vector<float>> prevWindow_ ;

public:
    Oscilloscope(int, OscilloscopeConfig cfg);
    ~Oscilloscope() = default ;

    Oscilloscope(const Oscilloscope&) = delete ;
    Oscilloscope& operator=(const Oscilloscope&) = delete ;
    Oscilloscope(Oscilloscope&&) = delete ;
    Oscilloscope& operator=(Oscilloscope&&) = delete ;
    
    void onPrepare(AudioContext ctx) override ;
    size_t analyze(size_t ch, std::span<const float> input, std::span<float> output) override ;

private:
    std::vector<float> extractWindow(std::span<const float> input, double triggerInterp);
    double normalizedCrossCorrelation(const std::vector<float>& a, const std::vector<float>& b);

};

#endif // OSCILLOSCOPE_COMPONENT_HPP_