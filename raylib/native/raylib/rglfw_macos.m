// Objective-C translation unit wrapper for Raylib's bundled rglfw.c on macOS.
// Blood's package.blood c_flags allowlist forbids `-x objective-c`, so macOS
// builds compile rglfw via this `.m` unit (non-ARC, matching GLFW's Cocoa backend).
#include "rglfw.c"
