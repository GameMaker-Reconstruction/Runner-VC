#ifndef __NETWORKSTORAGE_H__
#define __NETWORKSTORAGE_H__

// ============================================================================
// Files/Networking/NetworkStorage.h
// Network protocol enums, packet structures, socket types, and debugger tag
// definitions shared across the Networking, Run, and Debug subsystems.
// ============================================================================

#include <stddef.h>
#include "Platform/common.h"

// ============================================================================
// Wire protocol signature constants
// ============================================================================

static const unsigned int GMS_LOGIN_SIG1          = 0xCAFEBABEu;
static const unsigned int GMS_LOGIN_SIG2          = 0xDEADB00Bu;
static const unsigned int GMS_LOGIN_RESPONSE_SIG1 = 0xDEAFBEADu;
static const unsigned int GMS_LOGIN_RESPONSE_SIG2 = 0xF00DBEEBu;
static const unsigned int GMS_DEBUG_PACKET_SIG    = 0xBE11C0DEu;
static const unsigned int GMS_GML_PACKET_SIG      = 0xDEADC0DEu;

// ============================================================================
// Debugger command IDs (Files/Networking/NetworkStorage.h:25)
// ============================================================================

enum eNetworkCommand
{
    eNone                = 0,
    ePing                = 1,
    eGetGameData         = 2,
    eStopTarget          = 3,
    eStartTarget         = 4,
    eSingleStep          = 5,
    eSingleStepLine      = 6,
    eGetInstanceData     = 7,
    eGetJSInstanceData   = 8,
    eStartBreakpoint     = 9,
    eGetWatches          = 10,
    eGetUpdate           = 11,
    eGetArrays           = 12,
    eGetStructures       = 13,
    eRestartTarget       = 14,
    eGetSelectedInstance = 15,
    eGetBuffers          = 16,
    ePokeStructure       = 17,
    eGetTextures         = 18,
    eBatchCommand        = 19,
    eQuitDebugger        = 20,
    eGetYYDebug          = 21,
    eNetworkCommandSizer = 2147483647,
};

// ============================================================================
// Transport socket types (Files/Networking/NetworkStorage.h:57)
// ============================================================================

enum eSocketType
{
    eSocketType_tcp       = 0,
    eSocketType_udp       = 1,
    eSocketType_Bluetooth = 2,
    eSocketType_tcp_psn   = 3,
    eSocketType_udp_psn   = 4,
};

// ============================================================================
// Profiler / debugger timeline tag categories (Files/Networking/NetworkStorage.h:69)
// ============================================================================

enum eTagNameType
{
    eTagUserEvent     = 1,
    eTagGameEvent     = 2,
    eTagGraphicsEvent = 4,
};

// ============================================================================
// Debugger event tag record (Files/Networking/NetworkStorage.h:80, sizeof == 8)
// ============================================================================

struct DebugTag
{
    eTagNameType Type;
    char*        TagName;
};

// ============================================================================
// Handshake login packet (Files/Networking/NetworkStorage.h:91, sizeof == 16)
// ============================================================================

struct SNetworkLogin
{
    unsigned int SIG1;
    unsigned int SIG2;
    int          Size;
    unsigned int GameID;
};

// ============================================================================
// Handshake login response packet (Files/Networking/NetworkStorage.h:108, sizeof == 12)
// ============================================================================

struct SLogin_Response
{
    unsigned int SIG1;
    unsigned int SIG2;
    int          Size;
};

// ============================================================================
// Common framed packet header (Files/Networking/NetworkStorage.h:123, sizeof == 8)
// ============================================================================

typedef struct SNetwork_PacketHeader
{
    unsigned int SIG;
    int          Size;
} SNetwork_PacketHeader;

// ============================================================================
// Debugger command packet (Files/Networking/NetworkStorage.h:134, sizeof == 44)
// ============================================================================

struct SNetwork_Packet : public SNetwork_PacketHeader
{
    int             PacketSize;
    eNetworkCommand Command;
    int             arg1;
    int             arg2;
    int             arg3;
    int             arg4;
    int             arg5;
    int             arg6;
    int             arg7;
};

// ============================================================================
// GML framed data packet header (Files/Networking/NetworkStorage.h:156, sizeof == 12)
// ============================================================================

struct SGMLNetwork_Packet : public SNetwork_PacketHeader
{
    int PayloadSize;
};

#endif // __NETWORKSTORAGE_H__
