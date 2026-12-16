// Regression tests for the ARM alignment-fault fix: float/double (de)serialisation
// must not rely on pointer-cast type punning, and must be bit-exact for all values.

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

#include "Ocp1DataTypes.h"
#include "Variant.h"

using namespace NanoOcp1;

namespace
{
std::uint32_t BitsOf(float f) { std::uint32_t u; std::memcpy(&u, &f, sizeof(u)); return u; }
std::uint64_t BitsOf(double d) { std::uint64_t u; std::memcpy(&u, &d, sizeof(u)); return u; }
}

TEST(Ocp1TypePunningTest, FloatRoundTripIsBitExactForSpecialValues)
{
    const float values[] = {
        0.0f, -0.0f, 1.0f, -1.0f, 3.14159274f,
        std::numeric_limits<float>::min(),
        std::numeric_limits<float>::max(),
        std::numeric_limits<float>::lowest(),
        std::numeric_limits<float>::denorm_min(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::quiet_NaN(),
    };
    for (float v : values)
    {
        bool ok = false;
        float back = DataToFloat(DataFromFloat(v), &ok);
        EXPECT_TRUE(ok);
        EXPECT_EQ(BitsOf(back), BitsOf(v)) << "value bits 0x" << std::hex << BitsOf(v);
    }
}

TEST(Ocp1TypePunningTest, DoubleRoundTripIsBitExactForSpecialValues)
{
    const double values[] = {
        0.0, -0.0, 1.0, -1.0, 2.718281828459045,
        std::numeric_limits<double>::min(),
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::lowest(),
        std::numeric_limits<double>::denorm_min(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::quiet_NaN(),
    };
    for (double v : values)
    {
        bool ok = false;
        double back = DataToDouble(DataFromDouble(v), &ok);
        EXPECT_TRUE(ok);
        EXPECT_EQ(BitsOf(back), BitsOf(v)) << "value bits 0x" << std::hex << BitsOf(v);
    }
}

TEST(Ocp1TypePunningTest, FloatWireFormatIsBigEndianIeee754)
{
    EXPECT_EQ(DataFromFloat(-2.0f), (ByteVector{ 0xC0, 0x00, 0x00, 0x00 }));
    // High bit set in first byte (sign) must survive decoding.
    bool ok = false;
    EXPECT_EQ(DataToFloat(ByteVector{ 0xC0, 0x00, 0x00, 0x00 }, &ok), -2.0f);
    EXPECT_TRUE(ok);
    // -0.0f has only the top bit set.
    EXPECT_EQ(DataFromFloat(-0.0f), (ByteVector{ 0x80, 0x00, 0x00, 0x00 }));
}

TEST(Ocp1TypePunningTest, DoubleWireFormatIsBigEndianIeee754)
{
    EXPECT_EQ(DataFromDouble(-2.0), (ByteVector{ 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }));
    bool ok = false;
    EXPECT_EQ(DataToDouble(ByteVector{ 0xC0, 0, 0, 0, 0, 0, 0, 0 }, &ok), -2.0);
    EXPECT_TRUE(ok);
}

// The actual ARM fault scenario: payloads that start at an odd / unaligned address.
// Decoding from a vector slice at every offset must give identical results.
TEST(Ocp1TypePunningTest, DecodingFromUnalignedBufferOffsetsWorks)
{
    const float f = 123.456f;
    const double d = -9876.54321;
    const ByteVector fb = DataFromFloat(f);
    const ByteVector db = DataFromDouble(d);

    for (std::size_t offset = 0; offset < 8; ++offset)
    {
        ByteVector fbuf(offset, 0xAA);
        fbuf.insert(fbuf.end(), fb.begin(), fb.end());
        ByteVector fslice(fbuf.begin() + static_cast<std::ptrdiff_t>(offset), fbuf.end());

        ByteVector dbuf(offset, 0x55);
        dbuf.insert(dbuf.end(), db.begin(), db.end());
        ByteVector dslice(dbuf.begin() + static_cast<std::ptrdiff_t>(offset), dbuf.end());

        bool ok = false;
        EXPECT_EQ(BitsOf(DataToFloat(fslice, &ok)), BitsOf(f)) << "offset " << offset;
        EXPECT_TRUE(ok);
        EXPECT_EQ(BitsOf(DataToDouble(dslice, &ok)), BitsOf(d)) << "offset " << offset;
        EXPECT_TRUE(ok);
    }
}

TEST(Ocp1TypePunningTest, PositionEncodingMatchesIndividualFloats)
{
    const float x = -1.5f, y = 2.25f, z = 1e-30f;
    ByteVector expected;
    for (float v : { x, y, z })
    {
        ByteVector b = DataFromFloat(v);
        expected.insert(expected.end(), b.begin(), b.end());
    }
    EXPECT_EQ(DataFromPosition(x, y, z), expected);
}

TEST(Ocp1TypePunningTest, AimingAndPositionEncodingMatchesIndividualFloats)
{
    const float vals[6] = { -180.0f, 90.0f, 0.5f, -1.5f, 2.25f, 1e-30f };
    ByteVector expected;
    for (float v : vals)
    {
        ByteVector b = DataFromFloat(v);
        expected.insert(expected.end(), b.begin(), b.end());
    }
    EXPECT_EQ(DataFromAimingAndPosition(vals[0], vals[1], vals[2], vals[3], vals[4], vals[5]), expected);
}

TEST(Ocp1TypePunningTest, VariantPositionConstructorMatchesDataFromPosition)
{
    const float x = -1.5f, y = 2.25f, z = 1e-30f;
    Variant v(x, y, z);
    EXPECT_EQ(v.ToParamData(), DataFromPosition(x, y, z));

    bool ok = false;
    auto pos = v.ToPosition(&ok);
    EXPECT_TRUE(ok);
    EXPECT_EQ(BitsOf(pos[0]), BitsOf(x));
    EXPECT_EQ(BitsOf(pos[1]), BitsOf(y));
    EXPECT_EQ(BitsOf(pos[2]), BitsOf(z));
}
