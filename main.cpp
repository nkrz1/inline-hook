#include "stdafx.h"
#include "core/inline.h"
#include "demo/demo.h"

extern "C" {

    VOID UnloadDriver( PDRIVER_OBJECT DriverObject ) {
        UNREFERENCED_PARAMETER( DriverObject );

        // unload with patches still active leaves stale jumps in the image
        demo::shutdown();
    }

    NTSTATUS DriverInitialize( PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath ) {
        UNREFERENCED_PARAMETER( RegistryPath );

        global::helper::driver_object = DriverObject;

        demo::initialize();

        DriverObject->DriverUnload = UnloadDriver;
        return STATUS_SUCCESS;
    }

    NTSTATUS DriverEntry( PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath ) {
        return DriverInitialize( DriverObject, RegistryPath );
    }

}
