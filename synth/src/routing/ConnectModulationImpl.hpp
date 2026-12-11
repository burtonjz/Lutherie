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

#ifndef CONNECT_MODULATION_IMPL_HPP_
#define CONNECT_MODULATION_IMPL_HPP_


// base virtual
#include "interfaces/ModulationSource.hpp"
#include "status/ConnectionStatus.hpp"
#include "types/ParameterType.hpp"

class ModulationHandler {
public:
    virtual ConnectionStatus setModulation(
        ParameterType, ModulationSource* m, ModulationData d = {}
    ) = 0 ;

    virtual ConnectionStatus removeModulation(ParameterType) = 0 ;

    virtual ConnectionStatus setDepthModulation(
        ParameterType, ModulationSource* m, ModulationData d = {}
    ) = 0 ;

    virtual ConnectionStatus removeDepthModulation(ParameterType) = 0 ;
};

// conditional template
template<typename T, bool Enabled>
class ConnectModulationImpl {} ;

template<typename T>
class ConnectModulationImpl<T, true> :
    public ModulationHandler
{
private:
    T& owner() { return static_cast<T&>(*this); }

public:
    ConnectionStatus setModulation(
        ParameterType p, ModulationSource* m, ModulationData d = {}
    ) override {
        auto* param = owner().definition(p);
        if ( !param ) return ConnectionStatus::InvalidParameter ;
        if ( !m ) return ConnectionStatus::InvalidDerivation ;
        if ( !param->config().supports().modulatable ){
            return ConnectionStatus::NotModulatable ;
        } 
            
        param->setModulation(m, owner().withExpectedDefaults(m, std::move(d)));
        return ConnectionStatus::Ok ;
    }

    ConnectionStatus removeModulation(ParameterType p) override {
        auto* param = owner().definition(p);
        if ( !param ) return ConnectionStatus::InvalidParameter  ;
        param->removeModulation();
        return ConnectionStatus::Ok ;
    }

    ConnectionStatus setDepthModulation(
        ParameterType p, ModulationSource* m, ModulationData d = {}
    ) override {
        auto* param = owner().definition(p);
        if ( !param ) return ConnectionStatus::InvalidParameter ;
        
        auto* depth = param->depth();
        if ( !depth ) return ConnectionStatus::InvalidParameter ;

        if ( !m ) return ConnectionStatus::InvalidDerivation ;

        if ( !depth->config().supports().modulatable ){
            return ConnectionStatus::NotModulatable ;
        }

        depth->setModulation(m, owner().withExpectedDefaults(m, std::move(d)));
        return ConnectionStatus::Ok ;
    }

    ConnectionStatus removeDepthModulation(ParameterType p) override {
        auto* param = owner().definition(p);
        if ( !param ) return ConnectionStatus::InvalidParameter  ;

        auto* depth = param->depth();
        if ( !depth ) return ConnectionStatus::InvalidParameter ;

        depth->removeModulation();
        return ConnectionStatus::Ok ;
    }
};

#endif // CONNECT_MODULATION_IMPL_HPP_