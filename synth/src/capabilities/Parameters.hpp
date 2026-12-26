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

#ifndef PARAMETER_CAPABILITIES_HPP_
#define PARAMETER_CAPABILITIES_HPP_


#include "capabilities/Capability.hpp"
#include "containers/Mask.hpp"
#include "interfaces/SlotManager.hpp"
#include "meta/CollectionDescriptor.hpp"
#include "requests/CollectionRequest.hpp"
#include "routing/ConnectionHandlerImpl.hpp"
#include "types/ConnectionType.hpp"
#include "types/ParameterType.hpp"
#include "types/SocketType.hpp"
#include "routing/ConnectionTraits.hpp"
#include <array>
#include <set>

// forward declarations
class Parameters ;
class ParameterDefinition ;
struct ParameterObserver ;
class OrderedSlotBank ;
class PooledSlotBank ;
class SlotBank ;

template <> struct ConnectionTraits<Parameters> {
    static constexpr bool inputEdge = false ;
    static constexpr bool outputEdge = false ; 
    static constexpr bool observer = false ; 
    static constexpr bool modulation = true ; 

    static constexpr std::array supportedTypes {
        ConnectionType::Modulation
    };

    static constexpr std::array supportedSockets {
        SocketType::ModulationOutbound
    };
};

class Parameters : 
    public Capability,
    public ConnectionHandlerImpl<Parameters>
{
private:
    using Definitions = std::array<std::unique_ptr<ParameterDefinition>, ParameterType::count> ;
    using ParameterToBank = std::array<SlotBank*, ParameterType::count> ;
    using BankToDefinitions = std::unordered_map<SlotBank*, Mask<ParameterType::count>> ;
    using Collections = std::unordered_map<CollectionDescriptor, std::vector<ParameterDefinition*>> ;

    std::vector<std::unique_ptr<SlotBank>> banks_ ;
    OrderedSlotBank* unitBank_ ; // used for single-instance, individual parameters

    Definitions definitions_ ;
    Collections collections_ ;

    // lookups 
    ParameterToBank p2b_ ;
    BankToDefinitions b2d_ ;
    
    // definition masks
    Mask<ParameterType::count> active_ ; // in use
    Mask<ParameterType::count> single_ ; // standalone parameter
    Mask<ParameterType::count> structured_ ; // part of a collection/poolGroup
    Mask<ParameterType::count> modulatable_ ; // capable of modulation

    ParameterObserver* observer_ ;

    bool freezeCreation_ = false ;

public:
    Parameters(Node& parent, ParameterObserver* obs = nullptr);
    ~Parameters();

    Parameters(const Parameters&) = delete ;
    Parameters& operator=(const Parameters&) = delete ;

    // specify which parameters the observer is interested in
    void observe(ParameterType p);

    // ==== PARAMETER CREATION ====

    // freeze after all parameters have been initialized
    void freezeParameterCreation(); 

    // Create a single-column pooled parameter 
    PooledSlotBank& addPooledParameter(
        ParameterConfig cfg,
        SlotManager& manager,
        size_t capacity,
        const ModulationSource* modulator = nullptr,
        ModulationData modData = {}
    );

    // Create a single-column pooled parameter 
    PooledSlotBank& addPooledParameter(
        ParameterType typ,
        SlotManager& manager,
        size_t capacity
    );

    // create a single instance of a parameter
    void addUnitParameter(
        ParameterConfig cfg, 
        const ModulationSource* modulator = nullptr,
        ModulationData modData = {}
    );
    void addUnitParameter(ParameterType p);
     
    // create a group of parameters that share parallel instance pools
    PooledSlotBank& addPooledGroup(
        std::set<ParameterConfig> configs,
        PooledBankConfig bankCfg
    );

    // create a group of parameters that share parallel instance pools
    PooledSlotBank& addPooledGroup(
        std::initializer_list<ParameterType> params,
        PooledBankConfig bankCfg
    );

    // create a parameter collection
    void addCollection(
        CollectionDescriptor descriptor,
        std::vector<ParameterConfig> configs,
        OrderedBankConfig bankCfg
    );

    // create a parameter collection
    void addCollection(
        CollectionDescriptor descriptor
    );

    // ==== PARAMETER VIEW ====

    // bind a parameter accessor to a parameter's definition
    void bindParameter(ParameterAccessor& accessor, ParameterType p) const ;
    
    // bind a slot accessor to the slot index for a particular parameter
    template <ParameterType::Value typ>
    void bindSlot(SlotAccessor<typ>& accessor, size_t idx) const {
        auto def = definition(typ);
        if ( !def ){
            auto msg = "parameter not available" ;
            SPDLOG_ERROR(msg);
            throw new std::invalid_argument(msg);
        }

        ParameterAccessor acc ;
        bindParameter(acc, typ);

        if ( idx >= acc.slotCount() ){
            auto msg = "slot out of range" ;
            SPDLOG_ERROR(msg);
            throw new std::invalid_argument(msg);
        }
        acc.bindSlot(accessor, idx);
    }

    // ==== PARAMETER UPDATES ====
    std::vector<CollectionDescriptor> collectionDescriptors() const ;
    
    std::optional<ParameterSupports> supports(ParameterType p) const ;
    ParamStatus setSupports(ParameterType p, ParameterSupports supports);

    std::optional<ParameterLimits> limits(ParameterType p) const ;
    ParamStatus setLimits(ParameterType p, ParameterLimits limits);

    std::optional<ParameterValue> defaultValue(ParameterType p) const ;
    ParamStatus setDefaultValue(ParameterType p, ParameterValue v);

    std::optional<ParameterValue> currentValue(ParameterType p) const ;
    ParamStatus setCurrentValue(ParameterType p, ParameterValue v);

    ParamStatus setValuePercent(ParameterType p, float perc);
    ParamStatus setValueIncrement(ParameterType p);
    ParamStatus resetValue(ParameterType p);
    
    // Collections
    std::optional<size_t> addCollectionValue(CollectionDescriptor& cd, CollectionValue&& v);
    ParamStatus addCollectionValues(CollectionDescriptor& cd, const CollectionRequest& request);

    ParamStatus removeCollectionValue(CollectionDescriptor& cd, size_t idx);
    
    std::optional<CollectionValue> getCollectionValue(CollectionDescriptor& cd, size_t idx);
    ParamStatus getCollectionValues(CollectionDescriptor& cd);
    
    ParamStatus setCollectionValue(CollectionDescriptor& cd, CollectionValue&& v, size_t idx);
    ParamStatus resetCollection(CollectionDescriptor& cd);
    
    

    void modulate();
    ModulationData withExpectedDefaults(const ModulationSource* m, ModulationData d);
    ParameterDefinition* definition(ParameterType p) const ;

private:
    bool parameterAvailable(uint8_t idx) const ;
    std::span<ParameterDefinition* const> collection(const CollectionDescriptor& c) const ;

    OrderedSlotBank& createOrderedBank(OrderedBankConfig cfg);
    PooledSlotBank& createPooledBank(PooledBankConfig cfg);
}; 

template<>                                  
struct CapabilityTraits<Capability::Parameters>{  
    using Type = Parameters ;
};

#endif // PARAMETER_CAPABILITIES_HPP_