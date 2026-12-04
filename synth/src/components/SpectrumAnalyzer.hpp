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

#ifndef SPECTRUM_ANALYZER_COMPONENT_HPP_
#define SPECTRUM_ANALYZER_COMPONENT_HPP_

#include "core/Node.hpp"
#include "interfaces/ComponentInfo.hpp"
#include "interfaces/AudioAnalyzer.hpp"
#include "configs/SpectrumAnalyzerConfig.hpp"
#include <kissfft/kiss_fft.h>

// forward declarations
class kiss_fft_state ;

class SpectrumAnalyzer : 
    public Node,
    public ComponentInfo,
    public AudioAnalyzer
{
private:
    kiss_fft_state* fftConfig_ ;
    float smoothFactor_ ;

    std::vector<float> hannWindow_ ;
    std::vector<kiss_fft_cpx> fftInput_ ;
    std::vector<kiss_fft_cpx> fftOutput_ ;

    std::vector<std::vector<float>> previous_ ;

public:
    SpectrumAnalyzer(int, SpectrumAnalyzerConfig cfg);
    ~SpectrumAnalyzer();

    SpectrumAnalyzer(const SpectrumAnalyzer&) = delete ;
    SpectrumAnalyzer& operator=(const SpectrumAnalyzer&) = delete ;
    SpectrumAnalyzer(SpectrumAnalyzer&&) = delete ;
    SpectrumAnalyzer& operator=(SpectrumAnalyzer&&) = delete ;
    
    size_t analyze(size_t ch, std::span<const float> input, std::span<float> output) override ;


private:
    void fftMagnitude(
        size_t ch, 
        std::span<const float> input, 
        std::span<float> output
);

};

#endif // SPECTRUM_ANALYZER_COMPONENT_HPP_