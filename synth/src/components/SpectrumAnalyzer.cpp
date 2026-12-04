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

#include "components/SpectrumAnalyzer.hpp"
#include "capabilities/AudioProbe.hpp" // IWYU pragma: keep
#include "api/StreamingApiHandler.hpp"
#include "config/Config.hpp"
#include "meta/ComponentRegistry.hpp"

#include <kissfft/kiss_fft.h>
#include <spdlog/spdlog.h>

SpectrumAnalyzer::SpectrumAnalyzer(int id, SpectrumAnalyzerConfig):
    Node(id, NodeType::COMPONENT),
    ComponentInfo(ComponentType::SpectrumAnalyzer),
    AudioAnalyzer(
        Config::get<unsigned int>("analysis.spectrum_analyzer.capture_size").value(),
        Config::get<unsigned int>("analysis.spectrum_analyzer.result_size").value(),
        Config::get<unsigned int>("analysis.spectrum_analyzer.hop_size").value(),
        Config::get<unsigned int>("analysis.spectrum_analyzer.window_stride").value()
    ),
    smoothFactor_(Config::get<float>("analysis.spectrum_analyzer.smooth_factor").value()),
    hannWindow_(captureSize()),
    fftInput_(captureSize()),
    fftOutput_(captureSize()),
    previous_()
{
    fftConfig_ = kiss_fft_alloc(captureSize(), 0, nullptr, nullptr);
    if ( !fftConfig_ ){
        SPDLOG_ERROR("Failed to allocate KissFFT config");
    }

    if ( smoothFactor_ <= 0.0f || smoothFactor_ > 1.0f ){
        throw std::invalid_argument(
            "smooth factor must be between 0.0f and 1.0f"
        );
    }

    size_t inputs = ComponentRegistry::getComponentDescriptor(componentType()).numSignalInputs ;
    size_t bufSize = Config::get<int>("analysis.ring_buffer_size").value_or(480000);

    addCapability<Capability::AudioProbe>(
        nodeContext(), *this, 
        *StreamingApiHandler::instance(),
        inputs, bufSize
    );

    for ( size_t ch = 0; ch < inputs; ++ch ){
        previous_.emplace_back(resultSize(), 0.0);
    }

    // compute hann window
    for ( size_t i = 0; i < captureSize(); ++i ){
        hannWindow_[i] = 0.5f * (1.0f - std::cos(2.0f * M_PI * i / (captureSize() - 1)));
    }
}

SpectrumAnalyzer::~SpectrumAnalyzer(){
    if ( fftConfig_ ){
        kiss_fft_free(fftConfig_);
        fftConfig_ = nullptr ;
    }
}

size_t SpectrumAnalyzer::analyze(
    size_t ch, 
    std::span<const float> input,
    std::span<float> output
){
    assert(input.size() == captureSize());
    assert(output.size() == resultSize());

    if ( !fftConfig_ ) return 0 ;

    fftMagnitude(ch, input, output);

    return output.size();
}

void SpectrumAnalyzer::fftMagnitude(
    size_t ch, 
    std::span<const float> input,
    std::span<float> output
){
    for (size_t i = 0; i < captureSize(); ++i){
        fftInput_[i].r = input[i] * hannWindow_[i];
        fftInput_[i].i = 0.0 ;
    }
    kiss_fft(fftConfig_, fftInput_.data(), fftOutput_.data());

    for ( size_t i = 0; i < resultSize(); ++i ){
        kiss_fft_scalar real = fftOutput_[i].r ;
        kiss_fft_scalar imag = fftOutput_[i].i ;
        float magnitude = std::sqrt(real * real + imag * imag);
        magnitude = std::max(magnitude, 1e-10f) / (captureSize() / 2.0);

        // smooth linear magnitude 
        previous_[ch][i] = smoothFactor_ * previous_[ch][i] 
            + (1.0f - smoothFactor_) * magnitude ;

        // convert to db
        output[i] = 20.0 * std::log10(previous_[ch][i]);
    }
}