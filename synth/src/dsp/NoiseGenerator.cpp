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


#include "dsp/NoiseGenerator.hpp"
#include "dsp/Wavetable.hpp"
#include "config/Config.hpp"


std::mt19937 NoiseGenerator::generator_(std::random_device{}());

void NoiseGenerator::initialize(){
    int s = Config::get<int>("oscillator.wavetable_size").value();
    distribution_ = std::uniform_int_distribution<size_t>(0, s - 1);
}

double NoiseGenerator::sample(){
    auto table = Wavetable::get(Waveform::NOISE);
    size_t idx = distribution_(generator_);
    return table[idx];
}