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

#ifndef REQUEST_TYPE_HPP_
#define REQUEST_TYPE_HPP_

#include "types/EnumWrapper.hpp"
#include <cstdint>

// valid request types

#define REQUEST_TYPE_LIST(X)    \
    X(GetAvailableAudioDevices) \
    X(ActivateAudioDevice)     \
    X(GetAudioDevice)          \
    X(GetAvailableMidiDevices) \
    X(ActivateMidiDevice)      \
    X(SetEngineState)         \
    X(GetCurrentConfiguration) \
    X(LoadPatch) \
    X(AddComponent) \
    X(RemoveComponent) \
    X(CreateConnection) \
    X(RemoveConnection) \
    X(CreateDepthConnection) \
    X(RemoveDepthConnection) \
    X(SyncComponent) \
    X(GetParameterValue) \
    X(SetParameterValue) \
    X(ResetParameterValue) \
    X(GetParameterDefaultValue) \
    X(SetParameterDefaultValue) \
    X(GetParameterRange) \
    X(SetParameterRange) \
    X(AddCollectionValue)     \
    X(RemoveCollectionValue)  \
    X(GetCollectionValue)     \
    X(GetCollectionValues)          \
    X(SetCollectionValue)     \
    X(InsertCollectionValues)    \
    X(ResetCollection)        \
    X(GetModulationStrategy) \
    X(SetModulationStrategy) \
    X(GetModulationDepth) \
    X(SetModulationDepth) \
    X(GetFilePath) \
    X(SetFilePath) \
    X(SaveBuffer) \
    X(GetBufferData) \
    X(StartMidiLearn) \
    X(GetMidiControl) \
    X(SetMidiControl) \
    X(Unknown)

GENERATE_ENUM_CLASS(RequestType, uint8_t, REQUEST_TYPE_LIST)

#endif // REQUEST_TYPE_HPP_