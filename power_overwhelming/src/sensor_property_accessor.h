// <copyright file="sensor_property_accessor.h" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#if !defined(_PWROWG_SENSOR_PROPERTY_ACCESSOR_H)
#define _PWROWG_SENSOR_PROPERTY_ACCESSOR_H
#pragma once

#include "visus/pwrowg/sensor_description.h"
#include "visus/pwrowg/sensor_property.h"


PWROWG_DETAIL_NAMESPACE_BEGIN

/// <summary>
/// Allows for accessing sensor properties based on a compile-time constant
/// property identifier.
/// </summary>
/// <typeparam name="Property">The property identifier to reflect on.
/// </typeparam>
template<sensor_property Property>
struct sensor_property_accessor;

/// <summary>
/// Specialisation for <see cref="sensor_property::id"/>.
/// </summary>
template<> struct sensor_property_accessor<sensor_property::id> {
    typedef const wchar_t *value_type;
    static constexpr char *name = u8"id";
    static inline _Ret_maybenull_z_ value_type get(
            _In_ const sensor_description& desc) noexcept {
        return desc.id();
    }
};

/// <summary>
/// Specialisation for <see cref="sensor_property::label"/>.
/// </summary>
template<> struct sensor_property_accessor<sensor_property::label> {
    typedef const wchar_t *value_type;
    static constexpr char *name = u8"label";
    static inline _Ret_maybenull_z_ value_type get(
            _In_ const sensor_description& desc) noexcept {
        return desc.label();
    }
};

/// <summary>
/// Specialisation for <see cref="sensor_property::name"/>.
/// </summary>
template<> struct sensor_property_accessor<sensor_property::name> {
    typedef const wchar_t *value_type;
    static constexpr char *name = u8"name";
    static inline _Ret_maybenull_z_ value_type get(
            _In_ const sensor_description& desc) noexcept {
        return desc.name();
    }
};

/// <summary>
/// Specialisation for <see cref="sensor_property::path"/>.
/// </summary>
template<> struct sensor_property_accessor<sensor_property::path> {
    typedef const wchar_t *value_type;
    static constexpr char *name = u8"path";
    static inline _Ret_maybenull_z_ value_type get(
            _In_ const sensor_description& desc) noexcept {
        return desc.path();
    }
};

//reading_type,
//reading_unit,

/// <summary>
/// Specialisation for <see cref="sensor_property::sensor_class"/>.
/// </summary>
template<> struct sensor_property_accessor<sensor_property::sensor_class> {
    typedef guid value_type;
    static constexpr char *name = u8"class";
    static inline const value_type& get(
            _In_ const sensor_description& desc) noexcept {
        return desc.sensor_class();
    }
};

/// <summary>
/// Specialisation for <see cref="sensor_property::sensor_type"/>.
/// </summary>
template<> struct sensor_property_accessor<sensor_property::sensor_type> {
    typedef sensor_type value_type;
    static constexpr char *name = u8"type";
    static inline value_type get(
            _In_ const sensor_description& desc) noexcept {
        return desc.sensor_type();
    }
};

/// <summary>
/// Specialisation for <see cref="sensor_property::vendor"/>.
/// </summary>
template<> struct sensor_property_accessor<sensor_property::vendor> {
    typedef const wchar_t *value_type;
    static constexpr char *name = u8"vendor";
    static inline _Ret_maybenull_z_ value_type get(
            _In_ const sensor_description& desc) noexcept {
        return desc.vendor();
    }
};

PWROWG_DETAIL_NAMESPACE_END

#endif /* !defined(_PWROWG_SENSOR_PROPERTY_ACCESSOR_H) */
