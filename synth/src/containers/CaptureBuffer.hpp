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

#ifndef CAPTURE_BUFFER_HPP_
#define CAPTURE_BUFFER_HPP_

#include <algorithm>
#include <span>

class CaptureBuffer {
public:
    explicit CaptureBuffer(std::span<float> storage): 
        storage_(storage)
    {}

    size_t size() const { return storage_.size(); }
    size_t available() const { return size() - position_ ; }
    size_t position() const { return position_ ; }
    std::span<float> data() { return storage_ ; }
    std::span<const float> data() const { return storage_ ; }

    void advance(size_t count){
        count = std::min(count, size());
        std::move(
            storage_.begin() + count,
            storage_.end(),
            storage_.begin()
        );
        position_ = size() - count ;
    }

    size_t append(std::span<const float> input){
        size_t count = std::min(input.size(), available());
        std::copy_n(
            input.begin(),
            count,
            storage_.begin() + position_
        );
        position_ += count ;
        return count ;
    }

    bool full() const {
        return position_ == size();
    }

    void reset() {
        position_ = 0 ;
    }

private:
    std::span<float> storage_ ;
    size_t position_ = 0 ;
};

#endif // CAPTURE_BUFFER_HPP_