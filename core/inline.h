#pragma once
#include "../stdafx.h"

namespace inline_hook {

    static constexpr int MAX_PATCHES = 32;
    static constexpr SIZE_T PATCH_SIZE = 12;

    struct patch_entry {
        PVOID target;
        UCHAR original[ PATCH_SIZE ];
        bool  installed;
    };

    inline patch_entry g_patches[ MAX_PATCHES ] = {};

    inline bool write_bytes( PVOID dst, const void* src, SIZE_T size ) {
        if ( !dst || !src || !size ) return false;
        if ( !MmIsAddressValid( dst ) ) return false;

        // wp bit off with interrupts blocked or the write faults on read-only code
        _disable();
        UINT64 cr0 = __readcr0();
        __writecr0( cr0 & ~( 1ULL << 16 ) );
        RtlCopyMemory( dst, src, size );
        __writecr0( cr0 );
        _enable();
        return true;
    }

    inline bool read_bytes( PVOID src, void* dst, SIZE_T size ) {
        if ( !src || !dst || !size ) return false;
        if ( !MmIsAddressValid( src ) ) return false;
        RtlCopyMemory( dst, src, size );
        return true;
    }

    inline bool install( PVOID target, PVOID handler ) {
        if ( !target || !handler ) return false;

        for ( int i = 0; i < MAX_PATCHES; i++ )
            if ( g_patches[ i ].installed && g_patches[ i ].target == target ) return false;

        patch_entry* slot = nullptr;
        for ( int i = 0; i < MAX_PATCHES; i++ ) {
            if ( !g_patches[ i ].installed ) {
                slot = &g_patches[ i ];
                break;
            }
        }
        if ( !slot ) return false;

        // 12 bytes cover the whole jump so a short tail can not run into the next function
        UCHAR patch[ PATCH_SIZE ];
        patch[ 0 ] = 0x48;
        patch[ 1 ] = 0xB8;
        *( UINT64* )( patch + 2 ) = ( UINT64 )handler;
        patch[ 10 ] = 0xFF;
        patch[ 11 ] = 0xE0;

        if ( !read_bytes( target, slot->original, PATCH_SIZE ) ) return false;
        if ( !write_bytes( target, patch, PATCH_SIZE ) ) return false;

        slot->target    = target;
        slot->installed = true;
        return true;
    }

    inline bool remove( PVOID target ) {
        if ( !target ) return false;

        for ( int i = 0; i < MAX_PATCHES; i++ ) {
            if ( g_patches[ i ].installed && g_patches[ i ].target == target ) {
                // restore the saved bytes before the slot is reused
                if ( !write_bytes( g_patches[ i ].target, g_patches[ i ].original, PATCH_SIZE ) ) return false;
                g_patches[ i ].installed = false;
                g_patches[ i ].target    = nullptr;
                return true;
            }
        }
        return false;
    }

    inline void remove_all() {
        for ( int i = 0; i < MAX_PATCHES; i++ ) {
            if ( g_patches[ i ].installed ) {
                write_bytes( g_patches[ i ].target, g_patches[ i ].original, PATCH_SIZE );
                g_patches[ i ].installed = false;
                g_patches[ i ].target    = nullptr;
            }
        }
    }

}
