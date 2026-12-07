#ifdef DHT_JSON_ENABLED
#include "DHT11Json.hpp"
#include "MeshService.h"
#include "main.h"
#include <DHT.h>

#ifndef DHT_JSON_PIN
#define DHT_JSON_PIN 13 // default
#endif
#define DHT_JSON_INTERVAL_MS (10 * 1000) // every 15 mins

static DHT dht(DHT_JSON_PIN, DHT11);

DhtJsonModule::DhtJsonModule()
    : SinglePortModule("dhtjson", meshtastic_PortNum_PRIVATE_APP),
      OSThread("DhtJson")
{
    dht.begin();
    setIntervalFromNow(30 * 1000);   // primera lectura 30 s después del arranque
}

int32_t DhtJsonModule::runOnce()
{
    sendReading();
    return DHT_JSON_INTERVAL_MS;
}

bool DhtJsonModule::sendReading()
{
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) {
        LOG_WARN("DHT11: lectura invalida");
        return false;
    }
    LOG_INFO("DHT11: t=%.1f h=%.0f", t, h);
    meshtastic_MeshPacket *p = allocDataPacket();
    p->to = NODENUM_BROADCAST;
    p->want_ack = false;
    p->priority = meshtastic_MeshPacket_Priority_BACKGROUND;

    int n = snprintf((char *)p->decoded.payload.bytes, sizeof(p->decoded.payload.bytes),
                     "{\"t\":%.1f,\"h\":%.0f}", t, h);
    p->decoded.payload.size = n;

    service->sendToMesh(p);
    return true;
}

#endif