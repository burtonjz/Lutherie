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

#ifndef NODE_HPP_
#define NODE_HPP_

#include "capabilities/Capability.hpp"
#include "interfaces/ParameterAccessor.hpp"
#include "types/NodeType.hpp"
#include "contexts/NodeContext.hpp"

class Node {
private:
    NodeContext ctx_ ;
    Capability::Flags flags_ ;
    std::array<
        std::unique_ptr<Capability>, 
        static_cast<size_t
    >(Capability::Count)> capabilities_ ;

public:
    Node(int id, NodeType typ);
    virtual ~Node() = default ;

    Node(const Node&) = delete ;
    Node& operator=(const Node&) = delete ;
    Node(Node&&) = delete ;
    Node& operator=(Node&&) = delete ;

    NodeType nodeType() const ;
    int nodeId() const ;
    const NodeContext& nodeContext() const ;

    Capability::Flags capabilities() const ;
    Capability* capability(Capability::Flags flag);
    
    template<Capability::Flags Flag> 
    auto* capability(){
        assert(Capability::isSingleFlag(Flag));
        using T = typename CapabilityTraits<Flag>::Type ;
        auto c = capabilities_[Capability::index(Flag)].get();
        return static_cast<T*>(c);
    }

    template<Capability::Flags Flag, typename... Args>
    auto& addCapability(Args&&... args){
        assert(Capability::isSingleFlag(Flag));

        size_t idx = Capability::index(Flag);
        assert(!capabilities_[idx]);
        
        using T = typename CapabilityTraits<Flag>::Type ;
        auto capability = std::make_unique<T>(*this, std::forward<Args>(args)...);
        T& result = *capability ;
        capabilities_[idx] = std::move(capability);
        flags_ |= Flag ;
        return result ;
    }

    template<typename F>
    void forEachCapability(F&& func){
        Capability::forEach(capabilities(), [&](auto flag){
            auto* c = capability(flag);
            return !c || func(*c);
        });
    }

    template<typename T>
    T* asType(){
        if ( auto* result = dynamic_cast<T*>(this) ) return result ;
        
        T* result = nullptr ;
        forEachCapability([&](Capability& c){
            result = dynamic_cast<T*>(&c);
            return result == nullptr ;
        });

        return result ;
    }

    template<typename T>
    std::vector<T*> asTypes(){
        std::vector<T*> results ;

        if ( auto* ptr = dynamic_cast<T*>(this) ) results.push_back(ptr);
        
        forEachCapability([&](Capability& c){
            T* ptr = dynamic_cast<T*>(&c);
            if ( ptr ) results.push_back(ptr);
            return true ;
        });

        return std::move(results);
    }

    // notification from capabilities
    virtual void onAudioIOProcessFrame(){};

protected:
    // for updating/viewing template parameters
    ParameterAccessor createParameterAccessor() const ;

    template<ParameterType::Value typ>
    SlotAccessor<typ> createSlotAccessor(){
        return SlotAccessor<typ>() ;
    }

    template<ParameterType::Value typ, size_t size>
    std::array<SlotAccessor<typ>, size> createSlotArray(){
        return {};
    }
};

#endif // NODE_HPP_