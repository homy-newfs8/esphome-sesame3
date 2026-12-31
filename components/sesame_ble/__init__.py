import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import esp32
from esphome.const import CONF_ID
from esphome.const import __version__ as ESPHOME_VERSION
from esphome.core import CORE

if cv.Version.parse(ESPHOME_VERSION) >= cv.Version(2026, 8, 0):
    from esphome.components import ble_device_base

    AUTO_LOAD = ["ble_device_base"]
else:
    from esphome.components import esp32_ble_tracker as ble_device_base

    ble_device_base.BLE_DEVICE_SCHEMA = ble_device_base.ESP_BLE_DEVICE_SCHEMA
    AUTO_LOAD = ["esp32_ble_tracker"]


sesame_ble_ns = cg.esphome_ns.namespace("sesame_ble")
SesameBleListener = sesame_ble_ns.class_("SesameBleListener", ble_device_base.ESPBTDeviceListener)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(SesameBleListener),
    }
).extend(ble_device_base.BLE_DEVICE_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await ble_device_base.register_ble_device(var, config)
    if CORE.using_arduino:
        cg.add_library("libsesame3bt-core", None, "https://github.com/homy-newfs8/libsesame3bt-core#v0.60.0")
    else:
        esp32.add_idf_component(
            name="libsesame3bt-core", repo="https://github.com/homy-newfs8/libsesame3bt-core.git", path="lib/libsesame3bt-core", ref="v0.60.0"
        )
