// <copyright file="RaplCpuInfo.cpp" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "RaplCpuInfo.h"

#include <intrin.h>


/*
 * ::RaplGetCpuInfo
 */
NTSTATUS RaplGetCpuInfo(_In_ RaplCpuInfo& dst) {
    __int32 info[4];
    NTSTATUS status = STATUS_SUCCESS;

    if (NT_SUCCESS(status)) {
        ::__cpuid(info, 0);
        if (info[0] < 2) {
            // We need to be able to retrieve the family and model, which is at
            // index 1.
            status = STATUS_UNSUCCESSFUL;
        }
    }

    if (NT_SUCCESS(status)) {
        char vendor[3 * sizeof(__int32) + 1];
        ::RtlZeroMemory(vendor, sizeof(vendor));

        // Kansas city shuffle.
        *reinterpret_cast<__int32 *>(vendor + 0) = info[1];
        *reinterpret_cast<__int32 *>(vendor + 4) = info[3];
        *reinterpret_cast<__int32 *>(vendor + 8) = info[2];
        KdPrint(("[PWROWG] CPU vendor string is \"%hs\".\r\n", vendor));

#define _IS_VENDOR(v) (::strncmp(vendor, (v), sizeof(vendor)) == 0)
        if (_IS_VENDOR("AuthenticAMD") || _IS_VENDOR("AMDisbetter!")) {
            dst.Vendor = RaplCpuVendor::Amd;
        } else if (_IS_VENDOR("GenuineIntel")) {
            dst.Vendor = RaplCpuVendor::Intel;
        } else {
            dst.Vendor = RaplCpuVendor::Other;
        }
#undef _IS_VENDOR
        KdPrint(("[PWROWG] CPU vendor %d.\r\n", dst.Vendor));
    }

    if (NT_SUCCESS(status)) {
        ::__cpuid(info, 1);
        dst.Stepping = (info[0] & 0x0000000F) >> 0;
        dst.BaseModel = (info[0] & 0x000000F0) >> 4;
        dst.BaseFamily = (info[0] & 0x00000F00) >> 8;
        dst.ExtendedModel = (info[0] & 0x0000F0000) >> 16;
        dst.ExtendedFamily = (info[0] & 0x00FF00000) >> 20;
        KdPrint(("[PWROWG] CPU family is 0x%hhx, 0x%hhx.\r\n", dst.BaseFamily,
            dst.ExtendedFamily));
        KdPrint(("[PWROWG] CPU model is 0x%hhx, 0x%hhx.\r\n", dst.BaseModel,
            dst.ExtendedModel));
        KdPrint(("[PWROWG] CPU stepping is 0x%hhx.\r\n", dst.Stepping));
    }

    return status;
}