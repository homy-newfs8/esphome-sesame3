#include "lock_feature.h"
#include <esphome/core/hal.h>
#include <esphome/core/log.h>
#include <esphome/core/version.h>
#include <libsesame3bt/util.h>
#include <cmath>
#include "sesame_component.h"

using esphome::lock::LockState;
using model_t = libsesame3bt::Sesame::model_t;
using history_tag_type_t = libsesame3bt::history_tag_type_t;
using libsesame3bt::Sesame;
using libsesame3bt::SesameClient;
using Status = SesameClient::Status;
namespace util = libsesame3bt::core::util;

namespace {

constexpr uint32_t JAMM_DETECTION_TIMEOUT = 3'000;
constexpr uint32_t HISTORY_TIMEOUT = 4'000;
constexpr uint32_t MOVING_TIMEOUT = 3'000;

}  // namespace

namespace esphome::sesame_lock {

SesameLock::SesameLock(SesameComponent* parent, model_t model, const char* tag)
    : parent_(parent), TAG(parent->TAG), default_history_tag(tag) {
	if (model == model_t::sesame_bot) {
		traits.set_supports_open(true);
	}
}

void
SesameLock::init() {
	ESP_LOGD(TAG, "lock init");
	if (using_history()) {
		get_history_set().reserve_tag_buffer();
		get_all_history_set().reserve_tag_buffer();
		parent_->sesame.set_history_callback([this](auto& client, const auto& history) {
			ESP_LOGD(TAG, "hist: r=%u,id=%ld,type=%u,str=(%u)%.*s,svol=%.2f,svol2=%.2f", static_cast<uint8_t>(history.result),
			         history.record_id, static_cast<uint8_t>(history.type), history.tag_len, history.tag_len, history.tag,
			         history.scaled_voltage, history.scaled_voltage2);
			if (history.extra.size() > 0) {
				ESP_LOGD(TAG, "hist extra: %s", util::bin2hex(history.extra.data(), history.extra.size()).c_str());
			} else {
				ESP_LOGD(TAG, "hist extra: (none)");
			}
			if (is_bot1()) {
				handle_bot_history(history);
				return;
			}
			if (history.result == Sesame::result_code_t::success) {
				if (auto& hset = get_history_set(); hset.using_history() && history.type != Sesame::history_type_t::drive_locked &&
				                                    history.type != Sesame::history_type_t::drive_unlocked &&
				                                    history.type != Sesame::history_type_t::drive_clicked) {
					hset.save_received_values(history.type, history.history_tag_type, std::string_view{history.tag, history.tag_len},
					                          history.scaled_voltage, history.scaled_voltage2, history.extra);
				}
				if (auto& hset = get_all_history_set(); hset.using_history()) {
					hset.save_received_values(history.type, history.history_tag_type, std::string_view{history.tag, history.tag_len},
					                          history.scaled_voltage, history.scaled_voltage2, history.extra);
				}
				if (history_timeout_started > 0 && history_type_matched(lock_state, history.type)) {
					history_timeout_started = 0;
					parent_->defer([this]() { publish_lock_history_state(); });
				}
				if (get_all_history_set().using_history()) {
					parent_->defer([this]() { publish_all_history_state(); });
				}
			}
		});
	}
}

void
SesameLock::test_unknown_state() {
	if (parent_->sesame_status.has_value()) {
		unknown_state_started = 0;
	} else {
		if (lock_state != lock::LOCK_STATE_NONE) {
			auto now = esphome::millis();
			if (unknown_state_started == 0) {
				unknown_state_started = now;
			} else if (unknown_state_timeout && now - unknown_state_started > unknown_state_timeout) {
				update_lock_state(lock::LOCK_STATE_NONE);
				if (auto& hset = get_history_set(); hset.using_history()) {
					hset.clear_received_values();
					hset.set_history_sensors();
					hset.publish_history_sensors();
				}
				if (auto& hset = get_all_history_set(); hset.using_history()) {
					hset.clear_received_values();
					hset.set_history_sensors();
					hset.publish_history_sensors();
				}
				unknown_state_started = 0;
			}
		}
	}
}

void
SesameLock::handle_bot_history(const SesameClient::History& history) {
	if (history.result == Sesame::result_code_t::success) {
		if (history.type == Sesame::history_type_t::drive_locked || history.type == Sesame::history_type_t::drive_unlocked ||
		    history.type == Sesame::history_type_t::drive_clicked) {
		} else {
			if (auto& hset = get_history_set(); hset.using_history()) {
				hset.save_received_values(history.type, history.history_tag_type, std::string_view{history.tag, history.tag_len},
				                          history.scaled_voltage, history.scaled_voltage2, history.extra);
				hset.set_history_sensors();
				hset.publish_history_sensors();
			}
		}
		if (history_timeout_started > 0) {
			history_timeout_started = 0;
			parent_->defer([this]() { publish_lock_history_state(); });
			return;
		}
	} else if (history.result == Sesame::result_code_t::not_found) {
		if (history_timeout_started > 0) {
			history_timeout_started = 0;
			parent_->defer([this]() { publish_lock_history_state(); });
			return;
		}
	} else {
		if (history_timeout_started > 0) {
			parent_->set_timeout(300, [this]() {
				parent_->sesame.request_history();
				ESP_LOGD(TAG, "re request history");
			});
		}
	}
}

bool
SesameLock::is_bot1() const {
	return parent_->sesame.get_model() == libsesame3bt::Sesame::model_t::sesame_bot;
}

void
SesameLock::test_timeout() {
	auto now = esphome::millis();
	if (HISTORY_TIMEOUT) {
		if (history_timeout_started && now - history_timeout_started > HISTORY_TIMEOUT) {
			ESP_LOGW(TAG, "History receive timeout");
			history_timeout_started = 0;
			get_history_set().clear_received_values();
			publish_lock_history_state();
		}
	}
	if (JAMM_DETECTION_TIMEOUT) {
		if (jam_detection_started && now - jam_detection_started > JAMM_DETECTION_TIMEOUT) {
			ESP_LOGW(TAG, "Locking state not determined too long, treat as jammed");
			jam_detection_started = 0;
			update_lock_state(LockState::LOCK_STATE_JAMMED);
		}
	}
}

void
SesameLock::publish_lock_state(bool force_publish) {
	auto st = lock_state;
	if (st == LockState::LOCK_STATE_NONE) {
		st = unknown_state_alternative;
	}
	if (state == st && force_publish) {
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 11, 0)
		ESP_LOGD(TAG, "'%s': (Force) Sending state %s", LOG_STR_ARG(get_log_name()), LOG_STR_ARG(lock_state_to_string(state)));
#else
		ESP_LOGD(TAG, "'%s': (Force) Sending state %s", this->name_.c_str(), LOG_STR_ARG(lock_state_to_string(state)));
#endif
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 4, 0)
		state_callback_.call(state);
#else
		state_callback_.call();
#endif
	}
	publish_state(st);
	motor_moved = false;
}

void
SesameLock::lock(std::string_view tag) {
	if (!operable_warn()) {
		return;
	}
	if (!parent_->sesame.lock(tag)) {
		ESP_LOGW(TAG, "Failed to send lock command");
	}
}

void
SesameLock::unlock(std::string_view tag) {
	if (!operable_warn()) {
		return;
	}
	if (!parent_->sesame.unlock(tag)) {
		ESP_LOGW(TAG, "Failed to send unlock command");
	}
}

void
SesameLock::open(std::string_view tag) {
	if (!operable_warn()) {
		return;
	}
	if (!parent_->sesame.click(tag)) {
		ESP_LOGW(TAG, "Failed to send click command");
	}
}

static int8_t
nibble(char c) {
	if (c >= '0' && c <= '9') {
		return c - '0';
	}
	if (c >= 'A' && c <= 'F') {
		return c - 'A' + 10;
	}
	if (c >= 'a' && c <= 'f') {
		return c - 'a' + 10;
	}
	return -1;
}
static bool
hex2bin(std::string_view str, std::byte* out, size_t limit) {
	if (str.length() != limit * 2) {
		return false;
	}
	size_t olen = str.length() / 2;
	for (int i = 0; i < olen; i++) {
		int8_t n1 = nibble(str[i * 2]);
		int8_t n2 = nibble(str[i * 2 + 1]);
		if (n1 < 0 || n2 < 0) {
			return false;
		}
		out[i] = std::byte{static_cast<uint8_t>((n1 << 4) + n2)};
	}
	return true;
}

void
SesameLock::lock(float history_tag_type, std::string_view tag) {
	if (!operable_warn()) {
		return;
	}
	if (std::isnan(history_tag_type)) {
		parent_->sesame.lock(tag);
		return;
	}
	std::array<std::byte, libsesame3bt::HISTORY_TAG_UUID_SIZE> uuid;
	if (hex2bin(tag, uuid.data(), uuid.size()) == false) {
		ESP_LOGW(TAG, "Invalid history tag format, must be hex string");
		return;
	}
	parent_->sesame.lock(static_cast<history_tag_type_t>(history_tag_type), uuid);
}

void
SesameLock::unlock(float history_tag_type, std::string_view tag) {
	if (!operable_warn()) {
		return;
	}
	if (std::isnan(history_tag_type)) {
		parent_->sesame.lock(tag);
		return;
	}
	std::array<std::byte, libsesame3bt::HISTORY_TAG_UUID_SIZE> uuid;
	if (hex2bin(tag, uuid.data(), uuid.size()) == false) {
		ESP_LOGW(TAG, "Invalid history tag format, must be hex string");
		return;
	}
	parent_->sesame.unlock(static_cast<history_tag_type_t>(history_tag_type), uuid);
}

void
SesameLock::reflect_status_changed() {
	const auto& sesame_status = parent_->sesame_status;
	if (!sesame_status) {
		update_lock_state(LockState::LOCK_STATE_NONE);
		return;
	}
	if (is_bot1()) {
		if (sesame_status->motor_status() != Sesame::motor_status_t::idle &&
		    sesame_status->motor_status() != Sesame::motor_status_t::holding) {
			motor_moved = true;
			if (using_history()) {
				ESP_LOGD(TAG, "History requested for bot");
				parent_->sesame.request_history();
			}
			return;
		}
	} else {
		if (using_history()) {
			if (parent_->sesame.request_history()) {
				ESP_LOGD(TAG, "History requested");
			} else {
				ESP_LOGW(TAG, "Failed to request history");
				get_history_set().clear_received_values();
			}
		}
	}
	if (sesame_status->in_lock() == sesame_status->in_unlock()) {
		if (!jam_detection_started && lock_state != LockState::LOCK_STATE_JAMMED) {
			jam_detection_started = esphome::millis();
		}
		return;
	}
	jam_detection_started = 0;
	lock::LockState new_lock_state;
	if (sesame_status->is_critical()) {
		new_lock_state = lock::LOCK_STATE_JAMMED;
	} else if (sesame_status->in_unlock()) {
		new_lock_state = lock::LOCK_STATE_UNLOCKED;
	} else {
		new_lock_state = lock::LOCK_STATE_LOCKED;
	}
	update_lock_state(new_lock_state);
}

void
SesameLock::update_lock_state(lock::LockState new_state) {
	if (lock_state == new_state && !motor_moved) {
		return;
	}
	lock_state = new_state;
	if (lock_state == LockState::LOCK_STATE_NONE || lock_state == LockState::LOCK_STATE_JAMMED) {
		publish_lock_state(is_bot1());
	} else {
		if (!using_history() || fast_notify) {
			publish_lock_state(is_bot1());
		}
		if (using_history()) {
			history_timeout_started = millis();
		}
	}
}

void
history_set::set_battery_pct_sensor(sensor::Sensor* sensor, float scaled_voltage) {
	if (!sensor) {
		return;
	}
	if (std::isfinite(scaled_voltage) && recv_history_tag_type.has_value()) {
		if (*recv_history_tag_type == history_tag_type_t::open_sensor || *recv_history_tag_type == history_tag_type_t::remote_nano) {
			sensor->state = Status::scaled_voltage_to_pct(scaled_voltage, Sesame::model_t::open_sensor_1);
		} else {
			sensor->state = Status::scaled_voltage_to_pct(scaled_voltage, Sesame::model_t::sesame_5);
		}
	} else {
		sensor->state = NAN;
	}
}

void
history_set::set_history_sensors() {
	if (history_tag_sensor) {
		history_tag_sensor->state = recv_history_tag;
	}
	if (history_tag_type_sensor) {
		history_tag_type_sensor->state = recv_history_tag_type.has_value() ? static_cast<uint8_t>(*recv_history_tag_type) : NAN;
	}
	if (history_type_sensor) {
		history_type_sensor->state = static_cast<uint8_t>(recv_history_type);
	}
	if (history_scaled_voltage_sensor) {
		history_scaled_voltage_sensor->state = recv_scaled_voltage;
	}
	set_battery_pct_sensor(history_battery_pct_sensor, recv_scaled_voltage);
	if (history_scaled_voltage2_sensor) {
		history_scaled_voltage2_sensor->state = recv_scaled_voltage2;
	}
	set_battery_pct_sensor(history_battery_pct2_sensor, recv_scaled_voltage2);
	if (history_extra_sensor) {
		history_extra_sensor->state = util::bin2hex(recv_extra.data(), recv_extra.size());
	}
}

void
history_set::publish_history_sensors() {
	if (history_tag_sensor) {
		history_tag_sensor->publish_state(history_tag_sensor->state);
	}
	if (history_tag_type_sensor) {
		history_tag_type_sensor->publish_state(history_tag_type_sensor->state);
	}
	if (history_type_sensor) {
		history_type_sensor->publish_state(history_type_sensor->state);
	}
	if (history_scaled_voltage_sensor) {
		history_scaled_voltage_sensor->publish_state(history_scaled_voltage_sensor->state);
	}
	if (history_battery_pct_sensor) {
		history_battery_pct_sensor->publish_state(history_battery_pct_sensor->state);
	}
	if (history_scaled_voltage2_sensor) {
		history_scaled_voltage2_sensor->publish_state(history_scaled_voltage2_sensor->state);
	}
	if (history_battery_pct2_sensor) {
		history_battery_pct2_sensor->publish_state(history_battery_pct2_sensor->state);
	}
	if (history_extra_sensor) {
		history_extra_sensor->publish_state(history_extra_sensor->state);
	}
}

void
SesameLock::publish_lock_history_state() {
	auto& hset = get_history_set();
	hset.set_history_sensors();
	if (!fast_notify) {
		publish_lock_state(is_bot1());
	}
	hset.publish_history_sensors();
}

void
SesameLock::publish_all_history_state() {
	auto& hset = get_all_history_set();
	hset.set_history_sensors();
	hset.publish_history_sensors();
}

static bool
is_lock_type(Sesame::history_type_t type) {
	using h = Sesame::history_type_t;
	return type == h::autolock || type == h::manual_locked || type == h::ble_lock || type == h::wm2_lock || type == h::web_lock ||
	       type == h::drive_locked;
}

static bool
is_unlock_type(Sesame::history_type_t type) {
	using h = Sesame::history_type_t;
	return type == h::manual_unlocked || type == h::ble_unlock || type == h::wm2_unlock || type == h::web_unlock ||
	       type == h::drive_unlocked;
}

bool
SesameLock::history_type_matched(lock::LockState state, Sesame::history_type_t type) {
	if (state == lock::LOCK_STATE_LOCKED) {
		return is_lock_type(type);
	} else if (state == lock::LOCK_STATE_UNLOCKED) {
		return is_unlock_type(type);
	}
	return false;
}

void
history_set::clear_received_values() {
	recv_history_type = Sesame::history_type_t::none;
	recv_history_tag_type = std::nullopt;
	recv_history_tag.clear();
	recv_scaled_voltage = NAN;
	recv_scaled_voltage2 = NAN;
	recv_extra.clear();
}

void
SesameLock::loop() {
	test_unknown_state();
	if (parent_->my_state == state_t::running) {
		test_timeout();
		test_moving_state();
	}
}

void
SesameLock::test_moving_state() {
	if (state == lock::LOCK_STATE_LOCKING || state == lock::LOCK_STATE_UNLOCKING) {
		if (moving_state_started > 0 && millis() - moving_state_started > MOVING_TIMEOUT) {
			publish_lock_state(lock_state);
			moving_state_started = 0;
		}
	}
}

void
SesameLock::publish_initial_state() {
	publish_lock_state(true);
}

void
SesameLock::open_latch() {
	if (!operable_warn()) {
		return;
	}
	if (is_bot1()) {
		parent_->sesame.click(default_history_tag);
	} else {
		unlock();
	}
}

bool
SesameLock::operable_warn() const {
	if (parent_->my_state != state_t::running) {
		ESP_LOGW(TAG, "Not connected to SESAME yet, ignored requested action");
		return false;
	}
	return true;
}

void
SesameLock::control(const lock::LockCall& call) {
	if (!operable_warn()) {
		return;
	}

	if (call.get_state()) {
		auto tobe = *call.get_state();

		if (tobe == lock::LOCK_STATE_LOCKED) {
			if (parent_->sesame.lock(default_history_tag)) {
				publish_state(lock::LOCK_STATE_LOCKING);
				moving_state_started = millis();
			} else {
				ESP_LOGW(TAG, "Failed to send lock command");
			}
		} else if (tobe == lock::LOCK_STATE_UNLOCKED) {
			if (parent_->sesame.unlock(default_history_tag)) {
				publish_state(lock::LOCK_STATE_UNLOCKING);
				moving_state_started = millis();
			} else {
				ESP_LOGW(TAG, "Failed to send unlock command");
			}
		}
	}
}

}  // namespace esphome::sesame_lock
