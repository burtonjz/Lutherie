/*
 * Copyright (C) 2025 Jared Burton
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

 #ifndef FILE_HPP_
 #define FILE_HPP_

#include "observe/FileObserver.hpp"
#include "capabilities/Capability.hpp"
#include "status/FileStatus.hpp"

#include <filesystem>
#include <nlohmann/json.hpp>

using json = nlohmann::json ;

class File : public Capability {
protected:
    std::filesystem::path path_ ;
    FileObserver* observer_ ;
    
public:
    File(Node& node, FileObserver* listener = nullptr);

    const std::filesystem::path& path() const ;
    FileStatus setPath(const std::string& path);

    void toJson(json& out) const ;
    FileStatus fromJson(const json& j);
};

template<>                                  
struct CapabilityTraits<Capability::File>{  
    using Type = File ;
};


#endif // FILE_COMPONENT_HPP_