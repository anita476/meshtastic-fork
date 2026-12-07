#pragma once
#ifndef DHT_JSON_ENABLED

#include "SinglePortModule.h"
#include "concurrency/OSThread.h"

class DhtJsonModule : private concurrency::OSThread, public SinglePortModule
{
  public:
    DhtJsonModule();

  protected:
    int32_t runOnce() override;

  private:
    bool sendReading();
};
#endif