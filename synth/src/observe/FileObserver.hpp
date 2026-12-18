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

#ifndef FILE_OBSERVER_HPP_
#define FILE_OBSERVER_HPP_

#include "observe/Observer.hpp"
#include "observe/ObserverHandler.hpp"
#include <filesystem>

class FileObserver : public Observer {
public:
    virtual ~FileObserver() = default ;
    virtual void onPathSet(const std::filesystem::path& path) = 0 ;
};

class FileObserverHandler : 
    public ObserverHandlerImpl<FileObserver>
{
public:
    virtual ~FileObserverHandler() = default ;

    void notifyPathSet(const std::filesystem::path& path){
        notify(
            &FileObserver::onPathSet,
            path
        );
    }
};

#endif // FILE_OBSERVER_HPP_