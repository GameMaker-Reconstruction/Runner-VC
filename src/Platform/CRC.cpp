// ============================================================================
// Platform/CRC.cpp
// Uses reflected IEEE 802.3 CRC-32 polynomial 0xEDB88320.
// ============================================================================

#include <stddef.h>
#include "Platform/CRC.h"

unsigned int g_crcTable[256];
bool g_crcTableInitialised = false;

static const unsigned int kCRCPolynomial = 0xEDB88320u;

// ----------------------------------------------------------------------------
// InitFastCRC
// Populates the 256-entry CRC-32 lookup table.
// ----------------------------------------------------------------------------
void InitFastCRC()
{
    for (unsigned int i = 0; i < 256; ++i)
    {
        unsigned int crc = i;
        for (int bit = 0; bit < 8; ++bit)
        {
            if (crc & 1u)
            {
                crc = (crc >> 1) ^ kCRCPolynomial;
            }
            else
            {
                crc >>= 1;
            }
        }
        g_crcTable[i] = crc;
    }
    g_crcTableInitialised = true;
}

// ----------------------------------------------------------------------------
// CheckFastCRC
// Verifies every entry of g_crcTable against recomputed CRC-32 values.
// ----------------------------------------------------------------------------
bool CheckFastCRC()
{
    for (unsigned int i = 0; i < 256; ++i)
    {
        unsigned int crc = i;
        for (int bit = 0; bit < 8; ++bit)
        {
            if (crc & 1u)
            {
                crc = (crc >> 1) ^ kCRCPolynomial;
            }
            else
            {
                crc >>= 1;
            }
        }
        if (g_crcTable[i] != crc)
        {
            return false;
        }
    }
    return true;
}

// ----------------------------------------------------------------------------
// CalcCRC (null-terminated string, default seed 0xFFFFFFFF)
// ----------------------------------------------------------------------------
unsigned int CalcCRC(const char* _pBuffer)
{
    return CalcCRC(_pBuffer, 0xFFFFFFFFu);
}

// ----------------------------------------------------------------------------
// CalcCRC (fixed-size buffer, default seed 0xFFFFFFFF)
// ----------------------------------------------------------------------------
unsigned int CalcCRC(const char* _pBuffer, int _size)
{
    return CalcCRC(_pBuffer, _size, 0xFFFFFFFFu);
}

// ----------------------------------------------------------------------------
// CalcCRC (null-terminated string, explicit seed)
// ----------------------------------------------------------------------------
unsigned int CalcCRC(const char* _pBuffer, unsigned int _crc)
{
    if (!g_crcTableInitialised)
    {
        InitFastCRC();
    }

    const unsigned char* p = (const unsigned char*)_pBuffer;
    unsigned char ch = *p;
    if (ch == 0)
    {
        return _crc;
    }

    ++p;
    do
    {
        _crc = g_crcTable[ch ^ (unsigned char)_crc] ^ (_crc >> 8);
        ch = *p++;
    }
    while (ch != 0);

    return _crc;
}

// ----------------------------------------------------------------------------
// CalcCRC (fixed-size buffer, explicit seed)
// ----------------------------------------------------------------------------
unsigned int CalcCRC(const char* _pBuffer, int _size, unsigned int _crc)
{
    if (!g_crcTableInitialised)
    {
        InitFastCRC();
    }

    if (_size <= 0)
    {
        return _crc;
    }

    const unsigned char* p = (const unsigned char*)_pBuffer;
    do
    {
        _crc = g_crcTable[(*p++) ^ (unsigned char)_crc] ^ (_crc >> 8);
        --_size;
    }
    while (_size != 0);

    return _crc;
}

// ----------------------------------------------------------------------------
// CalcCRC_string (null-safe null-terminated string, seed 0xFFFFFFFF)
// ----------------------------------------------------------------------------
unsigned int CalcCRC_string(const char* _pString)
{
    if (!g_crcTableInitialised)
    {
        InitFastCRC();
    }

    unsigned int crc = 0xFFFFFFFFu;
    if (_pString != NULL)
    {
        const unsigned char* p = (const unsigned char*)_pString;
        unsigned char ch = *p;
        if (ch != 0)
        {
            ++p;
            do
            {
                crc = g_crcTable[ch ^ (unsigned char)crc] ^ (crc >> 8);
                ch = *p++;
            }
            while (ch != 0);
        }
    }
    return crc;
}
