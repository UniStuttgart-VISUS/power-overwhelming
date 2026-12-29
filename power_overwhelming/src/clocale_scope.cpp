// <copyright file="clocale_scope.h" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "visus/pwrowg/clocale_scope.h"

#include <clocale>
#include <cstring>

#include "visus/pwrowg/string_functions.h"


/*
 * PWROWG_NAMESPACE::clocale_scope::clocale_scope
 */
PWROWG_NAMESPACE::clocale_scope::clocale_scope(_In_ const int category,
        _In_z_ const char *locale)
        : _category(category) {
    detail::safe_assign(this->_previous, ::setlocale(category, nullptr));
    if (::setlocale(category, locale) == nullptr) {
        throw std::runtime_error("Failed to set C locale.");
    }
}


/*
 * PWROWG_NAMESPACE::clocale_scope::clocale_scope
 */
PWROWG_NAMESPACE::clocale_scope::clocale_scope(_In_z_ const char *locale)
    : clocale_scope(LC_ALL, locale) { }


/*
 * PWROWG_NAMESPACE::clocale_scope::~clocale_scope
 */
PWROWG_NAMESPACE::clocale_scope::~clocale_scope(void) noexcept {
    ::setlocale(this->_category, this->_previous.as<const char>());
}