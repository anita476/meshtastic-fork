#pragma once
#ifdef DHT_JSON_ENABLED

#include "SinglePortModule.h"
#include "concurrency/OSThread.h"

class DhtJsonModule : private concurrency::OSThread, public SinglePortModule
{
  public:
    DhtJsonModule();

  protected:
    int32_t runOnce() override;

  private:
    bool sendReading(uint8_t sensorId);
    uint32_t lastTemperatureSentMs = 0;
    uint32_t lastHumiditySentMs = 0;
};
#endif