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

#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include <cppcore/vector.h>

using cppcore::sequence_equal;
using cppcore::take;

using bytes = std::vector<uint8_t>;

//
// sequence_equal, comparing everything (count == 0)
//

TEST( SequenceEqual, SameContentsAreEqual )
{
    EXPECT_EQ( sequence_equal( bytes{ 1, 2, 3 }, bytes{ 1, 2, 3 } ), 0u );
}

TEST( SequenceEqual, EmptyVectorsAreEqual )
{
    EXPECT_EQ( sequence_equal( bytes{}, bytes{} ), 0u );
}

TEST( SequenceEqual, SameSizeDifferentContentsDiffer )
{
    // Regression: count == 0 used to compare no elements, so these were reported equal
    EXPECT_NE( sequence_equal( bytes{ 1, 2, 3 }, bytes{ 9, 9, 9 } ), 0u );
}

TEST( SequenceEqual, DifferenceInLastElementIsFound )
{
    EXPECT_NE( sequence_equal( bytes{ 1, 2, 3 }, bytes{ 1, 2, 4 } ), 0u );
}

TEST( SequenceEqual, DifferentSizesDiffer )
{
    EXPECT_NE( sequence_equal( bytes{ 1, 2, 3 }, bytes{ 1, 2, 3, 4 } ), 0u );
    EXPECT_NE( sequence_equal( bytes{ 1, 2, 3, 4 }, bytes{ 1, 2, 3 } ), 0u );
    EXPECT_NE( sequence_equal( bytes{}, bytes{ 1 } ), 0u );
}

TEST( SequenceEqual, SignedElementsDiffer )
{
    EXPECT_NE( sequence_equal( std::vector<int8_t>{ -1 }, std::vector<int8_t>{ 1 } ), 0u );
    EXPECT_EQ( sequence_equal( std::vector<int8_t>{ -1 }, std::vector<int8_t>{ -1 } ), 0u );
}

TEST( SequenceEqual, WideElementsDiffer )
{
    // A difference only in the high bits must not be lost when folded into the result
    std::vector<uint64_t> a{ 0x8000000000000000ull };
    std::vector<uint64_t> b{ 0 };
    EXPECT_NE( sequence_equal( a, b ), 0u );
}

TEST( SequenceEqual, SixtyFourBitHalvesDiffer )
{
    // On a 32-bit target, where size_t is 32 bits, each half of a 64-bit element must count
    const uint64_t low  = 0x0000000000000001ull;
    const uint64_t high = 0x0000000100000000ull;

    EXPECT_NE( sequence_equal( std::vector<uint64_t>{ low }, std::vector<uint64_t>{ 0 } ), 0u );
    EXPECT_NE( sequence_equal( std::vector<uint64_t>{ high }, std::vector<uint64_t>{ 0 } ), 0u );
    EXPECT_NE( sequence_equal( std::vector<int64_t>{ INT64_MIN }, std::vector<int64_t>{ 0 } ), 0u );
    EXPECT_EQ( sequence_equal( std::vector<uint64_t>{ high | low }, std::vector<uint64_t>{ high | low } ), 0u );
}

#if defined( __SIZEOF_INT128__ )
TEST( SequenceEqual, ElementsWiderThanSizeTDiffer )
{
    // Regression: element differences used to be narrowed to size_t, so on a 64-bit host a
    // difference only in the top 64 bits of a 128-bit element was lost. This is the same bug
    // that made 64-bit elements compare equal on 32-bit targets such as ESP32.
    static_assert( sizeof( unsigned __int128 ) > sizeof( size_t ) );

    const unsigned __int128 top    = static_cast<unsigned __int128>( 1 ) << 127;
    const unsigned __int128 upper  = static_cast<unsigned __int128>( 1 ) << 64;
    const unsigned __int128 bottom = 1;

    for ( unsigned __int128 bit : { top, upper, bottom } )
    {
        EXPECT_NE( sequence_equal( std::vector<unsigned __int128>{ bit }, std::vector<unsigned __int128>{ 0 } ), 0u );
        EXPECT_NE( sequence_equal( std::vector<unsigned __int128>{ 0, bit }, std::vector<unsigned __int128>{ 0, 0 } ), 0u );
        EXPECT_EQ( sequence_equal( std::vector<unsigned __int128>{ bit }, std::vector<unsigned __int128>{ bit } ), 0u );
    }

    // Signed elements go through the same unsigned accumulator
    EXPECT_NE( sequence_equal( std::vector<__int128>{ -1 }, std::vector<__int128>{ 1 } ), 0u );
    EXPECT_NE( sequence_equal( std::vector<__int128>{ static_cast<__int128>( upper ) }, std::vector<__int128>{ 0 } ), 0u );
}
#endif

TEST( SequenceEqual, PointerOverloadMatchesVectorOverload )
{
    const uint8_t a[] = { 1, 2, 3 };
    const uint8_t b[] = { 1, 2, 3 };
    const uint8_t c[] = { 1, 2, 4 };
    EXPECT_EQ( sequence_equal( a, 3, b, 3 ), 0u );
    EXPECT_NE( sequence_equal( a, 3, c, 3 ), 0u );
    EXPECT_EQ( sequence_equal<uint8_t>( nullptr, 0, nullptr, 0 ), 0u );
}

//
// sequence_equal, comparing a prefix (count > 0)
//

TEST( SequenceEqualPrefix, MatchingPrefixIsEqual )
{
    EXPECT_EQ( sequence_equal( bytes{ 1, 2, 3 }, bytes{ 1, 2, 3, 4 }, 3 ), 0u );
    EXPECT_EQ( sequence_equal( bytes{ 1, 2, 9 }, bytes{ 1, 2, 8 }, 2 ), 0u );
}

TEST( SequenceEqualPrefix, DifferentPrefixDiffers )
{
    EXPECT_NE( sequence_equal( bytes{ 1, 2, 3 }, bytes{ 9, 9, 9 }, 3 ), 0u );
    EXPECT_NE( sequence_equal( bytes{ 1, 2, 3 }, bytes{ 1, 9, 3 }, 2 ), 0u );
}

TEST( SequenceEqualPrefix, ShorterThanCountDiffers )
{
    // Regression: an array shorter than count used to be reported equal
    EXPECT_NE( sequence_equal( bytes{}, bytes{ 1, 2, 3 }, 3 ), 0u );
    EXPECT_NE( sequence_equal( bytes{ 1, 2, 3 }, bytes{}, 3 ), 0u );
    EXPECT_NE( sequence_equal( bytes{ 1, 2, 3 }, bytes{ 1, 2, 3, 4 }, 4 ), 0u );
    EXPECT_NE( sequence_equal( bytes{ 1, 2 }, bytes{ 1, 2 }, 3 ), 0u );
}

//
// take
//

TEST( Take, ReturnsRequestedRange )
{
    bytes v{ 1, 2, 3, 4 };
    EXPECT_EQ( take( v, 1, 2 ), ( bytes{ 2, 3 } ) );
    EXPECT_EQ( take( v, 0, 4 ), v );
    EXPECT_EQ( take( v, 3, 1 ), ( bytes{ 4 } ) );
}

TEST( Take, FromStartOverload )
{
    bytes v{ 1, 2, 3, 4 };
    EXPECT_EQ( take( v, 2 ), ( bytes{ 1, 2 } ) );
    EXPECT_TRUE( take( v, 0 ).empty() );
}

TEST( Take, EmptyRangeAtEndIsAllowed )
{
    bytes v{ 1, 2, 3, 4 };
    EXPECT_TRUE( take( v, 4, 0 ).empty() );
    EXPECT_TRUE( take( bytes{}, 0, 0 ).empty() );
}

TEST( Take, RangePastEndThrows )
{
    // Regression: start was not checked, so this read past the end of the vector
    bytes v{ 1, 2, 3, 4 };
    EXPECT_THROW( take( v, 3, 2 ), std::invalid_argument );
    EXPECT_THROW( take( v, 0, 5 ), std::invalid_argument );
    EXPECT_THROW( take( v, 5 ), std::invalid_argument );
}

TEST( Take, StartPastEndThrows )
{
    bytes v{ 1, 2, 3, 4 };
    EXPECT_THROW( take( v, 5, 0 ), std::invalid_argument );
    EXPECT_THROW( take( bytes{}, 1, 0 ), std::invalid_argument );
}

TEST( Take, HugeCountDoesNotOverflow )
{
    // start + count would wrap around to a small value
    bytes v{ 1, 2, 3, 4 };
    EXPECT_THROW( take( v, 1, std::numeric_limits<size_t>::max() ), std::invalid_argument );
    EXPECT_THROW( take( v, std::numeric_limits<size_t>::max(), 2 ), std::invalid_argument );
}

//
// to_vector and SecureZeroMemory
//

TEST( ToHexString, EmptyIsEmpty )
{
    EXPECT_EQ( cppcore::to_hex_string( bytes{} ), "" );
}

TEST( ToHexString, TwoLowerCaseDigitsPerByte )
{
    EXPECT_EQ( cppcore::to_hex_string( bytes{ 0x0a, 0xff } ), "0aff" );
    EXPECT_EQ( cppcore::to_hex_string( bytes{ 0x00, 0x01, 0x10, 0x9f, 0xa0, 0xde, 0xad } ), "0001109fa0dead" );
}

TEST( ToHexString, EveryByteValueMatchesPrintf )
{
    // Checks every digit, including both sides of the 9/a boundary the arithmetic handles
    bytes       all;
    std::string expected;

    for ( int value = 0; value < 256; value++ )
    {
        char digits[3];
        std::snprintf( digits, sizeof( digits ), "%02x", value );

        EXPECT_EQ( cppcore::to_hex_string( bytes{ static_cast<uint8_t>( value ) } ), digits ) << "byte " << value;

        all.push_back( static_cast<uint8_t>( value ) );
        expected += digits;
    }

    EXPECT_EQ( cppcore::to_hex_string( all ), expected );
}

TEST( ToVector, CopiesStringBytes )
{
    EXPECT_EQ( cppcore::to_vector( "abc" ), ( bytes{ 'a', 'b', 'c' } ) );
    EXPECT_TRUE( cppcore::to_vector( "" ).empty() );
}

TEST( SecureZeroMemory, ZeroesVectorContents )
{
    std::vector<uint32_t> v{ 0xdeadbeef, 0xffffffff };
    cppcore::SecureZeroMemory( v );
    EXPECT_EQ( v, ( std::vector<uint32_t>{ 0, 0 } ) );
}

TEST( SecureZeroMemory, EmptyVectorIsANoOp )
{
    bytes v;
    cppcore::SecureZeroMemory( v );
    EXPECT_TRUE( v.empty() );
}
