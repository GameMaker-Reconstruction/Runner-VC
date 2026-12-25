#ifndef __CRC_H__
#define __CRC_H__

// ============================================================================
// Fast table-driven IEEE 802.3 CRC-32 helpers (Platform/CRC.cpp)
// Polynomial: 0xEDB88320 (reflected). Note that CalcCRC* functions seed with
// 0xFFFFFFFF by default and do NOT apply a final bitwise complement.
// ============================================================================

extern unsigned int g_crcTable[256];
extern bool g_crcTableInitialised;

void InitFastCRC();
bool CheckFastCRC();

unsigned int CalcCRC(const char* _pBuffer);
unsigned int CalcCRC(const char* _pBuffer, int _size);
unsigned int CalcCRC(const char* _pBuffer, unsigned int _crc);
unsigned int CalcCRC(const char* _pBuffer, int _size, unsigned int _crc);
unsigned int CalcCRC_string(const char* _pString);

#endif // __CRC_H__
