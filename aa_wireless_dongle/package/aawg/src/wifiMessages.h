#pragma once

#include <cstdint>
#include <string>

// Messages of the Android Auto wireless launch sequence, sent to the phone over Bluetooth.
// They are protobuf (proto2) messages. They are encoded here directly instead of linking the
// protobuf library, which loads about 90 shared libraries at startup for two small messages.
//
// message WifiStartRequest {
//     required string ip_address = 1;
//     required int32 port = 2;
// }
//
// message WifiInfoResponse {
//     required string ssid = 1;
//     required string key = 2;
//     required string bssid = 3;
//     required SecurityMode security_mode = 4;
//     required AccessPointType access_point_type = 5;
// }

enum AccessPointType: int {
    STATIC = 0,
    DYNAMIC = 1,
};

enum SecurityMode: int {
    UNKNOWN_SECURITY_MODE = 0,
    OPEN = 1,
    WEP_64 = 2,
    WEP_128 = 3,
    WPA_PERSONAL = 4,
    WPA2_PERSONAL = 8,
    WPA_WPA2_PERSONAL = 12,
    WPA_ENTERPRISE = 20,
    WPA2_ENTERPRISE = 24,
    WPA_WPA2_ENTERPRISE = 28,
};

std::string encodeWifiStartRequest(const std::string& ipAddress, int32_t port);

std::string encodeWifiInfoResponse(const std::string& ssid, const std::string& key, const std::string& bssid,
                                   SecurityMode securityMode, AccessPointType accessPointType);
