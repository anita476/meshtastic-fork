#ifdef DHT_JSON_ENABLED
#include "DHT11Json.hpp"
#include "MeshService.h"
#include "Throttle.h"
#include "UptimeClock.h"
#include "gps/RTC.h"
#include "main.h"
#include <DHT.h>
#include <time.h>

#ifndef DHT_JSON_PIN
#define DHT_JSON_PIN 13 // default
#endif

#ifndef DHT_JSON_TEMP_ID
#define DHT_JSON_TEMP_ID 1
#endif 

#ifndef DHT_JSON_HUM_ID
#define DHT_JSON_HUM_ID 2
#endif

#ifndef DHT_JSON_CHANNEL
#define DHT_JSON_CHANNEL 0
#endif 

static constexpr uint32_t TEMPERATURE_INTERVAL_MS = 60 * 1000;
static constexpr uint32_t HUMIDITY_INTERVAL_MS = 5 * 60 * 1000;
static constexpr uint32_t DHT_JSON_CHECK_INTERVAL_MS = 1000;

static DHT dht(DHT_JSON_PIN, DHT11);
// Obs! these nodes dont have a source clock, will get timestamp from other nodes 
static bool formatUtcTimestamp(char *buffer, size_t bufferSize)
{
    if (getRTCQuality() < RTCQualityDevice)
        return false;

    const uint64_t utcMs = getUtcMillis();
    const time_t utcSeconds = static_cast<time_t>(utcMs / 1000);
    struct tm utcTime;
    if (!gmtime_r(&utcSeconds, &utcTime))
        return false;

    const int written = snprintf(buffer, bufferSize, "%04d-%02d-%02dT%02d:%02d:%02d.%03uZ", utcTime.tm_year + 1900,
                                 utcTime.tm_mon + 1, utcTime.tm_mday, utcTime.tm_hour, utcTime.tm_min, utcTime.tm_sec,
                                 static_cast<unsigned int>(utcMs % 1000));
    return written > 0 && static_cast<size_t>(written) < bufferSize;
}

DhtJsonModule::DhtJsonModule()
    : SinglePortModule("dhtjson", meshtastic_PortNum_PRIVATE_APP),
      OSThread("DhtJson")
{
    dht.begin();
    const uint32_t now = Time::getMillis();
    lastTemperatureSentMs = now - TEMPERATURE_INTERVAL_MS;
    lastHumiditySentMs = now - HUMIDITY_INTERVAL_MS;
    setIntervalFromNow(30 * 1000);
}

int32_t DhtJsonModule::runOnce()
{
    const uint32_t now = Time::getMillis();
    if (Throttle::hasElapsed(lastTemperatureSentMs, TEMPERATURE_INTERVAL_MS)) {
        sendReading(DHT_JSON_TEMP_ID);
        lastTemperatureSentMs = now;
    }
    if (Throttle::hasElapsed(lastHumiditySentMs, HUMIDITY_INTERVAL_MS)) {
        sendReading(DHT_JSON_HUM_ID);
        lastHumiditySentMs = now;
    }
    return DHT_JSON_CHECK_INTERVAL_MS;
}

bool DhtJsonModule::sendReading(uint8_t sensorId)
{
    const float value = sensorId == 1 ? dht.readTemperature() : dht.readHumidity();
    if (isnan(value)) {
        LOG_WARN("DHT11: invalid reading");
        return false;
    }

    meshtastic_MeshPacket *p = allocDataPacket();
    if (!p)
        return false;

    p->to = NODENUM_BROADCAST; // todo change to gateway config maybe
    p->want_ack = false;
    p->priority = meshtastic_MeshPacket_Priority_BACKGROUND;
    p->channel = DHT_JSON_CHANNEL;

    char timestamp[25];
    const bool hasTimestamp = formatUtcTimestamp(timestamp, sizeof(timestamp));
    int n;
    if (hasTimestamp) {
        n = snprintf((char *)p->decoded.payload.bytes, sizeof(p->decoded.payload.bytes),
                     "{\"nodeId\":\"!%08x\",\"sensorId\":%u,\"value\":%.1f,\"timestamp\":\"%s\",\"packetId\":\"%u\"}",
                     static_cast<unsigned int>(p->from), static_cast<unsigned int>(sensorId), value, timestamp,
                     static_cast<unsigned int>(p->id));
    } else {
        LOG_WARN("DHT11: timestamp not available");
        return false;
    }
    // dont send if no timestamp is available
    /* else {
        n = snprintf((char *)p->decoded.payload.bytes, sizeof(p->decoded.payload.bytes),
                     "{\"nodeId\":\"!%08x\",\"sensorId\":%u,\"value\":%.1f,\"timestamp\":null,\"packetId\":\"%u\"}",
                     static_cast<unsigned int>(p->from), static_cast<unsigned int>(sensorId), value,
                     static_cast<unsigned int>(p->id));
    }
                     */
    if (n < 0 || static_cast<size_t>(n) >= sizeof(p->decoded.payload.bytes))
        return false;

    p->decoded.payload.size = static_cast<pb_size_t>(n);

    service->sendToMesh(p);
    return true;
}

#endif