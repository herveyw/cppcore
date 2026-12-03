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

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace cppcore
{
/**
 * @brief Converts bytes to a hexadecimal string, two digits per byte, with no separators,
 *        prefix or line breaks.
 * @param[in] data The bytes to convert.
 * @return The hexadecimal string in lower case, for example `{ 0x0a, 0xff }` gives `"0aff"`;
 *         empty if data is empty.
 * @note Each digit is computed with arithmetic, with no branch or table lookup that depends on
 *       the byte's value, so the run time and memory accesses depend only on the size of data.
 *       That makes it safe to use on keys and other secrets, for example when logging them in a
 *       debug build.
 */
inline std::string to_hex_string( const std::vector<uint8_t>& data )
{
    // Converts a nibble (0 to 15) to its digit: '0' + n, plus the gap from '9' + 1 to 'a' when
    // n > 9. (9 - n) >> 8 is all ones exactly when n > 9, which selects the gap without a branch.
    auto digit = []( int n ) -> char
    {
        return static_cast<char>( '0' + n + ( ( ( 9 - n ) >> 8 ) & ( 'a' - '9' - 1 ) ) );
    };

    std::string result( data.size() * 2, '\0' );

    for ( size_t i = 0; i < data.size(); i++ )
    {
        result[i * 2]     = digit( data[i] >> 4 );
        result[i * 2 + 1] = digit( data[i] & 0x0f );
    }

    return result;
}

/**
 * @brief Constant time comparison of two arrays of T
 *
 * @tparam T The element type of the arrays. It must be an integral type other than bool, and may
 *           be wider than size_t (for example uint64_t on a 32-bit target).
 * @param[in] self Pointer to first array
 * @param[in] self_size Size of first array
 * @param[in] other Pointer to second array
 * @param[in] other_size Size of second array
 * @param[in] count Count of elements to compare, zero means all
 * @return size_t The difference value, zero means equal
 * @note With count zero, the arrays are equal only if they have the same size and contents. With count
 *       non-zero, they are equal only if both hold at least count elements and the first count match.
 *       Run time depends on the sizes, which are treated as public, but not on the contents.
 */
template <typename T>
size_t sequence_equal( const T* self, size_t self_size, const T* other, size_t other_size, size_t count = 0 )
{
    static_assert( std::is_integral<T>::value && !std::is_same<T, bool>::value,
                   "T must be an integral type other than bool" );

    // Element differences are gathered at the full width of T, so none are lost when T is wider
    // than size_t
    using U = std::make_unsigned_t<T>;

    size_t difference = 0;
    U      contents   = 0;
    size_t length     = ( self_size < other_size ) ? self_size : other_size;

    if ( count == 0 )
    {
        // Compare everything: differing sizes are a mismatch
        difference = self_size ^ other_size;
    }
    else
    {
        // Compare a prefix: either array being shorter than the prefix is a mismatch
        difference = ( self_size < count || other_size < count ) ? 1 : 0;
        length     = ( length < count ) ? length : count;
    }

    for ( size_t i = 0; i < length; i++ )
    {
        contents |= static_cast<U>( self[i] ^ other[i] );
    }

    // Fold the high bits down into the low size_t's worth before narrowing. Shifts and ors keep
    // this free of branches; it only exists when T is wider than size_t.
    if constexpr ( sizeof( U ) > sizeof( size_t ) )
    {
        for ( size_t shift = sizeof( size_t ) * 8; shift < sizeof( U ) * 8; shift += sizeof( size_t ) * 8 )
        {
            contents |= contents >> shift;
        }
    }

    difference |= static_cast<size_t>( contents );

    return difference;
}

/**
 * @brief Constant time comparison of two vectors of T
 *
 * @tparam T The element type of the vectors. It must be an integral type.
 * @param[in] self The first vector
 * @param[in] other The second vector
 * @param[in] count Count of elements to compare, zero means all
 * @return size_t The difference value, zero means equal
 * @note See the pointer overload for how count and differing sizes are handled.
 */
template <typename T>
inline size_t sequence_equal( const std::vector<T>& self, const std::vector<T>& other, size_t count = 0 )
{
    return sequence_equal<T>( self.data(), self.size(), other.data(), other.size(), count );
}

/**
 * @brief Takes count entries from a vector starting at the specified position.
 *
 * @tparam T The type of the vector
 * @param[in] self The vector
 * @param[in] start The start position
 * @param[in] count The count of elements
 * @return std::vector<T> A copy of elements [start, start + count).
 * @note Throws std::invalid_argument if the range does not lie within self. When C++ exceptions
 *       are disabled (as they are by default in ESP-IDF), it calls std::abort() instead.
 */
template <typename T>
std::vector<T> take( const std::vector<T>& self, size_t start, size_t count )
{
    // Written as count > size - start so that start + count cannot overflow
    if ( start > self.size() || count > self.size() - start )
    {
#if defined( __cpp_exceptions )
        throw std::invalid_argument( "take: range exceeds vector size" );
#else
        std::abort();
#endif
    }

    return std::vector<T>( self.cbegin() + start, self.cbegin() + start + count );
}

/**
 * @brief Takes the first count entries from a vector.
 *
 * @tparam T The type of the vector
 * @param[in] self The vector
 * @param[in] count The count of elements
 * @return std::vector<T> A copy of elements [0, count).
 * @note Throws std::invalid_argument if self has fewer than count elements.
 */
template <typename T>
std::vector<T> take( const std::vector<T>& self, size_t count )
{
    return take( self, 0, count );
}

/**
 * @brief Converts a std::string into a vector of its bytes.
 *
 * @param[in] other The string to convert.
 * @return std::vector<uint8_t> The string's characters as bytes, without a terminating null.
 */
inline std::vector<uint8_t> to_vector( const std::string& other )
{
    return std::vector<uint8_t>( other.cbegin(), other.cend() );
}

/**
 * @brief Overwrites memory with zeros in a way the compiler can't optimise away, for clearing
 *        keys and other secrets. Named after the Windows function it stands in for.
 *
 * @param[out] ptr The memory to clear.
 * @param[in] cnt The number of bytes to clear.
 * @note A plain memset of memory that is about to be freed can be removed as a dead store; the
 *       empty asm statement that uses ptr and clobbers memory prevents that. GCC and clang only.
 */
static inline void SecureZeroMemory( void* ptr, size_t cnt )
{
    memset( ptr, 0, cnt );
    __asm__ __volatile__( ""
                          :
                          : "r"( ptr )
                          : "memory" );
}

/**
 * @brief Overwrites the contents of a vector with zeros in a way the compiler can't optimise
 *        away (see the pointer overload).
 *
 * @tparam T The element type of the vector. It should be trivially copyable, since its bytes
 *           are overwritten directly.
 * @param[in,out] self The vector to clear. Its size and capacity are unchanged.
 * @note Only the elements in [0, size()) are cleared, not any spare capacity.
 */
template <typename T>
void SecureZeroMemory( std::vector<T>& self )
{
    if ( !self.empty() )
        SecureZeroMemory( (void*)self.data(), (size_t)( self.size() * sizeof( T ) ) );
}
} // namespace cppcore