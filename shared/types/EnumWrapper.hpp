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

#ifndef ENUM_WRAPPER_HPP_
#define ENUM_WRAPPER_HPP_

#include <cstddef>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <type_traits>

using json = nlohmann::json ;

template <typename Derived, typename Enum, size_t Count>
class EnumWrapper {
public:
    using underlyingType = std::underlying_type_t<Enum> ;

    static constexpr size_t count = Count ;

    // constructors
    constexpr EnumWrapper() = default ;
    constexpr EnumWrapper(Enum value): value_(value){ validate(value); }

    // access underlying enum
    constexpr operator Enum() const noexcept { return value_ ; }
    constexpr Enum value() const noexcept { return value_ ; }

    // conversions
    constexpr underlyingType toInteger() const noexcept {
        return static_cast<underlyingType>(value_);
    }

    static constexpr Derived fromInteger(underlyingType value){
        // signed value type can't be negative
        if constexpr ( std::is_signed_v<underlyingType> ){
            if ( value < 0 ) throw std::invalid_argument("Invalid enum value");
        }

        // also can't be greater than count
        if ( static_cast<size_t>(value) >= Count ){
            throw std::invalid_argument("Invalid enum value");
        }

        return static_cast<Derived>(static_cast<Enum>(value));
    }
    
    std::string toString() const {
        validate(value_);
        return std::string(Derived::names[static_cast<size_t>(value_)]);
    }

    static std::string toString(Enum v){
        validate(v);
        return std::string(Derived::names[static_cast<size_t>(v)]);
    }

    static Derived fromString(std::string_view str){
        for ( size_t i = 0; i < Count; ++i ){
            if ( Derived::names[i] == str ){
                return static_cast<Derived>(static_cast<Enum>(i));
            }
        }
        throw std::invalid_argument("Unknown enum value: " + std::string(str));
    }

    static constexpr const auto& getNames() noexcept {
        return Derived::names ;
    }

    // Comparisons
    constexpr bool operator==(const EnumWrapper& other) const noexcept {
        return value_ == other.value_ ;
    }

    constexpr bool operator!=(const EnumWrapper& other) const noexcept {
        return !(*this == other);
    }

    constexpr bool operator==(Enum other) const noexcept {
        return value_ == other ;
    }

    constexpr bool operator!=(Enum other) const noexcept {
        return value_ != other ;
    }

    // JSON serialization via ADL
    friend void to_json(
        nlohmann::json& j,
        const EnumWrapper& value
    ) {
        j = value.toString();
    }

    friend void from_json(
        const nlohmann::json& j,
        EnumWrapper& value
    ) {
        value = Derived::fromString(
            j.get<std::string>()
        );
    }

    // enum iteration
    static constexpr auto values(){
        std::array<Enum, Count> result ;

        for ( size_t i = 0; i < Count; ++i ){
            result[i] = static_cast<Enum>(i);
        }

        return result ;
    }

protected:
    static constexpr void validate(Enum value){
        const auto index = static_cast<size_t>(value);

        if ( index >= Count ){
            throw std::invalid_argument("Invalid enum value");
        }
    }

private:
    Enum value_{static_cast<Enum>(0)};

    
};

/*
Macro for defining Derived enums
Two generation options
    1) enum matches the string representation: X(name)
    2) x macro list defines enum and string separately X(name, str)
*/ 

// helper: this allows other helpers to expand into the X-macro list
// i.e., ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_COUNT)
#define ENUM_WRAPPER_EXPAND_LIST(List, Macro) List(Macro)

#define ENUM_WRAPPER_VALUE(name) name,
#define ENUM_WRAPPER_STRING(name) #name,

#define ENUM_WRAPPER_VALUE_NAMED(name, str) name,
#define ENUM_WRAPPER_STRING_NAMED(name, str) #str,

// helper: produce Count const (add 1 for each in list)
#define ENUM_WRAPPER_COUNT(name, ...) + 1

// helper: produce convenience Derived::MyEnumValue references
#define ENUM_WRAPPER_CONST(name, ...) \
    static constexpr auto name = EnumType::name ;

// full class generation (enum matches string)
#define GENERATE_ENUM_CLASS(Name, Underlying, List)              \
    enum class Name##Id : Underlying {                           \
        ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_VALUE)       \
    };                                                           \
                                                                 \
    class Name : public EnumWrapper<                             \
        Name, Name##Id,                                          \
        static_cast<size_t>(                                     \
            0 ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_COUNT) \
        )> {                                                     \
        using Base = EnumWrapper<                                \
            Name, Name##Id,                                      \
            static_cast<size_t>(                                 \
            0 ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_COUNT) \
            )>;                                                  \
        using EnumType = Name##Id ;                              \
                                                                 \
    public:                                                      \
        using Base::Base ;                                       \
                                                                 \
        ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_CONST)       \
                                                                 \
        static constexpr std::array<                             \
            std::string_view, Base::count                        \
        > names = { ENUM_WRAPPER_EXPAND_LIST(                    \
            List, ENUM_WRAPPER_STRING                            \
        )};                                                      \
                                                                 \
    };

// full class generation (enum matches string)
#define GENERATE_NAMED_ENUM_CLASS(Name, Underlying, List)        \
    enum class Name##Id : Underlying {                           \
        ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_VALUE_NAMED) \
    };                                                           \
                                                                 \
    class Name : public EnumWrapper<                             \
        Name, Name##Id,                                          \
        static_cast<size_t>(                                     \
            0 ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_COUNT) \
        )> {                                                     \
        using Base = EnumWrapper<                                \
            Name, Name##Id,                                      \
            static_cast<size_t>(                                 \
            0 ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_COUNT) \
            )>;                                                  \
        using EnumType = Name##Id ;                              \
                                                                 \
    public:                                                      \
        using Base::Base ;                                       \
                                                                 \
        ENUM_WRAPPER_EXPAND_LIST(List, ENUM_WRAPPER_CONST)       \
                                                                 \
        static constexpr std::array<                             \
            std::string_view, Base::count                        \
        > names = { ENUM_WRAPPER_EXPAND_LIST(                    \
            List, ENUM_WRAPPER_STRING_NAMED                      \
        )};                                                      \
                                                                 \
    };
    
#endif // ENUM_WRAPPER_HPP_