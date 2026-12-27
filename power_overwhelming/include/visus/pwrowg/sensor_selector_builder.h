// <copyright file="sensor_selector_builder.h" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#if !defined(_PWROWG_SENSOR_SELECTOR_BUILDER_H)
#define _PWROWG_SENSOR_SELECTOR_BUILDER_H
#pragma once

#include "visus/pwrowg/guid.h"
#include "visus/pwrowg/sensor_type.h"


// Forward declarations.
PWROWG_NAMESPACE_BEGIN
class sensor_description;
class sensor_selector_builder;
PWROWG_NAMESPACE_END


PWROWG_DETAIL_NAMESPACE_BEGIN

/// <summary>
/// The interface of a node in the selection tree.
/// </summary>
/// <remarks>
/// The selection tree builder will create derived, opaque instances of this
/// interface to build the decision tree. Applications should not make any
/// assumptions about the concrete types of the nodes.
/// </remarks>
struct sensor_selector_node {

    /// <summary>
    /// Finalises the instance.
    /// </summary>
    virtual ~sensor_selector_node(void) noexcept = default;

    /// <summary>
    /// Answer whether a sensor should be included in the array.
    /// </summary>
    /// <param name="desc">The description of the sensor.</param>
    /// <returns><see langword="true" /> if the description passes the selection
    /// filter, <see langword="false" /> otherwise.</returns>
    virtual bool operator ()(_In_ const sensor_description& desc) const = 0;
};


/// <summary>
/// Base class for <see cref="sensor_selector" /> builders.
/// </summary>
/// <remarks>
/// This class only manages the node representing a subtree of the decision
/// tree. It should not be used directly by applications as it requires the
/// contained nodes being constructed correctly. No sanity checks are performed
/// by this class.
/// </remarks>
class POWER_OVERWHELMING_API sensor_selector_base {

public:

    sensor_selector_base(const sensor_selector_base&) = delete;

    /// <summary>
    /// Finalises the instance.
    /// </summary>
    virtual ~sensor_selector_base(void) noexcept;

    sensor_selector_base& operator =(const sensor_selector_base&) = delete;

protected:

    /// <summary>
    /// Initialises a new instance.
    /// </summary>
    /// <param name="node">The node representing the subtree created by this
    /// builder. If valid, the instance must have been allocated on the heap
    /// using <see langword="new" />. This parameter defaults to
    /// <see langword="nullptr" />.</param>
    inline explicit sensor_selector_base(
            _In_opt_ sensor_selector_node *node = nullptr) noexcept
        : _node(node) { }

    sensor_selector_node *_node;
};


class POWER_OVERWHELMING_API sensor_selector_conjunction final
        : public sensor_selector_base {
};


class POWER_OVERWHELMING_API sensor_selector_disjunction final
    : public sensor_selector_base {
};


/// <summary>
/// A builder that has selected a sensor description based on a specific
/// property.
/// </summary>
class POWER_OVERWHELMING_API sensor_selector final
        : public sensor_selector_base {


    //sensor_selector_conjunction_builder and_then(void) const;

    //sensor_selector_disjunction_builder or_else(void) const;

private:

    inline sensor_selector(_In_ sensor_selector_node *node) noexcept
        : sensor_selector_base(node) { }

    friend class PWROWG_NAMESPACE::sensor_selector_builder;
};

PWROWG_DETAIL_NAMESPACE_END


PWROWG_NAMESPACE_BEGIN

/// <summary>
/// A builder for <see cref="sensor_selector" /> instances.
/// </summary>
class POWER_OVERWHELMING_API sensor_selector_builder final {

public:

    /// <summary>
    /// Selects all sensors from the specified <paramref name="vendor" />.
    /// </summary>
    /// <param name="vendor">A regular expression for the vendor name. This
    /// cannot be <see langword="nullptr /">.</param>
    /// <returns>A new builder representing the selection.</returns>
    detail::sensor_selector by_vendor(_In_z_ const wchar_t *vendor) const;

    //detail::sensor_selector of_class(_In_ const guid& clazz) const;

    /// <summary>
    /// Selects all sensors of the specified <paramref name="type" />.
    /// </summary>
    /// <param name="type">The type of the sensors to be selected. All of the
    /// bits must be set for the selection to succeed.</param>
    /// <returns>A new builder representing the selection.</returns>
    detail::sensor_selector of_type(_In_ const sensor_type type) const;

    //detail::sensor_selector with_id(_In_z_ const wchar_t *id) const;

    //detail::sensor_selector with_label(_In_z_ const wchar_t *label) const;

    //detail::sensor_selector with_name(_In_z_ const wchar_t *name) const;

    //detail::sensor_selector with_path(_In_z_ const wchar_t *path) const;
};

PWROWG_NAMESPACE_END

#endif /* !defined(_PWROWG_SENSOR_SELECTOR_BUILDER_H) */


inline void hugo() {
    visus::pwrowg::sensor_selector_builder builder;
    auto b = builder.by_vendor(L"NVIDIA");
}