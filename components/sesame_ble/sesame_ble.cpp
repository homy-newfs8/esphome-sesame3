#include "sesame_ble.h"
#include <libsesame3bt/ScannerCore.h>
#include <algorithm>
#include <string>
#include <unordered_map>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/core/version.h"

namespace esphome {
namespace sesame_ble {

using esphome::ble_device_base::ESPBTUUID;
using esphome::ble_device_base::ServiceData;
using esphome::ble_device_base::UUID_STR_LEN;
using libsesame3bt::Sesame;

namespace {
constexpr const char* TAG = "sesame_ble";

constexpr const char*
model_str(Sesame::model_t model) {
	switch (model) {
		case Sesame::model_t::sesame_3:
			return "3";
		case Sesame::model_t::wifi_2:
			return "Wi-Fi Module 2";
		case Sesame::model_t::sesame_bot:
			return "bot";
		case Sesame::model_t::sesame_bike:
			return "bike";
		case Sesame::model_t::sesame_4:
			return "4";
		case Sesame::model_t::sesame_5:
			return "5";
		case Sesame::model_t::sesame_bike_2:
			return "Bike 2";
		case Sesame::model_t::sesame_5_pro:
			return "5 PRO";
		case Sesame::model_t::open_sensor_1:
			return "Open Sensor";
		case Sesame::model_t::sesame_touch_pro:
			return "Touch PRO";
		case Sesame::model_t::sesame_touch:
			return "Touch";
		case Sesame::model_t::hub3:
			return "Hub 3";
		case Sesame::model_t::remote:
			return "Remote";
		case Sesame::model_t::remote_nano:
			return "Remote Nano";
		case Sesame::model_t::sesame_5_us:
			return "5 US";
		case Sesame::model_t::sesame_bot_2:
			return "Bot 2";
		case Sesame::model_t::sesame_face_pro:
			return "Face PRO";
		case Sesame::model_t::sesame_face:
			return "Face";
		case Sesame::model_t::sesame_6:
			return "6";
		case Sesame::model_t::sesame_6_pro:
			return "6 PRO";
		case Sesame::model_t::sesame_face_pro_ai:
			return "Face PRO AI";
		case Sesame::model_t::sesame_face_ai:
			return "Face AI";
		case Sesame::model_t::open_sensor_2:
			return "Open Sensor 2";
		default:
			return "UNKNOWN";
	}
}

static std::unordered_map<std::string, uint32_t> uniq_addrs;
static const ESPBTUUID SESAME_SRV_UUID = ESPBTUUID::from_raw(Sesame::SESAME3_SRV_UUID);

}  // namespace

bool
esphome::sesame_ble::SesameBleListener::parse_device(const ble_device_base::ESPBTDevice& device) {
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 8, 0)
	std::string address_str(MAC_ADDRESS_PRETTY_BUFFER_SIZE + 1, '\0');
	device.address_str_to(address_str.data());
	address_str.resize(std::strlen(address_str.data()));
#else
	std::string address_str = device.address_str();
#endif
	if (auto last = uniq_addrs[address_str]; last && esphome::millis() - last < 10'000) {
		return false;
	}
	if (const auto& services = device.get_service_uuids();
	    std::find(std::cbegin(services), std::cend(services), SESAME_SRV_UUID) == std::cend(services)) {
		return false;
	}
	const ServiceData* found = nullptr;
	for (const auto& svd : device.get_manufacturer_datas()) {
		const auto& uuid = svd.uuid.get_uuid();
		if (uuid.len == ESP_UUID_LEN_16 && uuid.uuid.uuid16 == 0x055a) {
			found = &svd;
			break;
		}
	}
	if (!found) {
		return false;
	}
	auto manu_data = std::string{0x5a, 0x05} + std::string(reinterpret_cast<const char*>(found->data.data()), found->data.size());
	uint8_t uuid_bin[16];
	auto name = device.get_name();
	auto [model, flag_byte, is_valid] =
	    libsesame3bt::core::parse_advertisement(manu_data, std::string_view{name.c_str(), name.length()}, uuid_bin);
	char uuid_str[UUID_STR_LEN];
	if (is_valid) {
		std::reverse(std::begin(uuid_bin), std::end(uuid_bin));
		auto uuid = ESPBTUUID::from_raw(uuid_bin);
		ESP_LOGI(TAG, "%s SESAME %s UUID=%.*s", address_str.c_str(), model_str(model), UUID_STR_LEN, uuid.to_str(uuid_str));
		uniq_addrs[address_str] = esphome::millis();
	}

	return is_valid;
}

}  // namespace sesame_ble
}  // namespace esphome
