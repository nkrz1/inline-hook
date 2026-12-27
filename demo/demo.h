#pragma once
#include "../stdafx.h"
#include "../core/inline.h"

namespace demo {

    __declspec( noinline ) static int demo_add( int a, int b ) {
        volatile int x = a;
        volatile int y = b;
        int result = 0;
        for ( int i = 0; i < 2; i++ ) result = x + y;
        return result;
    }

    // read only demo: shows the target bytes but installs no patch
    inline void initialize() {
        UCHAR bytes[ inline_hook::PATCH_SIZE ] = {};

        DbgPrint( "[inline-hook] demo_add = %d\n", demo_add( 2, 3 ) );
        DbgPrint( "[inline-hook] demo_add at %p\n", demo_add );

        if ( !inline_hook::read_bytes( ( PVOID )demo_add, bytes, sizeof( bytes ) ) ) {
            DbgPrint( "[inline-hook] read failed\n" );
            return;
        }

        DbgPrint( "[inline-hook] first bytes = %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n",
                  bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5],
                  bytes[6], bytes[7], bytes[8], bytes[9], bytes[10], bytes[11] );
    }

    inline void shutdown() {
        inline_hook::remove_all();
    }

}
