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

#ifndef AVAILABLE_AUDIO_DEVICE_REQUEST_HPP_
#define AVAILABLE_AUDIO_DEVICE_REQUEST_HPP_

#include "requests/Request.hpp"
#include "contexts/AudioDeviceContext.hpp"
#include <vector>


template <>
class Request<RequestType::GetAvailableAudioDevices> :
    public RequestBase 
{
private:
    std::vector<AudioDeviceContext> devices_ ;

public:
    Request():
        RequestBase(RequestType::GetAvailableAudioDevices)
    {}

    std::span<const AudioDeviceContext> devices() const { return devices_ ; }
    void setDevices(std::vector<AudioDeviceContext> devices){ devices_ = std::move(devices); }
};

namespace nlohmann {
template <>
struct adl_serializer<Request<RequestType::GetAvailableAudioDevices>> {
    static Request<RequestType::GetAvailableAudioDevices> from_json(const json& j){
        Request<RequestType::GetAvailableAudioDevices> req ;
        req.deserializeBase(j);
        if ( j.contains("devices") ){
            req.setDevices(j.at("devices"));
        }
        return req ;
    }

    static void to_json(json& j, const Request<RequestType::GetAvailableAudioDevices>& req){
        req.serializeBase(j);
        if ( req.devices().size() > 0 ){
            j["devices"] = req.devices() ;
        }
    }
};
} 

#endif // AVAILABLE_AUDIO_DEVICE_REQUEST_HPP_