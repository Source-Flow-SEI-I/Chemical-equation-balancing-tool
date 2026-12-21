package com.chembalancer

/**
 * Bridges to the C++ balancing core compiled into `libchembalancer_jni.so`
 * by the Android NDK (see src/main/jni/CMakeLists.txt).
 *
 * [nativeBalance] returns the balanced equation on success and throws a
 * [RuntimeException] (message = human-readable error) when the equation
 * cannot be parsed or balanced.
 */
object Balancer {
    init {
        System.loadLibrary("chembalancer_jni")
    }

    @JvmStatic
    external fun nativeBalance(equation: String): String
}
