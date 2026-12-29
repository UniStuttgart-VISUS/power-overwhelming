// <copyright file="sensor_selector.h" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#if !defined(_PWROWG_SENSOR_SELECTOR_H)
#define _PWROWG_SENSOR_SELECTOR_H
#pragma once

#include "visus/pwrowg/guid.h"
#include "visus/pwrowg/sensor_type.h"


PWROWG_NAMESPACE_BEGIN

// Forward declarations.
class sensor_description;
namespace detail { struct sensor_selector_node; }


/// <summary>
/// Implements a runtime decision tree which sensor should be included in a
/// <see cref="sensor_array" />.
/// </summary>
/// <remarks>
/// The <see cref="sensor_selector" /> is a functor object that implements a
/// dynamic decision tree to determine whether a sensor should be included in a
/// <see cref="sensor_array" />. The tree can be built using the static factory
/// methods of this class.
/// </remarks>
class POWER_OVERWHELMING_API sensor_selector final {

public:

    /// <summary>
    /// Selects all sensors that are accepted by both <paramref name="lhs" /> and
    /// <paramref name="rhs" />.
    /// </summary>
    /// <param name="lhs">A sensor selector.</param>
    /// <param name="rhs">A sensor selector.</param>
    /// <returns>A new selector that selects all sensors matching both inputs.
    /// </returns>
    static sensor_selector conjunction(
        _Inout_ sensor_selector&& lhs,
        _Inout_ sensor_selector&& rhs);

    /// <summary>
    /// Selects all sensors that are accepted by either <paramref name="lhs" /> or
    /// <paramref name="rhs" />.
    /// </summary>
    /// <param name="lhs">A sensor selector.</param>
    /// <param name="rhs">A sensor selector.</param>
    /// <returns>A new selector that selects all sensors matching any of the
    /// inputs.</returns>
    static sensor_selector disjunction(
        _Inout_ sensor_selector&& lhs,
        _Inout_ sensor_selector&& rhs);

    /// <summary>
    /// Selects all sensors of the specified sensor class.
    /// </summary>
    /// <param name="clsid">The GUID representing the configuration class of the
    /// sensor to select.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_class(_In_ const guid& clsid);

    /// <summary>
    /// Selects all sensors with a matching <paramref name="id" />.
    /// </summary>
    /// <param name="id">A regular expression for the sensor ID. This
    /// cannot be <see langword="nullptr /">.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_id(_In_z_ const wchar_t *id);

    /// <summary>
    /// Loads a selector from a JSON file.
    /// </summary>
    /// <param name="path">The path to the JSON file.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_json(_In_z_ const wchar_t *path);

    /// <summary>
    /// Loads a selector from a JSON file.
    /// </summary>
    /// <param name="path">The path to the JSON file.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_json(_In_z_ const char *path);

    /// <summary>
    /// Selects all sensors with a matching <paramref name="label" />.
    /// </summary>
    /// <param name="label">A regular expression for the user-defined sensor
    /// label. This cannot be <see langword="nullptr /">.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_label(_In_z_ const wchar_t *label);

    /// <summary>
    /// Selects all sensors with a matching friendly <paramref name="name" />.
    /// </summary>
    /// <param name="name">A regular expression for the sensor's friendly name.
    /// This cannot be <see langword="nullptr /">.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_name(_In_z_ const wchar_t *name);

    /// <summary>
    /// Selects all sensors with a matching <paramref name="path" />.
    /// </summary>
    /// <param name="path">A regular expression for the device path of the
    /// sensor. This cannot be <see langword="nullptr /">.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_path(_In_z_ const wchar_t *path);

    /// <summary>
    /// Selects all sensors of the specified <paramref name="type" />.
    /// </summary>
    /// <param name="type">The type of the sensors to be selected. All of the
    /// bits must be set for the selection to succeed.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_type(_In_ const sensor_type type);

    /// <summary>
    /// Selects all sensors from the specified <paramref name="vendor" />.
    /// </summary>
    /// <param name="vendor">A regular expression for the vendor name. This
    /// cannot be <see langword="nullptr /">.</param>
    /// <returns>A new selector representing the selection.</returns>
    static sensor_selector from_vendor(_In_z_ const wchar_t *vendor);

    /// <summary>
    /// Selects all sensors that are rejected by the given
    /// <paramref name="selector" />.
    /// </summary>
    /// <param name="selector">A sensor selector.</param>
    /// <returns>A new selector that rejects all sensors matching the given
    /// selection.</returns>
    static sensor_selector negation(_Inout_ sensor_selector&& selector);

    /// <summary>
    /// Initialise from move.
    /// </summary>
    /// <param name="rhs">The object to be moved.</param>
    inline sensor_selector(_Inout_ sensor_selector&& rhs) noexcept
            : _root(rhs._root) {
        rhs._root = nullptr;
    }

    /// <summary>
    /// Finalises the instance.
    /// </summary>
    inline ~sensor_selector(void) noexcept {
        delete this->_root;
    }

    /// <summary>
    /// Saves the selector to a JSON file.
    /// </summary>
    /// <param name="path">The path to the output file.</param>
    void save(_In_z_ const wchar_t *path) const;

    /// <summary>
    /// Saves the selector to a JSON file.
    /// </summary>
    /// <param name="path">The path to the output file.</param>
    void save(_In_z_ const char *path) const;

    /// <summary>
    /// Move assignment.
    /// </summary>
    /// <param name="rhs">The object to be moved.</param>
    /// <returns><c>*<see langword="this" /></c>.</returns>
    sensor_selector& operator =(_Inout_ sensor_selector&& rhs) noexcept;

    /// <summary>
    /// Answer whether the specified sensor should be included in the array.
    /// </summary>
    /// <param name="desc">The sensor to be tested.</param>
    /// <returns><see langword="true" /> if the sensor should be included,
    /// <see langword="false" /> otherwise.</returns>
    bool operator ()(_In_ const sensor_description& desc) const;

private:

    /// <summary>
    /// Initialises a new instance.
    /// </summary>
    inline sensor_selector(_In_opt_ detail::sensor_selector_node *root) noexcept
        : _root(root) { }

    detail::sensor_selector_node *_root;
};

PWROWG_NAMESPACE_END

#endif /* !defined(_PWROWG_SENSOR_SELECTOR_H) */
