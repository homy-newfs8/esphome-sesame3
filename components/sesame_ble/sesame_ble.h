#pragma once

#include "esphome/core/version.h"

#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 8, 0)
#include "esphome/components/ble_device_base/ble_device.h"
#else
#include "esphome/components/esp32_ble_tracker/esp32_ble_tracker.h"
namespace esphome {
namespace ble_device_base = esp32_ble_tracker;
}
#endif

namespace esphome {
namespace sesame_ble {

class SesameBleListener : public ble_device_base::ESPBTDeviceListener {
 public:
	bool parse_device(const ble_device_base::ESPBTDevice& device) override;
};

}  // namespace sesame_ble
}  // namespace esphome
