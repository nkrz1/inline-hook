#pragma once

#include <ntifs.h>
#include <ntddk.h>
#include <intrin.h>

#define ALLOC_TAG 'kliH'

extern "C" {
    NTSTATUS DriverEntry( PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath );
}

namespace global {
    namespace helper {
        inline PDRIVER_OBJECT driver_object = nullptr;
    }
}
