#pragma once
#include <string>
#include <cstdint>


class ADS_B_Message 
{
public:
    explicit ADS_B_Message(const uint8_t raw_bytes[14]);

    static double calculateLatitude(uint32_t latCprOdd, uint32_t latCprEven, bool isOddNewer);
    static double calculateLongitude(uint32_t lonCprOdd, uint32_t lonCprEven, bool isOddNewer, double latitude);
    uint32_t getIcao() const { return icao; }
    uint8_t getTypeCode() const { return type_code; }
    bool getIsOdd() const { return is_odd; }
    uint32_t getLatCpr() const { return lat_cpr; }
    uint32_t getLonCpr() const { return lon_cpr; }
    int32_t getAltitude() const { return altitude; }
    bool hasPositionData() const { return has_position_data; }
    bool hasCallsign() const { return has_callsign; }
    bool isValid() const { return isValidMessage; }
    int getDownlinkFormat() const { return downlink_format; }
    const char* getCallsign() const { return callsign; };
private:
    uint8_t capability = 0;
    uint32_t icao = 0;
    uint8_t type_code = 0; 
    uint8_t downlink_format = 0;
    char callsign[9] = {0};

    uint32_t lat_cpr = 0;
    uint32_t lon_cpr = 0;
    int32_t altitude = 0;

    bool has_position_data = false;
    bool has_callsign = false;
    bool isValidMessage = true;
    bool is_odd = false;

    static constexpr double PI = 3.14159265358979323846;

    uint32_t calculateCRC(const uint8_t raw_bytes[14]); 
    void decodeCallsign(const uint8_t raw_bytes[14]);
    int32_t calculateAltitude(const uint8_t raw_bytes[14]);

};
