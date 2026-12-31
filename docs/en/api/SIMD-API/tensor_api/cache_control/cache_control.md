# Cache Control

<!-- md-trans-meta sourceCommit=4165cf8b76d4df11b4ec3380d904c2320e8a22de translatedAt=2026-12-09T01:09:40.970Z pushedAt=2026-12-28T11:35:00.965Z nl=2 -->

The Tensor API provides data cache control capabilities:

- [datacache_clean_and_invalid](datacache_clean_and_invalid.md): Cleans and invalidates cache lines in the Data Cache by target domain.
- [datacache_clean](datacache_clean.md): Marks the entire Data Cache as invalid without writing back dirty data.
- [datacache_preload](datacache_preload.md): Prefetches one cache line of data from Global Memory to the DCache.
- [datacache_clean_and_invalid_line](datacache_clean_and_invalid_line.md): Cleans and invalidates the Data Cache line at the Global Memory or Unified Buffer address.
- [enable_scalar_ub_dcache](enable_scalar_ub_dcache.md): Configures scalar unit access to the Unified Buffer to go through the DCache.
- [disable_scalar_ub_dcache](disable_scalar_ub_dcache.md): Configures scalar unit access to the Unified Buffer to directly access the UB.
- [icache_preload](icache_preload.md): Prefetches instructions from Global Memory to the ICache.
- [get_icache_preload_status](get_icache_preload_status.md): Obtains the ICache prefetch status.
- [set_scalar_cache_mode](set_scalar_cache_mode.md): Configures the L2 Cache management policy for the scalar load/store path.
- [get_scalar_load_cache_mode](get_scalar_load_cache_mode.md): Reads the L2 Cache management policy for the scalar load path.
- [get_scalar_store_cache_mode](get_scalar_store_cache_mode.md): Reads the L2 Cache management policy for the scalar store path.
