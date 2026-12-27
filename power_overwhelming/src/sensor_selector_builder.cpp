// <copyright file="sensor_selector_builder.cpp" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "visus/pwrowg/sensor_selector_builder.h"

#include <algorithm>
#include <cassert>
#include <functional>
#include <memory>
#include <regex>
#include <string>
#include <vector>

#include "visus/pwrowg/sensor_description.h"
#include "visus/pwrowg/trace.h"


PWROWG_DETAIL_NAMESPACE_BEGIN

/// <summary>
/// A selection node that requires all child nodes to accept the sensor.
/// </summary>
struct sensor_selector_conjunction_node final : public sensor_selector_node {
    std::vector<std::unique_ptr<sensor_selector_node>> conditions;
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that requires at least one child node to accept the sensor.
/// </summary>
struct sensor_selector_disjunction_node final : public sensor_selector_node {
    std::vector<std::unique_ptr<sensor_selector_node>> conditions;
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that negates the result of its child node.
/// </summary>
struct sensor_selector_negation_node final : public sensor_selector_node {
    std::unique_ptr<sensor_selector_node> condition;
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that checks a specific sensor property against a regular
/// expression.
/// </summary>
struct sensor_selector_regex_node final : public sensor_selector_node {
    static constexpr auto flags = std::regex_constants::ECMAScript
        | std::regex_constants::icase;

    std::wregex regex;
    std::function<const wchar_t *(_In_ const sensor_description&)> select;

    template<class TSelect> inline sensor_selector_regex_node(
            _In_z_ const wchar_t *regex, _In_ TSelect&& select)
        : regex(regex, flags), select(std::forward<TSelect>(select)) { }

    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that checks whether the sensor is of a specific type.
/// </summary>
struct sensor_selector_type_node final : public sensor_selector_node {
    PWROWG_NAMESPACE::sensor_type type;
    inline sensor_selector_type_node(_In_ const sensor_type type) noexcept
        : type(type) { }
    bool operator ()(_In_ const sensor_description& desc) const override;
};

PWROWG_DETAIL_NAMESPACE_END


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_conjunction_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_conjunction_node::operator ()(
        _In_ const sensor_description& desc) const {
    return std::all_of(
        this->conditions.cbegin(),
        this->conditions.cend(),
        [&desc](const std::unique_ptr<sensor_selector_node>& c) {
            assert(c != nullptr);
            return c->operator ()(desc);
        });
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_disjunction_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_disjunction_node::operator ()(
        _In_ const sensor_description& desc) const {
    return std::any_of(
        this->conditions.cbegin(),
        this->conditions.cend(),
        [&desc](const std::unique_ptr<sensor_selector_node>& c) {
            assert(c != nullptr);
            return c->operator ()(desc);
        });
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_negation_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_negation_node::operator ()(
        _In_ const sensor_description& desc) const {
    assert(this->condition != nullptr);
    return !this->condition->operator ()(desc);
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_type_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_type_node::operator ()(
        _In_ const sensor_description& desc) const {
    return desc.is_sensor_type(this->type);
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_regex_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_regex_node::operator ()(
        _In_ const sensor_description& desc) const {
    assert(this->select != nullptr);
    return std::regex_match(this->select(desc), this->regex);
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_base::~sensor_selector_base
 */
PWROWG_DETAIL_NAMESPACE::sensor_selector_base::~sensor_selector_base(
        void) noexcept {
    delete this->_node;
}


/*
 * PWROWG_NAMESPACE::sensor_selector_builder::by_vendor
 */
PWROWG_DETAIL_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector_builder::by_vendor(
        _In_z_ const wchar_t *vendor) const {
    if (vendor == nullptr) {
        throw std::invalid_argument("A valid vendor must be specified.");
    }

    return new detail::sensor_selector_regex_node(
        vendor,
        [](const sensor_description& desc) { return desc.vendor(); });
}


/*
 * PWROWG_NAMESPACE::sensor_selector_builder::of_type
 */
PWROWG_DETAIL_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector_builder::of_type(
        _In_ const sensor_type type) const {
    return new detail::sensor_selector_type_node(type);
}
