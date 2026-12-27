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

#include "visus/pwrowg/sensor_selector_builder.h"
#include "visus/pwrowg/trace.h"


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
