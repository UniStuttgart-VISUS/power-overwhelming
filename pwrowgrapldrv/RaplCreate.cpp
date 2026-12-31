// <copyright file="RaplCreate.cpp" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2023 - 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "RaplCpuInfo.h"
#include "RaplDriver.h"
#include "RaplString.h"
#include "RaplThreadAffinity.h"



/// <summary>
/// The framework calls the driver's <c>EvtDeviceFileCreate</c> callback when
/// it receives an <c>IRP_MJ_CREATE</c> request.
/// </summary>
/// <remarks>
/// <para>Cf. https://github.com/microsoft/Windows-driver-samples/blob/f28183b782d1f113492f6eea424172f2addaf565/general/ioctl/kmdf/sys/nonpnp.c#L400
/// </para>
/// <para>The system sends this request when a user application opens the device
/// to perform an I/O operation, such as reading or writing a file. This
/// callback is called synchronously, in the fileContext of the thread that created
/// the <c>IRP_MJ_CREATE</c> request.</para>
/// <param name="device"></param>
/// <param name="request"></param>
/// <param name="fileObject"></param>
extern "C" void RaplCreate(_In_ WDFDEVICE device, _In_ WDFREQUEST request,
        _In_ WDFFILEOBJECT fileObject) {
    ASSERT(fileObject != nullptr);
    PAGED_CODE();

    RaplCpuInfo cpuInfo { 0 };
    GROUP_AFFINITY originalAffinity { 0 };
    WDF_REQUEST_PARAMETERS parameters { 0 };
    NTSTATUS status = STATUS_SUCCESS;

    // Retrieve the parameters and make sure that we accept nothing but opening
    // existing files for reading them.
    ::WdfRequestGetParameters(request, &parameters);
    //parameters.Parameters.Create.

    // Get the device context, which we need for global settings.
    const auto deviceContext = ::GetRaplDeviceContext(device);
    ASSERT(deviceContext != nullptr);

    // Retrieve our custom fileContext structure. As we have registered it in the
    // file object config of RaplDeviceAdd, the framework should have already
    // allocated this for us.
    const auto fileContext = ::GetRaplFileContext(fileObject);
    ASSERT(fileContext != nullptr);

    // Parsed filename has "\" in the begining. The object manager strips all
    // "\" except one, after the device name.
    const auto fileName = ::WdfFileObjectGetFileName(fileObject);
    KdPrint(("[PWROWG] Open \"%wZ\"\r\n", fileName));

    // The file name must be the number of the core, i.e. an integral number in
    // the decimal system. If the path is empty or if it contains anything but a
    // number, this is illegal and we reject this as "file not found".
    if (NT_SUCCESS(status)) {
        if (fileName->Length < 2) {
            KdPrint(("[PWROWG] Cannot open a volume.\r\n"));
            status = STATUS_NOT_FOUND;
        }
    }

    if (NT_SUCCESS(status)) {
        ASSERT(fileName->Length >= 2);
        if (!NT_SUCCESS(::RaplParseInt32(fileContext->Core, *fileName, 1))) {
            KdPrint(("[PWROWG] Parsing the logical core number failed.\r\n"));
            status = STATUS_NOT_FOUND;
        }
    }

    KdPrint(("[PWROWG] Complete open with 0x%x\r\n", status));
    ::WdfRequestComplete(request, status);
}
