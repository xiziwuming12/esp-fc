// SPDX-License-Identifier: MIT
#pragma once

#include "model.hpp"
#include "utils/timer.hpp"
#include <cstring>
#include <gps_parser.hpp>

namespace Espfc::Sensor {

class GpsSensor
{
public:
    GpsSensor(Model &model);

    int begin(Stream::ReadWritable *port, int baud);
    int reload(ModelChangeEvent event);
    int update();

private:
    void calculateHomeVector() const;

    enum State
    {
        DETECT_BAUD,
        GET_VERSION,
        CONFIGURE_BAUD,
        DISABLE_NMEA,
        ENABLE_UBX,
        ENABLE_NAV5,
        ENABLE_SBAS,
        DETECT_GPS_L5,
        CONFIGURE_GNSS,
        CONFIGURE_NAV_RATE,
        // second pass over the same settings with the flash layer set, so the receiver
        // keeps them across its own resets instead of falling back to factory NMEA
        PERSIST_MSGOUT,
        PERSIST_GNSS,
        WAIT,
        RECEIVE,
        // receiver speaks NMEA only: it ignores UBX config, so we read its sentences
        // instead of pretending it is an unconfigured UBX unit
        NMEA_RECEIVE,
        ERROR,
    };

    void handle();

    bool processUbx(uint8_t c);
    void processNmea(uint8_t c);
    void setBaud(int baud);

    void onMessage();

    template<typename MsgType>
    void send(const MsgType &m, State ackState, State timeoutState = ERROR)
    {
        Gps::UbxFrame<MsgType> frame{m};
        const uint8_t *ptr = reinterpret_cast<const uint8_t *>(&frame);
        _port->write(ptr, sizeof(frame));

        setState(WAIT, ackState, timeoutState);
    }

    void send(const Gps::UbxRequest &m, State ackState, State timeoutState = ERROR)
    {
        Gps::UbxFrame<Gps::UbxRequest> frame{m};
        const uint8_t *ptr = reinterpret_cast<const uint8_t *>(&frame);
        _port->write(ptr, frame.size());

        setState(WAIT, ackState, timeoutState);
    }

    bool isLegacyProto() const
    {
        return _model.state.gps.support.protVerMajor < 27;
    }

    void setState(State state, State ackState, State timeoutState);
    void setState(State state);

    void handleError();
    void handleNavPvt() const;
    bool handleNmeaSentence();
    void applyNmeaFix(int32_t lat, int32_t lon, int32_t altMm, int32_t speedMmS, int32_t courseE5, uint8_t sats,
                      bool fix);
    void handleNavSat() const;
    void handleVersion() const;
    void handleReceive();
    void handleCfgValGet() const;

    void checkSupport(const char *payload) const;

    void detectBaud();
    void configureBaud();
    void disableNmea();
    void readVersion();
    void enableUbx();
    void enableNav5();
    void enableSbas();
    void detectGpsL5();
    void configureGnss();
    void configureRate();
    void persistMsgs();
    void persistGnss();

    struct GnssEnable
    {
        bool gps;
        bool sbas;
        bool gal;
        bool bds;
        bool qzss;
        bool glo;
    };
    GnssEnable selectGnss() const;

    static constexpr uint32_t TIMEOUT = 300000;
    static constexpr uint32_t DETECT_TIMEOUT = 2200000;
    // pause between full baud sweeps, so a receiver still booting is not hammered
    static constexpr uint32_t DETECT_RETRY_DELAY = 3000000;

    Model &_model;

    State _state = WAIT;
    State _ackState = WAIT;
    State _timeoutState = DETECT_BAUD;
    size_t _counter = 0;
    uint32_t _timeout = 0;
    int _currentBaud = 0;
    int _targetBaud = 0;

    Gps::UbxParser _ubxParser;
    Gps::UbxMessage _ubxMsg;

    Gps::NmeaParser _nmeaParser;
    // sweeps of the baud table that already failed; after a pause the sweep restarts
    // so a receiver that boots slower than the first pass is still picked up
    uint8_t _baudSweeps = 0;
    Gps::NmeaMessage _nmeaMsg;

    Stream::ReadWritable *_port;
    Utils::Timer _timer;
};

} // namespace Espfc::Sensor
