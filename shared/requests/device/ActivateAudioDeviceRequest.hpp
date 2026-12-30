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

#ifndef ACTIVATE_AUDIO_DEVICE_REQUEST_HPP_
#define ACTIVATE_AUDIO_DEVICE_REQUEST_HPP_


#include "contexts/AudioDeviceContext.hpp"
#include "requests/Request.hpp"

template <>
class Request<RequestType::ActivateAudioDevice> :
    public RequestBase 
{
private:
    std::optional<AudioDeviceContext> selected_ = std::nullopt ;

public:
    Request():
        RequestBase(RequestType::ActivateAudioDevice)
    {}

    const std::optional<AudioDeviceContext>& selected() const { return selected_ ; }
    void selectDevice(AudioDeviceContext device){ selected_ = std::move(device); }
};

namespace nlohmann {
template <>
struct adl_serializer<Request<RequestType::ActivateAudioDevice>> {
    static Request<RequestType::ActivateAudioDevice> from_json(const json& j){
        Request<RequestType::ActivateAudioDevice> req ;
        req.deserializeBase(j);
        if ( j.contains("device") ){
            req.selectDevice(j.at("device"));
        }
        return req ;
    }

    static void to_json(json& j, const Request<RequestType::ActivateAudioDevice>& req){
        req.serializeBase(j);
        if ( req.selected().has_value()){
            j["device"] = req.selected().value() ;
        }
    }
};
} 

#endif // ACTIVATE_AUDIO_DEVICE_REQUEST_HPP_
