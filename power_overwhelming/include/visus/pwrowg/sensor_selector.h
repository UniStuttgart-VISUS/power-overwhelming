// <copyright file="sensor_selector.h" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#if !defined(_PWROWG_SENSOR_SELECTOR_H)
#define _PWROWG_SENSOR_SELECTOR_H
#pragma once

#include "visus/pwrowg/sensor_description.h"


PWROWG_NAMESPACE_BEGIN

// Forward declarations
class sensor_description;
namespace detail { struct sensor_selection_node; }


/// <summary>
/// Implements a runtime decision tree which sensor should be included in a
/// <see cref="sensor_array" />.
/// </summary>
class POWER_OVERWHELMING_API sensor_selector final {

public:

    /// <summary>
    /// Initialises a new instance.
    /// </summary>
    inline sensor_selector(void) noexcept : _root(nullptr) { }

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
        this->clear();
    }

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

    void clear(void) noexcept;

    detail::sensor_selection_node *_root;
};

PWROWG_NAMESPACE_END

#endif /* !defined(_PWROWG_SENSOR_SELECTOR_H) */
