# Pass -C cmake/P14B9FixedPacing.cmake to an existing Vita Release configuration.
# Override stale experiment switches without changing content or scene selection.
foreach(flag IN ITEMS NATIVE_CLEAR_OVERLAP TEXT_BANK_EXCHANGE VDP2_DIRTY_AUDIT
        VDP2_INCREMENTAL_COMPARE VDP2_INCREMENTAL_SNAPSHOT_COPY)
    set(LAGI_${flag} ON CACHE BOOL "P1.4B.9 fixed pacing" FORCE)
endforeach()
foreach(flag IN ITEMS NATIVE_CLEAR_TRIAL TEXT_BANK_TRIAL GPU_PASS_TIMING
        NATIVE_GPU_LIGHTING_AUDIT NATIVE_TEMPORAL_POINT VDP2_INCREMENTAL_VERIFY
        VDP2_STAGING_TRACE BATTLE_VFX_TRACE FIELD_CACHE_TRACE FIELD_REBUILD_TRACE NATIVE_DEFER_BASE_STREAMS)
    set(LAGI_${flag} OFF CACHE BOOL "P1.4B.9 fixed pacing" FORCE)
endforeach()
