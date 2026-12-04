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

#include "interfaces/BufferObserver.hpp"
#include "capabilities/BufferIO.hpp"

size_t BufferObserver::maxBufferSize() const {
    size_t result = 0 ;
    for ( const auto& conn : buffers_ ){
        result = std::max(
            result,
            conn.buffer->outputView(conn.channel).size()
        );
    }

    return result ;
}

double BufferObserver::aggregateBuffers(size_t position) const {
    double result = 0.0 ;

    for ( const auto& conn : buffers_ ){
        const auto input = conn.buffer->outputView(conn.channel);
        if ( position < input.size() ) result += input[position];
    }

    return result ;
}