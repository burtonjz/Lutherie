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

#ifndef COLLECTION_TRAITS_HPP_
#define COLLECTION_TRAITS_HPP_

#include "types/CollectionAction.hpp"
#include "types/CollectionStructure.hpp"
#include "types/ParameterType.hpp"

#include <nlohmann/json.hpp>

using json = nlohmann::json ;

/*
CollectionStructure Traits inform what container to use for any given request
*/
template <CollectionStructureId S>
struct CollectionStructureTraits ;


template<>
struct CollectionStructureTraits<CollectionStructure::Independent> {
    using ValueType = ParameterValue ;
    using ContainerType = std::vector<ValueType> ;
};

template<>
struct CollectionStructureTraits<CollectionStructure::Grouped> {
    using ValueType = std::vector<ParameterValue> ;
    using ContainerType = std::vector<ValueType> ;
};

template<>
struct CollectionStructureTraits<CollectionStructure::Synchronized> {
    using ValueType = std::unordered_map<ParameterType, ParameterValue> ;
    using ContainerType = std::unordered_map<ParameterType, ParameterValue> ;
};


/*
Collection Action tells us which structures are necessary as inputs or outputs
*/

struct DefaultCollectionActionTraits {
    // "has" -> include the variable in the request
    // "isInput" -> include it in request constructor. 
    //           -> No-op if "has" == false
    //           -> include as a settable output value in private function friended by handler

    static constexpr bool hasValue = false ;
    static constexpr bool valueIsInput = false ; 

    static constexpr bool hasContainer = false ;
    static constexpr bool containerIsInput = false ; 

    static constexpr bool hasIndex = false ;
    static constexpr bool indexIsInput = false ; 

    static constexpr bool valueInput(){ 
        return hasValue && valueIsInput ; 
    }
    static constexpr bool valueOutput(){
        return hasValue && !valueIsInput ;
    }

    static constexpr bool containerInput(){ 
        return hasContainer && containerIsInput ; 
    }
    static constexpr bool containerOutput(){ 
        return hasContainer && !containerIsInput ; 
    }
    
    static constexpr bool indexInput(){ 
        return hasIndex && indexIsInput ; 
    }
    static constexpr bool indexOutput(){ 
        return hasIndex && !indexIsInput ; 
    }
};

template<CollectionActionId A>
struct CollectionActionTraits ;

template <>
struct CollectionActionTraits<CollectionAction::ADD> :
    DefaultCollectionActionTraits
{
    static constexpr bool hasValue = true ;
    static constexpr bool valueIsInput = true ; 
    static constexpr bool hasIndex = true ;
};

template <>
struct CollectionActionTraits<CollectionAction::REMOVE> :
    DefaultCollectionActionTraits
{
    static constexpr bool hasIndex = true ;
    static constexpr bool indexIsInput = true ;  
};

template <>
struct CollectionActionTraits<CollectionAction::GET> :
    DefaultCollectionActionTraits
{
    static constexpr bool hasValue = true ;
    static constexpr bool hasIndex = true ;
    static constexpr bool indexIsInput = true ;  
};

template <>
struct CollectionActionTraits<CollectionAction::GET_ALL> :
    DefaultCollectionActionTraits
{
    static constexpr bool hasContainer = true ;
};

template <>
struct CollectionActionTraits<CollectionAction::SET> :
    DefaultCollectionActionTraits
{
    static constexpr bool hasValue = true ;
    static constexpr bool valueIsInput = true ; 

    static constexpr bool hasIndex = true ;
    static constexpr bool indexIsInput = true ;
};

template <>
struct CollectionActionTraits<CollectionAction::ADD_ALL> :
    DefaultCollectionActionTraits
{
    static constexpr bool hasContainer = true ;
    static constexpr bool containerIsInput = true ; 
};

template <>
struct CollectionActionTraits<CollectionAction::RESET> :
    DefaultCollectionActionTraits
{};

/*
Collection Structure Type Erasure
*/
using CollectionValue = std::variant<
    CollectionStructureTraits<CollectionStructure::Independent>::ValueType,
    CollectionStructureTraits<CollectionStructure::Grouped>::ValueType,
    CollectionStructureTraits<CollectionStructure::Synchronized>::ValueType
> ;

using CollectionContainer = std::variant<
    CollectionStructureTraits<CollectionStructure::Independent>::ContainerType,
    CollectionStructureTraits<CollectionStructure::Grouped>::ContainerType,
    CollectionStructureTraits<CollectionStructure::Synchronized>::ContainerType
> ;

namespace nlohmann {
template <>
struct adl_serializer<CollectionValue> {
    static void to_json(json& j, const CollectionValue& value){
        std::visit([&j](const auto& v){
            using T = std::decay_t<decltype(v)> ;
            if constexpr ( std::is_same_v<T, CollectionStructureTraits<CollectionStructure::Independent>::ValueType> ){
                j["value"] = v ;
                j["type"] = CollectionStructure::Independent ;
            } else if constexpr ( std::is_same_v<T, CollectionStructureTraits<CollectionStructure::Grouped>::ValueType> ){
                j["value"] = v ;
                j["type"] = CollectionStructure::Grouped ;
            } else if constexpr ( std::is_same_v<T, CollectionStructureTraits<CollectionStructure::Synchronized>::ValueType> ){
                j["value"] = v ;
                j["type"] = CollectionStructure::Synchronized ;
            }
        }, value);
    }

    static CollectionValue from_json(const json& j){
        const auto& type = j.at("type");
        const auto& v = j.at("value");

        if ( type == "independent" )       return v.get<CollectionStructureTraits<CollectionStructure::Independent>::ValueType>();
        else if ( type == "grouped" )      return v.get<CollectionStructureTraits<CollectionStructure::Grouped>::ValueType>();
        else if ( type == "synchronized" ) return v.get<CollectionStructureTraits<CollectionStructure::Synchronized>::ValueType>();

        throw json::type_error::create(
            302, 
            "Invalid CollectionValue type", 
            &j
        );
    }
};

template<>
struct adl_serializer<CollectionContainer> {
    static void to_json(json& j, const CollectionContainer& value){
        std::visit([&j](const auto& v){
            using T = std::decay_t<decltype(v)> ;
            if constexpr ( std::is_same_v<T, CollectionStructureTraits<CollectionStructure::Independent>::ContainerType> ){
                j["value"] = v ;
                j["type"] = "independent" ;
            } else if constexpr ( std::is_same_v<T, CollectionStructureTraits<CollectionStructure::Grouped>::ContainerType> ){
                j["value"] = v ;
                j["type"] = "grouped" ;
            } else if constexpr ( std::is_same_v<T, CollectionStructureTraits<CollectionStructure::Synchronized>::ContainerType> ){
                j["value"] = v ;
                j["type"] = "synchronized" ;
            }
        }, value);
    }

    static CollectionContainer from_json(const json& j){
        const auto& type = j.at("type");
        const auto& v = j.at("value");

        if ( type == "independent" )       return v.get<CollectionStructureTraits<CollectionStructure::Independent>::ContainerType>();
        else if ( type == "grouped" )      return v.get<CollectionStructureTraits<CollectionStructure::Grouped>::ContainerType>();
        else if ( type == "synchronized" ) return v.get<CollectionStructureTraits<CollectionStructure::Synchronized>::ContainerType>();

        throw json::type_error::create(
            302, 
            "Invalid CollectionValue type", 
            &j
        );
    }
};
}

/*
Conditional Structs
*/

template<CollectionStructureId S, bool Enabled> 
class CollectionValueStorage {};

template<CollectionStructureId S>
class CollectionValueStorage<S, true> {
private:
    using ValueType = typename CollectionStructureTraits<S>::ValueType ;
    
    ValueType value_ ;
    bool set_ = false ;

protected:
    const ValueType& value() const {
        return value_ ;
    }

    void setValue(ValueType v){
        value_ = std::move(v);
        set_ = true ;
    }

    bool valueSet() const {
        return set_ ;
    }

public:
    CollectionValueStorage() = default ;

    CollectionValueStorage(ValueType v):
        value_(std::move(v)),
        set_(true)
    {}

};

template<CollectionStructureId S, bool Enabled> 
class CollectionContainerStorage {};

template<CollectionStructureId S>
class CollectionContainerStorage<S, true> {
private:
    using ContainerType = typename CollectionStructureTraits<S>::ContainerType ;
    
    ContainerType value_ ;
    bool set_ = false ;

protected:
    const ContainerType& values() const {
        return value_ ;
    }

    void setValues(ContainerType values){
        value_ = std::move(values);
        set_ = true ;
    }

    bool valuesSet() const {
        return set_ ;
    }

public:
    CollectionContainerStorage() = default ;

    CollectionContainerStorage(ContainerType v):
        value_(std::move(v)),
        set_(true)
    {}
};

template<bool Enabled> 
class CollectionIndexStorage {};

template<>
class CollectionIndexStorage<true> {
private:
    size_t index_ ;
    bool set_ = false ;

protected:
    size_t index() const {
        return index_ ;
    }

    void setIndex(size_t idx){
        index_ = idx ;
        set_ = true ;
    }

    bool indexSet() const {
        return set_ ;
    }
    
public:
    CollectionIndexStorage() = default ;

    CollectionIndexStorage(size_t idx):
        index_(idx),
        set_(true)
    {}
};

// Storage class container
class CollectionData {
public:
    virtual ~CollectionData() = default ;
};

template <CollectionActionId A, CollectionStructureId S>
class CollectionDataImpl final :
    public CollectionData,
    public CollectionValueStorage<S, CollectionActionTraits<A>::hasValue>,
    public CollectionContainerStorage<S, CollectionActionTraits<A>::hasContainer>,
    public CollectionIndexStorage<CollectionActionTraits<A>::hasIndex>
{
    using ATraits = CollectionActionTraits<A> ;
    using STraits = CollectionStructureTraits<S> ;

    using Value = CollectionValueStorage<S, ATraits::hasValue>;
    using Container = CollectionContainerStorage<S, ATraits::hasContainer>;
    using Index = CollectionIndexStorage<ATraits::hasIndex>;

public:


};
    
#endif // COLLECTION_TRAITS_HPP_
