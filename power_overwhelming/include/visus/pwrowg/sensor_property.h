// <copyright file="sensor_property.h" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#if !defined(_PWROWG_SENSOR_PROPERTY_H)
#define _PWROWG_SENSOR_PROPERTY_H
#pragma once

#include "visus/pwrowg/api.h"


PWROWG_NAMESPACE_BEGIN

/// <summary>
/// Identities the properties of a sensor stored in a
/// <see cref="sensor_description" />.
/// </summary>
enum class sensor_property {

    /// <summary>
    /// Identifies the unique ID of a sensor instance.
    /// </summary>
    id,

    /// <summary>
    /// Identifies the user-assigned label attached to a sensor instance.
    /// </summary>
    label,

    /// <summary>
    /// Identifies the friendly name of a sensor.
    /// </summary>
    name,

    /// <summary>
    /// Identifies a sensor-specific path identifying the data source.
    /// </summary>
    path,

    /// <summary>
    /// Identifies the type of readings produced by a sensor.
    /// </summary>
    reading_type,

    /// <summary>
    /// Identifies the unit the quantity is measured in.
    /// </summary>
    reading_unit,

    /// <summary>
    /// Identifies the unique sensor class ID from the description type.
    /// </summary>
    sensor_class,

    /// <summary>
    /// Identifies the type of the sensor.
    /// </summary>
    sensor_type,

    /// <summary>
    /// Identifies the vendor of the sensor.
    /// </summary>
    vendor
};

PWROWG_NAMESPACE_END

#endif /* !defined(_PWROWG_SENSOR_PROPERTY_H) */
