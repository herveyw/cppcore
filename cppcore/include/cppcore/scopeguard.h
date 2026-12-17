/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Hervey Wilson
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
