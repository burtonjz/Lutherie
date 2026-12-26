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

#ifndef CONNECTION_HANDLER_IMPL_HPP_
#define CONNECTION_HANDLER_IMPL_HPP_

#include "routing/ConnectionHandler.hpp"
#include "routing/ConnectionSet.hpp"
#include "routing/ConnectionTraits.hpp"

#include "routing/ConnectInputEdgeImpl.hpp"
#include "routing/ConnectOutputEdgeImpl.hpp"
#include "routing/ConnectObserverImpl.hpp"
#include "routing/ConnectModulationImpl.hpp"

#include "core/Node.hpp"

template<typename T>
class ConnectionHandlerImpl :
    public ConnectionHandler,
    public ConnectInputEdgeImpl<T, ConnectionTraits<T>::inputEdge>,
    public ConnectOutputEdgeImpl<T, ConnectionTraits<T>::outputEdge>,
    public ConnectObserverImpl<T, ConnectionTraits<T>::observer>,
    public ConnectModulationImpl<T, ConnectionTraits<T>::modulation>
{
    using Traits = ConnectionTraits<T>;

public:
    ConnectionHandlerImpl(): 
        ConnectionHandler(
            std::span{ConnectionTraits<T>::supportedTypes}, 
            std::span{ConnectionTraits<T>::supportedSockets}
        )
    {}

    ConnectionStatus handleConnection(
        Node& other,
        const ConnectionEndpoint& epMe,
        const ConnectionEndpoint& epOther,
        const ConnectionRequest& req
    ) override ;

private:
    ConnectionStatus handleInbound(
        Node& other,
        const ConnectionEndpoint& epMe,
        const ConnectionEndpoint& epOther,
        const ConnectionRequest& req
    );

    ConnectionStatus handleOutbound(
        Node& other,
        const ConnectionEndpoint& epMe,
        const ConnectionEndpoint& epOther,
        const ConnectionRequest& req
    );
};

template<typename T>
ConnectionStatus ConnectionHandlerImpl<T>::handleConnection(
    Node& other,
    const ConnectionEndpoint& epMe,
    const ConnectionEndpoint& epOther,
    const ConnectionRequest& req
){
    return epMe.socket().isInbound()
        ? handleInbound(other, epMe, epOther, req)
        : handleOutbound(other, epMe, epOther, req);
}

template<typename T>
ConnectionStatus ConnectionHandlerImpl<T>::handleInbound(
    Node& other,
    const ConnectionEndpoint& epMe,
    const ConnectionEndpoint& epOther,
    const ConnectionRequest& req
){
    // outputEdge, IOObserver are no op for inbound source

    if constexpr ( ConnectionTraits<T>::inputEdge ){
        IO* io = other.asType<IO>();
        if ( io ){
            size_t meIdx = epMe.index().value();
            size_t otherIdx = epOther.index().value();
            
            return req.remove() 
                ? this->removeInputEdge(io, otherIdx, meIdx)
                : this->addInputEdge(io, otherIdx, meIdx);
        }
    }

    if constexpr ( ConnectionTraits<T>::modulation ){
        ParameterType p = epMe.modulatedParam().value();
        if ( req.remove() ){
            return req.modulatingDepth()
                ? this->removeDepthModulation(p)
                : this->removeModulation(p);
        }

        ModulationSource* mod = other.asType<ModulationSource>();
        if ( mod ){
            return req.modulatingDepth()
                ? this->setDepthModulation(p, mod)
                : this->setModulation(p, mod);
        }
    }

    return ConnectionStatus::Ignore ;
}

template<typename T>
ConnectionStatus ConnectionHandlerImpl<T>::handleOutbound(
    Node& other,
    const ConnectionEndpoint& epMe,
    const ConnectionEndpoint& epOther,
    const ConnectionRequest& req
){
    // inputEdge, modulation are no op for inbound source

    if constexpr ( ConnectionTraits<T>::outputEdge ){
        IO* io = other.asType<IO>();
        if ( io ){
            size_t meIdx = epMe.index().value();
            size_t otherIdx = epOther.index().value();
            
            return req.remove() 
                ? this->removeOutputEdge(io, otherIdx, meIdx)
                : this->addOutputEdge(io, otherIdx, meIdx);
        }
    }

    if constexpr ( ConnectionTraits<T>::observer ){
        IOObserver* obs = other.asType<IOObserver>();
        if ( obs ){
            size_t meIdx = epMe.index().value();

            return req.remove()
                ? this->removeObserver(obs, meIdx)
                : this->addObserver(obs, meIdx);
        } 
    }

    return ConnectionStatus::Ignore ;
}

#endif // CONNECTION_HANDLER_IMPL_HPP_