#include "wifiMessages.h"

namespace {

enum WireType: uint8_t {
    VARINT = 0,
    LENGTH_DELIMITED = 2,
};

void appendVarint(std::string& out, uint64_t value) {
    while (value >= 0x80) {
        out.push_back(static_cast<char>((value & 0x7F) | 0x80));
        value >>= 7;
    }
    out.push_back(static_cast<char>(value));
}

void appendTag(std::string& out, uint32_t field, WireType type) {
    appendVarint(out, (field << 3) | type);
}

void appendString(std::string& out, uint32_t field, const std::string& value) {
    appendTag(out, field, LENGTH_DELIMITED);
    appendVarint(out, value.size());
    out.append(value);
}

void appendInt32(std::string& out, uint32_t field, int32_t value) {
    appendTag(out, field, VARINT);
    // Protobuf sign-extends negative int32 and enum values to 64 bits.
    appendVarint(out, static_cast<uint64_t>(static_cast<int64_t>(value)));
}

}

std::string encodeWifiStartRequest(const std::string& ipAddress, int32_t port) {
    std::string out;
    appendString(out, 1, ipAddress);
    appendInt32(out, 2, port);
    return out;
}

std::string encodeWifiInfoResponse(const std::string& ssid, const std::string& key, const std::string& bssid,
                                   SecurityMode securityMode, AccessPointType accessPointType) {
    std::string out;
    appendString(out, 1, ssid);
    appendString(out, 2, key);
    appendString(out, 3, bssid);
    appendInt32(out, 4, securityMode);
    appendInt32(out, 5, accessPointType);
    return out;
}
