// <copyright file="clocale_scope.h" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#if !defined(_PWROWG_CLOCALE_SCOPE_H)
#define _PWROWG_CLOCALE_SCOPE_H
#pragma once

#include "visus/pwrowg/blob.h"


PWROWG_NAMESPACE_BEGIN

/// <summary>
/// A RAII scope that temporarily sets the C locale.
/// </summary>
class POWER_OVERWHELMING_API clocale_scope final {

public:

    /// <summary>
    /// Initialises a new instance.
    /// </summary>
    /// <param name="category">The category to modify.</param>
    /// <param name="locale">The locale to be set.</param>
    clocale_scope(_In_ const int category, _In_z_ const char *locale);

    /// <summary>
    /// Initialises a new instance.
    /// </summary>
    /// <param name="locale">The locale to be set.</param>
    explicit clocale_scope(_In_z_ const char *locale);

    clocale_scope(const clocale_scope&) = delete;

    /// <summary>
    /// Finalises the instance.
    /// </summary>
    /// <param name=""></param>
    ~clocale_scope(void) noexcept;

    clocale_scope& operator =(const clocale_scope&) = delete;

private:

    int _category;
    blob _previous;
};

PWROWG_NAMESPACE_END

#endif /* !defined(_PWROWG_CLOCALE_SCOPE_H) */