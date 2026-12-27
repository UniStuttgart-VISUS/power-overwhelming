// <copyright file="sensor_selector.cpp" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "visus/pwrowg/sensor_selector.h"

#include <algorithm>
#include <cassert>
#include <memory>
#include <vector>

#include "visus/pwrowg/trace.h"


PWROWG_DETAIL_NAMESPACE_BEGIN

/// <summary>
/// The interface of a node in the selection tree.
/// </summary>
struct sensor_selection_node {
    virtual ~sensor_selection_node(void) noexcept = default;
    virtual bool operator ()(_In_ const sensor_description& desc) const = 0;
};


/// <summary>
/// A selection node that requires all child nodes to accept the sensor.
/// </summary>
struct sensor_selection_conjunction_node final : public sensor_selection_node {
    std::vector<std::unique_ptr<sensor_selection_node>> conditions;
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that requires at least one child node to accept the sensor.
/// </summary>
struct sensor_selection_disjunction_node final : public sensor_selection_node {
    std::vector<std::unique_ptr<sensor_selection_node>> conditions;
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that negates the result of its child node.
/// </summary>
struct sensor_selection_negation_node final : public sensor_selection_node {
    std::unique_ptr<sensor_selection_node> condition;
    bool operator ()(_In_ const sensor_description& desc) const override;
};

PWROWG_DETAIL_NAMESPACE_END


/*
 * PWROWG_NAMESPACE::sensor_selector::operator =
 */
PWROWG_NAMESPACE::sensor_selector&
PWROWG_NAMESPACE::sensor_selector::operator =(
        _Inout_ sensor_selector&& rhs) noexcept {
    if (this != std::addressof(rhs)) {
        this->clear();
        this->_root = rhs._root;
        rhs._root = nullptr;
    }

    return *this;
}


/*
 * PWROWG_NAMESPACE::sensor_selector::operator ()
 */
bool PWROWG_NAMESPACE::sensor_selector::operator ()(
        _In_ const sensor_description& desc) const {
    if (this->_root == nullptr) {
        PWROWG_TRACE(_T("Accepting all sensors as the selection tree is ")
            _T("empty."));
        return true;
    }

    return this->_root->operator ()(desc);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::clear
 */
void PWROWG_NAMESPACE::sensor_selector::clear(void) noexcept {
    delete this->_root;
    this->_root = nullptr;
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selection_conjunction_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selection_conjunction_node::operator ()(
        _In_ const sensor_description& desc) const {
    return std::all_of(
        this->conditions.cbegin(),
        this->conditions.cend(),
        [&desc](const std::unique_ptr<sensor_selection_node>& c) {
            assert(c != nullptr);
            return c->operator ()(desc);
        });
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selection_disjunction_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selection_disjunction_node::operator ()(
        _In_ const sensor_description& desc) const {
    return std::any_of(
        this->conditions.cbegin(),
        this->conditions.cend(),
        [&desc](const std::unique_ptr<sensor_selection_node>& c) {
            assert(c != nullptr);
            return c->operator ()(desc);
        });
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selection_negation_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selection_negation_node::operator ()(
        _In_ const sensor_description& desc) const {
    assert(this->condition != nullptr);
    return !this->condition->operator ()(desc);
}