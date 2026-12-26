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

#ifndef AVAILABLE_DEVICE_REQUEST_HPP_
#define AVAILABLE_DEVICE_REQUEST_HPP_

#include "requests/Request.hpp"

#include <ranges>
#include <rtaudio/RtAudio.h>
#include <unordered_map>

using AudioDeviceMap = std::unordered_map<uint32_t, RtAudio::DeviceInfo> ;
using AudioDeviceView = std::ranges::values_view<std::ranges::ref_view<const AudioDeviceMap>> ;

template <>
class Request<RequestType::GetAvailableAudioDevices> :
    public RequestBase 
{
private:
    AudioDeviceMap devices_ ;

public:
    Request():
        RequestBase(RequestType::GetAvailableAudioDevices)
    {}

    AudioDeviceView devices() const { return std::views::values(devices_); }
    void setDevices(AudioDeviceMap&& devices){ devices_ = devices ;}

};

#endif // AVAILABLE_DEVICE_REQUEST_HPP_