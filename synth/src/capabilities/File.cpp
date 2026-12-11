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

#include "capabilities/File.hpp"

File::File(Node& node, FileObserver* listener):
    Capability(node),
    path_(""),
    listener_(listener)
{}

const std::filesystem::path& File::path() const {
    return path_ ;
}

FileStatus File::setPath(const std::string& path){
    path_ = path ;
    if ( !std::filesystem::exists(path) ) return FileStatus::NotFound ;
    if ( listener_ ) return listener_->onPathSet(path_);
    return FileStatus::Ok ;
}

void File::toJson(json& out) const { 
    out["path"] = path_.string(); 
}

FileStatus File::fromJson(const json& j){
    if ( !j.contains("path") ) return FileStatus::Ok ;
    return setPath(j["path"].get<std::string>());
}