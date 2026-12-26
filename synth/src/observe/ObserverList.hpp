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

#ifndef OBSERVER_LIST_HPP_
#define OBSERVER_LIST_HPP_

#include <vector>
#include <algorithm>

template<typename TObserver>
class ObserverList {
private:
    std::vector<TObserver*> observers_ ;

public:
    bool add(TObserver* obs){
        auto it = std::find(observers_.begin(), observers_.end(), obs);
        if ( it != observers_.end() ) return false ;
        observers_.push_back(obs);
        return true ;
    }

    bool remove(TObserver* obs){
        auto it = std::find(observers_.begin(), observers_.end(), obs);

        if ( it == observers_.end() ) return false ;

        observers_.erase(it);
        return true ;
    }

    template<typename F>
    void forEach(F&& func) {
        for ( TObserver* obs : observers_ ) func(obs);
    }
};

#endif // OBSERVER_LIST_HPP_