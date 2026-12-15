import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import bridgenet, sensor, text_sensor, binary_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["bridgenet", "time"]
AUTO_LOAD = ["sensor", "text_sensor", "binary_sensor"]
AquanextProfile = cg.esphome_ns.namespace("bridgenet").class_("AquanextProfile", cg.Component)

# Only existing read-only entities; no mirrors for future controls.
TEMPERATURES = ["tank_dome_temp", "tank_high_temp", "tank_low_temp", "current_target_temp",
                "outdoor_temp", "refrigerant_evaporator_temp", "refrigerant_suction_temp",
                "refrigerant_hot_gas_temp", "refrigerant_condenser_temp", "installer_p4_set_max",
                "installer_p5_set_min", "installer_p7_tmax_hp", "installer_p8_tminair", "installer_p9_hyst_hp"]
TEXTS = ["current_heating_mode", "error_code", "clock", "holidays_end"]
ENTITY_SCHEMA = {}
for index, key in enumerate(TEMPERATURES):
    schema = sensor.sensor_schema(unit_of_measurement="°C", accuracy_decimals=1,
                                  device_class="temperature", state_class="measurement" if index < 9 else "")
    ENTITY_SCHEMA[cv.Optional(key)] = schema
for index, key in enumerate(TEXTS):
    schema = text_sensor.text_sensor_schema(device_class="timestamp" if index >= 2 else "")
    ENTITY_SCHEMA[cv.Optional(key)] = schema
ENTITY_SCHEMA[cv.Optional("holidays_active")] = binary_sensor.binary_sensor_schema()

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(AquanextProfile),
    cv.Required("bridgenet_id"): cv.use_id(bridgenet.Research),
    cv.Optional("entities", default={}): cv.Schema(ENTITY_SCHEMA),
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_core(await cg.get_variable(config["bridgenet_id"])))
    for index,key in enumerate(TEMPERATURES):
        if key in config["entities"]:
            entry=config["entities"][key]
            entity=await sensor.new_sensor(entry)
            cg.add(var.set_temperature(index,entity))
    for index,key in enumerate(TEXTS):
        if key in config["entities"]:
            entry=config["entities"][key]
            entity=await text_sensor.new_text_sensor(entry)
            cg.add(var.set_business_text(index,entity))
    if "holidays_active" in config["entities"]:
        entry=config["entities"]["holidays_active"]
        entity=await binary_sensor.new_binary_sensor(entry)
        cg.add(var.set_holidays(entity))
