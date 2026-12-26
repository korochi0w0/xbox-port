// The game leans on RakNet's BitStream and RakString for saving, but the Xbox
// build has no multiplayer. These fill in the few networking-side symbols
// those two classes mention.
#include "../../raknet/StringCompressor.h"
#include "../../raknet/SocketLayer.h"

using namespace RakNet;

StringCompressor* StringCompressor::Instance(void) { return 0; }
void StringCompressor::EncodeString(const char*, int, RakNet::BitStream*, uint8_t) {}
bool StringCompressor::DecodeString(char*, int, RakNet::BitStream*, uint8_t) { return false; }
bool StringCompressor::DecodeString(RakString*, int, RakNet::BitStream*, uint8_t) { return false; }
const char* SocketLayer::DomainNameToIP(const char*) { return "127.0.0.1"; }
