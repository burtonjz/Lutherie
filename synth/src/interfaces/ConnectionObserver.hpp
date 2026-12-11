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

#ifndef CONNECTION_OBSERVER_HPP_
#define CONNECTION_OBSERVER_HPP_

// forward declarations
class Node ;
class ConnectionRequest ;

class ConnectionObserver {
public:
    virtual ~ConnectionObserver() = default ;

    virtual void onConnectionAdded(
        Node* ob, 
        Node* ib, 
        const ConnectionRequest& req
    ) = 0 ;

    virtual void onConnectionRemoved(
        Node* ob, 
        Node* ib, 
        const ConnectionRequest& req
    ) = 0 ;
};

#endif // CONNECTION_OBSERVER_HPP_