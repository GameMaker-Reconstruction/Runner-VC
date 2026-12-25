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

YY_LAYOUT_ASSERT(sizeof(eNetworkCommand) == 4, "eNetworkCommand size mismatch");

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

YY_LAYOUT_ASSERT(sizeof(eSocketType) == 4, "eSocketType size mismatch");

// ============================================================================
// Profiler / debugger timeline tag categories (Files/Networking/NetworkStorage.h:69)
// ============================================================================

enum eTagNameType
{
    eTagUserEvent     = 1,
    eTagGameEvent     = 2,
    eTagGraphicsEvent = 4,
};

YY_LAYOUT_ASSERT(sizeof(eTagNameType) == 4, "eTagNameType size mismatch");

// ============================================================================
// Debugger event tag record (Files/Networking/NetworkStorage.h:80, sizeof == 8)
// ============================================================================

struct DebugTag
{
    /* +0x0000 */ eTagNameType Type;
    /* +0x0004 */ char*        TagName;
};

YY_LAYOUT_ASSERT(sizeof(DebugTag) == 8,                 "DebugTag size mismatch");
YY_LAYOUT_ASSERT(offsetof(DebugTag, Type)    == 0x0000, "DebugTag::Type offset mismatch");
YY_LAYOUT_ASSERT(offsetof(DebugTag, TagName) == 0x0004, "DebugTag::TagName offset mismatch");

// ============================================================================
// Handshake login packet (Files/Networking/NetworkStorage.h:91, sizeof == 16)
// ============================================================================

struct SNetworkLogin
{
    /* +0x0000 */ unsigned int SIG1;
    /* +0x0004 */ unsigned int SIG2;
    /* +0x0008 */ int          Size;
    /* +0x000c */ unsigned int GameID;
};

YY_LAYOUT_ASSERT(sizeof(SNetworkLogin) == 16,               "SNetworkLogin size mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetworkLogin, SIG1)   == 0x0000, "SNetworkLogin::SIG1 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetworkLogin, SIG2)   == 0x0004, "SNetworkLogin::SIG2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetworkLogin, Size)   == 0x0008, "SNetworkLogin::Size offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetworkLogin, GameID) == 0x000c, "SNetworkLogin::GameID offset mismatch");

// ============================================================================
// Handshake login response packet (Files/Networking/NetworkStorage.h:108, sizeof == 12)
// ============================================================================

struct SLogin_Response
{
    /* +0x0000 */ unsigned int SIG1;
    /* +0x0004 */ unsigned int SIG2;
    /* +0x0008 */ int          Size;
};

YY_LAYOUT_ASSERT(sizeof(SLogin_Response) == 12,             "SLogin_Response size mismatch");
YY_LAYOUT_ASSERT(offsetof(SLogin_Response, SIG1) == 0x0000, "SLogin_Response::SIG1 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SLogin_Response, SIG2) == 0x0004, "SLogin_Response::SIG2 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SLogin_Response, Size) == 0x0008, "SLogin_Response::Size offset mismatch");

// ============================================================================
// Common framed packet header (Files/Networking/NetworkStorage.h:123, sizeof == 8)
// ============================================================================

typedef struct SNetwork_PacketHeader
{
    /* +0x0000 */ unsigned int SIG;
    /* +0x0004 */ int          Size;
} SNetwork_PacketHeader;

YY_LAYOUT_ASSERT(sizeof(SNetwork_PacketHeader) == 8,             "SNetwork_PacketHeader size mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetwork_PacketHeader, SIG)  == 0x0000, "SNetwork_PacketHeader::SIG offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetwork_PacketHeader, Size) == 0x0004, "SNetwork_PacketHeader::Size offset mismatch");

// ============================================================================
// Debugger command packet (Files/Networking/NetworkStorage.h:134, sizeof == 44)
// ============================================================================

struct SNetwork_Packet : public SNetwork_PacketHeader
{
    /* +0x0008 */ int             PacketSize;
    /* +0x000c */ eNetworkCommand Command;
    /* +0x0010 */ int             arg1;
    /* +0x0014 */ int             arg2;
    /* +0x0018 */ int             arg3;
    /* +0x001c */ int             arg4;
    /* +0x0020 */ int             arg5;
    /* +0x0024 */ int             arg6;
    /* +0x0028 */ int             arg7;
};

YY_LAYOUT_ASSERT(sizeof(SNetwork_Packet) == 44,                     "SNetwork_Packet size mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetwork_Packet, PacketSize) == 0x0008,   "SNetwork_Packet::PacketSize offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetwork_Packet, Command)    == 0x000c,   "SNetwork_Packet::Command offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetwork_Packet, arg1)       == 0x0010,   "SNetwork_Packet::arg1 offset mismatch");
YY_LAYOUT_ASSERT(offsetof(SNetwork_Packet, arg7)       == 0x0028,   "SNetwork_Packet::arg7 offset mismatch");

// ============================================================================
// GML framed data packet header (Files/Networking/NetworkStorage.h:156, sizeof == 12)
// ============================================================================

struct SGMLNetwork_Packet : public SNetwork_PacketHeader
{
    /* +0x0008 */ int PayloadSize;
};

YY_LAYOUT_ASSERT(sizeof(SGMLNetwork_Packet) == 12,                    "SGMLNetwork_Packet size mismatch");
YY_LAYOUT_ASSERT(offsetof(SGMLNetwork_Packet, PayloadSize) == 0x0008, "SGMLNetwork_Packet::PayloadSize offset mismatch");

#endif // __NETWORKSTORAGE_H__
