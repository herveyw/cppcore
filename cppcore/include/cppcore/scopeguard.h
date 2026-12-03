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

#include <utility>

namespace cppcore
{
/**
 * @brief Runs a function when it goes out of scope, whether the scope is left normally or by an
 * exception. Use it to release resources that have no RAII owner of their own.
 *
 * @code
 * X509_SIG* sig = X509_SIG_new();
 * cppcore::scope_guard free_sig( [&] { X509_SIG_free( sig ); } );
 * @endcode
 *
 * @tparam F The type of the function, usually a lambda; deduced from the constructor argument.
 */
template <typename F>
class scope_guard
{
  public:
    /**
     * @brief Constructs a guard that runs a function when it is destroyed.
     * @param[in] f The function to run. It takes no arguments.
     */
    explicit scope_guard( F f )
        : _f( std::move( f ) )
    {
    }

    /**
     * @brief Runs the function.
     * @note The destructor is noexcept, so the function must not throw: if it does, the program
     *       terminates.
     */
    ~scope_guard()
    {
        _f();
    }

    /**
     * @brief Not copyable: a copy would run the function a second time.
     */
    scope_guard( const scope_guard& ) = delete;

    /**
     * @brief Not copy assignable: a copy would run the function a second time.
     */
    scope_guard& operator=( const scope_guard& ) = delete;

  private:
    F _f;
};
} // namespace cppcore
