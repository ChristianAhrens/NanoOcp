/* Copyright (c) 2024, Bernardo Escalona
 *
 * This file is part of NanoOcp <https://github.com/ChristianAhrens/NanoOcp>
 *
 * This library is free software; you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License version 3.0 as published
 * by the Free Software Foundation.
 *
 * This library is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more
 * details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this library; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#include <cassert>
#include <cstring>

#include "Ocp1DataTypes.h"

namespace NanoOcp1
{

static constexpr std::uint8_t uint8_8(8);
static constexpr std::uint8_t uint8_16(16);
static constexpr std::uint8_t uint8_24(24);
static constexpr std::uint8_t uint8_32(32);
static constexpr std::uint8_t uint8_40(40);
static constexpr std::uint8_t uint8_48(48);
static constexpr std::uint8_t uint8_56(56);

bool DataToBool(const ByteVector& parameterData, bool* pOk)
{
    bool ret(false);
    bool ok = parameterData.size() == 1;

    if (ok)
    {
        ret = (bool)(parameterData[0] == static_cast<std::uint8_t>(1));
    }

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromBool(bool boolValue)
{
    return ByteVector{ boolValue ? static_cast<std::uint8_t>(1) : static_cast<std::uint8_t>(0) };
}

std::int32_t DataToInt32(const ByteVector& parameterData, bool* pOk)
{
    std::int32_t ret(0);

    // HACK: Use >= and not == to easily deal with responses sometimes including min and max values.
    bool ok = (parameterData.size() >= sizeof(std::int32_t)); // 4 bytes expected.
    if (ok)
    {
        ret = (((parameterData[0] << uint8_24) & 0xff000000) +
               ((parameterData[1] << uint8_16) & 0x00ff0000) +
               ((parameterData[2] << uint8_8)  & 0x0000ff00) + parameterData[3]);
    }

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromInt32(std::int32_t intValue)
{
    ByteVector ret;
    ret.reserve(4);

    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    return ret;
}

std::uint8_t DataToUint8(const ByteVector& parameterData, bool* pOk)
{
    std::uint8_t ret(0);
    bool ok = (parameterData.size() >= sizeof(std::uint8_t));
    if (ok)
    {
        ret = parameterData[0];
    }

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromUint8(std::uint8_t value)
{
    ByteVector ret;
    ret.push_back(value);

    return ret;
}


std::uint16_t DataToUint16(const ByteVector& parameterData, bool* pOk)
{
    std::uint16_t ret(0);
    bool ok = (parameterData.size() >= sizeof(std::uint16_t));
    if (ok)
    {
        for (size_t i = 0; i < sizeof(std::uint16_t); i++)
        {
            ret = ((ret << static_cast<std::uint16_t>(8)) & 0xff00) + parameterData[i];
        }
    }

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromUint16(std::uint16_t value)
{
    ByteVector ret;
    ret.push_back(static_cast<std::uint8_t>(value >> 8));
    ret.push_back(static_cast<std::uint8_t>(value));

    return ret;
}

std::uint32_t DataToUint32(const ByteVector& parameterData, bool* pOk)
{
    std::uint32_t ret(0);

    bool ok = (parameterData.size() >= sizeof(std::uint32_t)); // 4 bytes expected.
    if (ok)
    {
        ret = (((parameterData[0] << uint8_24) & 0xff000000) +
               ((parameterData[1] << uint8_16) & 0x00ff0000) +
               ((parameterData[2] << uint8_8)  & 0x0000ff00) + parameterData[3]);
    }

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromUint32(std::uint32_t intValue)
{
    ByteVector ret;
    ret.reserve(4);

    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    return ret;
}

std::uint64_t DataToUint64(const ByteVector& parameterData, bool* pOk)
{
    std::uint64_t ret(0);

    bool ok = (parameterData.size() >= sizeof(std::uint64_t)); // 8 bytes expected.
    if (ok)
    {
        // Assemble from big-endian bytes (same pattern as DataToUint32).
        ret = ((static_cast<std::uint64_t>(parameterData[0]) << 56) & 0xff00000000000000ULL)
            | ((static_cast<std::uint64_t>(parameterData[1]) << 48) & 0x00ff000000000000ULL)
            | ((static_cast<std::uint64_t>(parameterData[2]) << 40) & 0x0000ff0000000000ULL)
            | ((static_cast<std::uint64_t>(parameterData[3]) << 32) & 0x000000ff00000000ULL)
            | ((static_cast<std::uint64_t>(parameterData[4]) << 24) & 0x00000000ff000000ULL)
            | ((static_cast<std::uint64_t>(parameterData[5]) << 16) & 0x0000000000ff0000ULL)
            | ((static_cast<std::uint64_t>(parameterData[6]) <<  8) & 0x000000000000ff00ULL)
            |  (static_cast<std::uint64_t>(parameterData[7])        & 0x00000000000000ffULL);
    }

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromUint64(std::uint64_t intValue)
{
    return ByteVector
        ({
            static_cast<std::uint8_t>(intValue >> 56),
            static_cast<std::uint8_t>(intValue >> 48),
            static_cast<std::uint8_t>(intValue >> 40),
            static_cast<std::uint8_t>(intValue >> 32),
            static_cast<std::uint8_t>(intValue >> 24),
            static_cast<std::uint8_t>(intValue >> 16),
            static_cast<std::uint8_t>(intValue >> 8),
            static_cast<std::uint8_t>(intValue),
        });
}

std::string DataToString(const ByteVector& parameterData, bool* pOk)
{
    std::string ret;

    bool ok = parameterData.size() >= 2; // At least 2 bytes for the string length
    if (ok)
        ret = std::string(parameterData.begin() + 2, parameterData.end());

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromString(const std::string& string)
{
    ByteVector ret;

    const char* pStringData = string.c_str();
    std::size_t stringLength = string.length();

    ret.reserve(stringLength + static_cast<std::size_t>(2));
    ret.push_back(static_cast<std::uint8_t>(stringLength >> static_cast<std::size_t>(8)));
    ret.push_back(static_cast<std::uint8_t>(stringLength));
    for (int i = 0; i < (int)stringLength; i++)
    {
        ret.push_back(static_cast<std::uint8_t>(pStringData[i]));
    }

    return ret;
}

std::float_t DataToFloat(const ByteVector& parameterData, bool* pOk)
{
    std::float_t ret(0);

    bool ok = (parameterData.size() >= sizeof(std::float_t)); // 4 bytes expected.
    ok = ok && (sizeof(int) == sizeof(std::float_t)); // Required for memcpy below
    if (ok)
    {
        int intValue = (((parameterData[0] << uint8_24) & 0xff000000) +
                        ((parameterData[1] << uint8_16) & 0x00ff0000) +
                        ((parameterData[2] << uint8_8)  & 0x0000ff00) + parameterData[3]);
        std::memcpy(&ret, &intValue, sizeof(ret)); // avoids strict-aliasing UB / alignment faults
    }

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromFloat(std::float_t floatValue)
{
    ByteVector ret;
    ret.reserve(4);

    assert(sizeof(std::uint32_t) == sizeof(std::float_t)); // Required for memcpy below
    std::uint32_t intValue(0);
    std::memcpy(&intValue, &floatValue, sizeof(intValue));

    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    return ret;
}

std::double_t DataToDouble(const ByteVector& parameterData, bool* pOk)
{
    std::double_t ret(0);

    bool ok = (parameterData.size() >= sizeof(std::double_t)); // 8 bytes expected.
    ok = ok && (sizeof(std::uint64_t) == sizeof(std::double_t)); // Required for memcpy below
    if (ok)
    {
        std::uint64_t intValue = (((static_cast<std::uint64_t>(parameterData[0]) << uint8_56) & 0xff00000000000000ULL) +
                                  ((static_cast<std::uint64_t>(parameterData[1]) << uint8_48) & 0x00ff000000000000ULL) +
                                  ((static_cast<std::uint64_t>(parameterData[2]) << uint8_40) & 0x0000ff0000000000ULL) +
                                  ((static_cast<std::uint64_t>(parameterData[3]) << uint8_32) & 0x000000ff00000000ULL) +
                                  ((static_cast<std::uint64_t>(parameterData[4]) << uint8_24) & 0x00000000ff000000ULL) +
                                  ((static_cast<std::uint64_t>(parameterData[5]) << uint8_16) & 0x0000000000ff0000ULL) +
                                  ((static_cast<std::uint64_t>(parameterData[6]) << uint8_8)  & 0x000000000000ff00ULL) +
                                  parameterData[7]);
        std::memcpy(&ret, &intValue, sizeof(ret)); // avoids strict-aliasing UB / alignment faults
    }

    if (pOk != nullptr)
    {
        *pOk = ok;
    }

    return ret;
}

ByteVector DataFromDouble(std::double_t doubleValue)
{
    assert(sizeof(std::uint64_t) == sizeof(std::double_t)); // Required for memcpy below
    std::uint64_t intValue(0);
    std::memcpy(&intValue, &doubleValue, sizeof(intValue));

    return ByteVector
        ({
            static_cast<std::uint8_t>(intValue >> 56),
            static_cast<std::uint8_t>(intValue >> 48),
            static_cast<std::uint8_t>(intValue >> 40),
            static_cast<std::uint8_t>(intValue >> 32),
            static_cast<std::uint8_t>(intValue >> 24),
            static_cast<std::uint8_t>(intValue >> 16),
            static_cast<std::uint8_t>(intValue >> 8),
            static_cast<std::uint8_t>(intValue),
        });
}

ByteVector DataFromPosition(std::float_t x, std::float_t y, std::float_t z)
{
    assert(sizeof(std::uint32_t) == sizeof(std::float_t)); // Required for memcpy below
    std::uint32_t xInt(0), yInt(0), zInt(0);
    std::memcpy(&xInt, &x, sizeof(xInt));
    std::memcpy(&yInt, &y, sizeof(yInt));
    std::memcpy(&zInt, &z, sizeof(zInt));

    ByteVector ret
    ({
        static_cast<std::uint8_t>(xInt >> 24),
        static_cast<std::uint8_t>(xInt >> 16),
        static_cast<std::uint8_t>(xInt >> 8),
        static_cast<std::uint8_t>(xInt),
        static_cast<std::uint8_t>(yInt >> 24),
        static_cast<std::uint8_t>(yInt >> 16),
        static_cast<std::uint8_t>(yInt >> 8),
        static_cast<std::uint8_t>(yInt),
        static_cast<std::uint8_t>(zInt >> 24),
        static_cast<std::uint8_t>(zInt >> 16),
        static_cast<std::uint8_t>(zInt >> 8),
        static_cast<std::uint8_t>(zInt),
    });

    return ret;
}

ByteVector DataFromPositionAndRotation(std::float_t x, std::float_t y, std::float_t z, std::float_t hor, std::float_t vert, std::float_t rot)
{
    return DataFromAimingAndPosition(hor, vert, rot, x, y, z);
}

ByteVector DataFromAimingAndPosition(std::float_t hor, std::float_t vert, std::float_t rot, std::float_t x, std::float_t y, std::float_t z)
{
    ByteVector ret;
    ret.reserve(6 * 4);

    assert(sizeof(std::uint32_t) == sizeof(std::float_t)); // Required for memcpy below

    std::uint32_t intValue(0);
    std::memcpy(&intValue, &hor, sizeof(intValue));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    std::memcpy(&intValue, &vert, sizeof(intValue));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    std::memcpy(&intValue, &rot, sizeof(intValue));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    std::memcpy(&intValue, &x, sizeof(intValue));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    std::memcpy(&intValue, &y, sizeof(intValue));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    std::memcpy(&intValue, &z, sizeof(intValue));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 24));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 16));
    ret.push_back(static_cast<std::uint8_t>(intValue >> 8));
    ret.push_back(static_cast<std::uint8_t>(intValue));

    return ret;
}

ByteVector DataFromOnoForSubscription(std::uint32_t ono, bool add)
{
    ByteVector ret;
    ret.reserve(add ? 25 : 16);

    ret.push_back(static_cast<std::uint8_t>(ono >> 24)); // Emitter ONo
    ret.push_back(static_cast<std::uint8_t>(ono >> 16));
    ret.push_back(static_cast<std::uint8_t>(ono >> 8));
    ret.push_back(static_cast<std::uint8_t>(ono));
    ret.push_back(static_cast<std::uint8_t>(0x00)); // EventID def level: OcaRoot
    ret.push_back(static_cast<std::uint8_t>(0x01));
    ret.push_back(static_cast<std::uint8_t>(0x00)); // EventID idx: OCA_EVENT_PROPERTY_CHANGED
    ret.push_back(static_cast<std::uint8_t>(0x01));

    ret.push_back(static_cast<std::uint8_t>(ono >> 24)); // Subscriber ONo
    ret.push_back(static_cast<std::uint8_t>(ono >> 16));
    ret.push_back(static_cast<std::uint8_t>(ono >> 8));
    ret.push_back(static_cast<std::uint8_t>(ono));
    ret.push_back(static_cast<std::uint8_t>(0x00)); // Def level of OcaEventHandler
    ret.push_back(static_cast<std::uint8_t>(0x03));
    ret.push_back(static_cast<std::uint8_t>(0x00)); // Event idx: ON_EVENT
    ret.push_back(static_cast<std::uint8_t>(0x01));

    if (!add)
        return ret;

    ret.push_back(static_cast<std::uint8_t>(0x00)); // Context size: 0
    ret.push_back(static_cast<std::uint8_t>(0x00));
    ret.push_back(static_cast<std::uint8_t>(0x01)); // Delivery mode: Reliable

    ret.push_back(static_cast<std::uint8_t>(0x00)); // Destination info length: always 4
    ret.push_back(static_cast<std::uint8_t>(0x04));
    ret.push_back(static_cast<std::uint8_t>(0x00)); // Destination info (4 empty bytes)
    ret.push_back(static_cast<std::uint8_t>(0x00));
    ret.push_back(static_cast<std::uint8_t>(0x00));
    ret.push_back(static_cast<std::uint8_t>(0x00));

    return ret;
}

std::string StatusToString(std::uint8_t status)
{
    std::string result;

    switch (status)
    {
        case 0:  result = "OK";                     break;
        case 1:  result = "ProtocolVersionError";   break;
        case 2:  result = "DeviceError";            break;
        case 3:  result = "Locked";                 break;
        case 4:  result = "BadFormat";              break;
        case 5:  result = "BadONo";                 break;
        case 6:  result = "ParameterError";         break;
        case 7:  result = "ParameterOutOfRange";    break;
        case 8:  result = "NotImplemented";         break;
        case 9:  result = "InvalidRequest";         break;
        case 10: result = "ProcessingFailed";       break;
        case 11: result = "BadMethod";              break;
        case 12: result = "PartiallySucceeded";     break;
        case 13: result = "Timeout";                break;
        case 14: result = "BufferOverflow";         break;
        case 15: result = "PermissionDenied";       break;
        default: result = std::to_string(status);   break;
    }

    return result;
}

std::string DataTypeToString(int dataType)
{
    std::string result;

    switch (dataType)
    {
    case OCP1DATATYPE_BOOLEAN:      result = "Boolean";         break;
    case OCP1DATATYPE_INT8:         result = "Int8";            break;
    case OCP1DATATYPE_INT16:        result = "Int16";           break;
    case OCP1DATATYPE_INT32:        result = "Int32";           break;
    case OCP1DATATYPE_INT64:        result = "Int64";           break;
    case OCP1DATATYPE_UINT8:        result = "UInt8";           break;
    case OCP1DATATYPE_UINT16:       result = "UInt16";          break;
    case OCP1DATATYPE_UINT32:       result = "UInt32";          break;
    case OCP1DATATYPE_UINT64:       result = "UInt64";          break;
    case OCP1DATATYPE_FLOAT32:      result = "Float32";         break;
    case OCP1DATATYPE_FLOAT64:      result = "Float64";         break;
    case OCP1DATATYPE_STRING:       result = "String";          break;
    case OCP1DATATYPE_BIT_STRING:   result = "BitString";       break;
    case OCP1DATATYPE_BLOB:         result = "Blob";            break;
    case OCP1DATATYPE_BLOB_FIXED_LEN: result = "BlobFixedLength"; break;
    case OCP1DATATYPE_DB_POSITION:  result = "Position (d&b)"; break;
    case OCP1DATATYPE_CUSTOM:       result = "Custom";          break;
    default: break;
    }

    return result;
}

std::string HandleToString(std::uint32_t handle)
{
    std::string result;

    switch (handle)
    {
        case 0: result = "InvalidSessionID"; break;
        case 1: result = "LocalSessionID";   break;
        default: result = std::to_string(handle); break;
    }

    return result;
}

std::uint32_t ReadUint32(const char* buffer)
{
    return (((static_cast<std::uint8_t>(buffer[0]) << uint8_24) & 0xff000000) +
            ((static_cast<std::uint8_t>(buffer[1]) << uint8_16) & 0x00ff0000) +
            ((static_cast<std::uint8_t>(buffer[2]) << uint8_8)  & 0x0000ff00) +
              static_cast<std::uint8_t>(buffer[3]));
}

std::uint32_t ReadUint32(const std::uint8_t* buffer)
{
    return (((buffer[0] << uint8_24) & 0xff000000) +
            ((buffer[1] << uint8_16) & 0x00ff0000) +
            ((buffer[2] << uint8_8)  & 0x0000ff00) +
              buffer[3]);
}

std::uint16_t ReadUint16(const char* buffer)
{
    return (((static_cast<std::uint8_t>(buffer[0]) << uint8_8)  & 0xff00) +
              static_cast<std::uint8_t>(buffer[1]));
}

std::uint16_t ReadUint16(const std::uint8_t* buffer)
{
    return (((buffer[0] << uint8_8)  & 0xff00) +
              buffer[1]);
}

std::uint32_t GetONo(std::uint32_t type, std::uint32_t record, std::uint32_t channel, std::uint32_t boxAndObjectNumber)
{
    return (std::uint32_t((type) & 0xF) << 28)
        | (std::uint32_t((record) & 0xFF) << 20)
        | (std::uint32_t((channel) & 0x1F) << 15)
        | (std::uint32_t(boxAndObjectNumber) & 0x7FFF);
}

std::uint32_t GetONoTy2(std::uint32_t type, std::uint32_t record, std::uint32_t channel, std::uint32_t boxNumber, std::uint32_t objectNumber)
{
    return (std::uint32_t((type) & 0xF) << 28)
        | (std::uint32_t((record) & 0xFF) << 20)
        | (std::uint32_t((channel) & 0xFF) << 12)
        | (std::uint32_t((boxNumber) & 0x1F) << 7)
        | (std::uint32_t((objectNumber) & 0x7F));
}

}
