/* The fiber looked up at each op, for C emitted by a boot compiler older than
 * the frame's fiber cache. tools/kaic-boot.sh defines
 * KAI_BOOT_COMPAT_DISPATCH_FIBER for a C file that calls it; nothing in this
 * tree does. Dead once every supported boot emits kaix_frame_fiber. */
static inline KaiFiber *kaix_dispatch_fiber(void) { return kai_current_fiber(); }
