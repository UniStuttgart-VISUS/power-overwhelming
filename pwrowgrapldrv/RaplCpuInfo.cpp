// <copyright file="RaplCpuInfo.cpp" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "RaplCpuInfo.h"

#include <intrin.h>

NTSTATUS RaplGetCpuInfo(_In_ RaplCpuInfo& dst);