/*
 * Copyright (c) 2026, Hervey Wilson
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include <type_traits>
#include <utility>

namespace cppcore
{

/**
 * @brief Whether T has a dispose() member that releases what it owns.
 *
 * Types copied as bytes (for example through a message queue or a driver)
 * can't have a destructor, so a type that owns a resource (for example a
 * malloc'd payload) releases it in an explicit `void dispose()`, called
 * exactly once: after the value is consumed, or when it is discarded
 * unconsumed. Code that moves such values around calls
 * dispose_if_disposable() so it works for both kinds of type.
 *
 * Works in C++17 (detection idiom); use with `if constexpr`.
 *
 * @tparam T The type to check.
 */
template <typename T, typename = void>
struct is_disposable : std::false_type
{
};

/**
 * @brief Specialization for types where `t.dispose()` is well formed.
 * @tparam T The type to check.
 */
template <typename T>
struct is_disposable<T, std::void_t<decltype( std::declval<T&>().dispose() )>> : std::true_type
{
};

/**
 * @brief true if T has a dispose() member (see is_disposable).
 * @tparam T The type to check.
 */
template <typename T>
inline constexpr bool is_disposable_v = is_disposable<T>::value;

#if defined( __cpp_concepts ) && __cpp_concepts >= 201907L
/**
 * @brief Concept form of is_disposable, for C++20 and later: `t.dispose()`
 * must be valid for a T.
 */
template <typename T>
concept Disposable = is_disposable_v<T>;
#endif

/**
 * @brief Call t.dispose() if T has one; otherwise do nothing.
 * @tparam T The type of the object.
 * @param[in,out] t The object whose resources to release.
 * @note Call it exactly once per value: dispose() is not required to be safe to call twice.
 */
template <typename T>
void dispose_if_disposable( T& t )
{
    if constexpr ( is_disposable_v<T> )
        t.dispose();
}

} // namespace cppcore
