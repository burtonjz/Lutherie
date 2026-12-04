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

#include "components/Oscilloscope.hpp"
#include "api/StreamingApiHandler.hpp"
#include "capabilities/AudioProbe.hpp" // IWYU pragma: keep

#include "config/Config.hpp"
#include "meta/ComponentRegistry.hpp"

#include <spdlog/spdlog.h>

Oscilloscope::Oscilloscope(int id, OscilloscopeConfig):
    Node(id, NodeType::COMPONENT),
    ComponentInfo(ComponentType::Oscilloscope),
    AudioAnalyzer(
        Config::get<int>("analysis.oscilloscope.capture_size").value(),
        Config::get<int>("analysis.oscilloscope.result_size").value()
    ),
    sampleRate_(0),
    searchRegion_(Config::get<int>("analysis.oscilloscope.search_region").value()),
    hysteresisRatio_(Config::get<double>("analysis.oscilloscope.hysteresis_ratio").value()),
    silenceThreshold_(Config::get<double>("analysis.oscilloscope.silence_threshold").value()),
    prevWindow_()
{
    size_t inputs = ComponentRegistry::getComponentDescriptor(componentType()).numSignalInputs ;
    size_t bufSize = Config::get<int>("analysis.ring_buffer_size").value_or(480000);

    addCapability<Capability::AudioProbe>(
        nodeContext(), *this, 
        *StreamingApiHandler::instance(),
        inputs, bufSize
    );

    prevWindow_.resize(inputs);
}

void Oscilloscope::onPrepare(AudioContext ctx){
    sampleRate_ = ctx.sampleRate ;
}

size_t Oscilloscope::analyze(size_t ch, std::span<const float> input, std::span<float> output){
    // input will match capture size, output matches window size
    assert(input.size() == captureSize() && "expected process input to match capture size");
    assert(output.size() == resultSize() && "expected process output to match window size");
        
    /* 
    STEP 1: Now that we have captured enough data, we need to find a good trigger value. We're 
    going to pick a value that is likely to exist based on the range of values we have captured 
    thus far. It's also amplitude-agnostic, so works on quiet or loud signals.
    
    Hysteresis gives us a lag to the trigger to ensure we are actually crossing the value. That
    is, if we blip just under the threshold in our source signal and then cross over it again,
    it will not count as a candidate rising crossing. 
    
    We will find all candidate rising crossings and later determine which one is the most similar
    to the last buffer (in order to stabilize the output signal if multiple crossings exist)
    */
    double recentMin = *std::min_element(input.begin(), input.end());
    double recentMax = *std::max_element(input.begin(), input.end());
    double triggerLevel = ( recentMin + recentMax ) / 2.0 ;
    double hysteresis = ( recentMax - recentMin ) * hysteresisRatio_ ; 

    std::vector<double> candidates ;
    if ( (recentMax - recentMin) > silenceThreshold_ ){
        bool armed = false ;
        for ( size_t j = 1; j < searchRegion_; ++j ){
            if ( !armed && input[j] < triggerLevel - hysteresis ){
                armed = true ;
            }
            if ( 
                armed && 
                input[j-1] < triggerLevel && 
                input[j] >= triggerLevel 
            ){
                // basic interpolation to get precise sample
                double slope = input[j] - input[j-1];
                double frac = (triggerLevel - input[j-1]) / slope ;
                candidates.push_back(static_cast<double>(j) + frac);
                armed = false ; // rearm to search for next candidate
            }
        }
    }

    /*
    STEP 2: for each candidate, extract its window and score against
    the previously displayed window. Select the best match
    */
    bool triggered = false ;
    std::vector<float> bestWindow ;
    double bestScore = -2.0 ; // sentinal value, the score is bounded between -1 and 1
    double secondBestScore = -2.0 ; 
    [[maybe_unused]] double bestCandidatePos = 0.0 ;

    for ( double candidate : candidates ){
        auto window = extractWindow(input, candidate);

        double score ;
        if ( prevWindow_[ch].size() == resultSize() ){
            score = normalizedCrossCorrelation(window, prevWindow_[ch]);
        } else {
            score = 0.0 ;
        }

        if ( score > bestScore ){
            bestScore = score ;
            bestWindow = std::move(window);
            bestCandidatePos = candidate ;
            triggered = true ;
        } else if ( score > secondBestScore ){
            secondBestScore = score ;
        }
    }

    /*
    STEP 4: Send the window to the engine. If a trigger wasn't found, we will send an empty window 
    */
    if ( triggered ){
        SPDLOG_TRACE(
            "{} crossing candidates, chosen={:.1f} score={:.3f} margin={:.3f}",
            candidates.size(), bestCandidatePos, bestScore, bestScore - secondBestScore
        );

        std::copy(bestWindow.begin(), bestWindow.end(), output.begin());
        prevWindow_[ch] = std::move(bestWindow);
        return bestWindow.size();
    } else {
        std::vector<float> emptyWindow(resultSize(), 0.0f);
        std::copy(emptyWindow.begin(), emptyWindow.end(), output.begin());
        prevWindow_[ch] = std::move(emptyWindow);
        
    }

    return captureSize() ;
}

std::vector<float> Oscilloscope::extractWindow(std::span<const float> input, double triggerInterp){
    std::vector<float> window(resultSize());
    for ( size_t j = 0; j < resultSize(); ++j ){
        double pos = triggerInterp + static_cast<double>(j);
        size_t idx = static_cast<size_t>(pos);
        double frac = pos - static_cast<double>(idx);
        if ( idx + 1 < captureSize() ){
            window[j] = static_cast<float>(
                input[idx] * (1.0 - frac) + input[idx + 1] * frac
            );
        } else {
            window[j] = static_cast<float>(input[idx]);
        }
    }
    return window ;
}

double Oscilloscope::normalizedCrossCorrelation(const std::vector<float>& a, const std::vector<float>& b){
    /*
    This is a zero mean normalized cross-correlation, so DC offset won't affect the matching value
    Instead it just matches the "shape" of the curve
    */
    double meanA = std::accumulate(a.begin(), a.end(), 0.0) / a.size();
    double meanB = std::accumulate(b.begin(), b.end(), 0.0) / b.size();

    double num = 0.0, denomA = 0.0, denomB = 0.0 ;
    for ( size_t i = 0; i < a.size(); ++i ){
        double da = a[i] - meanA ;
        double db = b[i] - meanB ;
        num += da * db ;
        denomA += da * da ;
        denomB += db * db ;
    }

    if ( denomA <= 0.0 || denomB <= 0.0 ) return 0.0 ; // flat signal, don't divide by 0

    return num / std::sqrt(denomA * denomB);
}