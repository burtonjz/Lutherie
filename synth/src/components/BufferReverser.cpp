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

#include "components/BufferReverser.hpp"
#include "capabilities/BufferIO.hpp" // IWYU pragma: keep
#include "interfaces/ComponentInfo.hpp"
#include "status/BufferStatus.hpp"

BufferReverser::BufferReverser(int id):
    ComponentNode(id),
    ComponentInfo(ComponentType::BufferReverser),
    BufferProcessor()
{
    addCapability<Capability::BufferIO>(*this, 1, 1);
}

void BufferReverser::processBuffer(){
    auto input = bufferInputs(0);
    size_t size = maxInputSize(0);

    auto output = bufferOutput(0);
    output.resize(size);

    if ( size == 0 ){
        setAllBufferStatus(BufferStatus::Ready);
        return ;
    } 

    BufferWrite outBuf = output.write();
    std::fill(outBuf.begin(), outBuf.end(), 0.0);
    
    for ( const auto& buf : input ){ 
        size_t end = size - buf.size(); // 4, 2, 0
        for ( size_t i = 0; i < buf.size(); ++i ){
            outBuf[end - i] += buf[i];
        }
    }

    setAllBufferStatus(BufferStatus::Ready);
}
