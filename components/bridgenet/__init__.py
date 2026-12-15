import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import ebus, sensor, text_sensor, binary_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["ebus", "time"]
AUTO_LOAD = ["sensor", "text_sensor", "binary_sensor"]
Research = cg.esphome_ns.namespace("bridgenet").class_("Research", cg.Component)


def duration(value):
    value = cv.positive_time_period_milliseconds(value)
    cv.int_range(min=1, max=3600000)(value.total_milliseconds)
    return value


# Only existing read-only entities; no mirrors for future controls.
TEMPERATURES = ["tank_dome_temp", "tank_high_temp", "tank_low_temp", "current_target_temp",
                "outdoor_temp", "refrigerant_evaporator_temp", "refrigerant_suction_temp",
                "refrigerant_hot_gas_temp", "refrigerant_condenser_temp", "installer_p4_set_max",
                "installer_p5_set_min", "installer_p7_tmax_hp", "installer_p8_tminair", "installer_p9_hyst_hp"]
TEXTS = ["current_heating_mode", "error_code", "clock", "holidays_end"]
GATEWAY_SENSORS = ["crc_errors", "arbitration_losses", "failed_transactions", "capture_drops",
                   "free_heap", "minimum_heap", "largest_heap_block"]
GATEWAY_BINARY = ["passive", "transport_wedged", "address_conflict"]


def freshness(value):
    value = cv.positive_time_period_milliseconds(value)
    cv.int_range(min=1, max=86400000)(value.total_milliseconds)
    return value


ENTITY_SCHEMA = {}
for index, key in enumerate(TEMPERATURES):
    schema = sensor.sensor_schema(unit_of_measurement="°C", accuracy_decimals=1,
                                  device_class="temperature", state_class="measurement" if index < 9 else "")
    ENTITY_SCHEMA[cv.Optional(key)] = schema.extend({cv.Optional("max_age", default="2h" if index >= 9 else "180s"): freshness})
for index, key in enumerate(TEXTS):
    schema = text_sensor.text_sensor_schema(device_class="timestamp" if index >= 2 else "")
    ENTITY_SCHEMA[cv.Optional(key)] = schema.extend({cv.Optional("max_age", default="2h" if index==1 else "120s" if index<3 else "10min"): freshness})
ENTITY_SCHEMA[cv.Optional("holidays_active")] = binary_sensor.binary_sensor_schema().extend({cv.Optional("max_age", default="10min"): freshness})
for index,key in enumerate(GATEWAY_SENSORS):
    ENTITY_SCHEMA[cv.Optional(key)] = sensor.sensor_schema(accuracy_decimals=0,
        unit_of_measurement="B" if index>=4 else "", device_class="data_size" if index>=4 else "",
        state_class="measurement" if index>=4 else "total_increasing", entity_category="diagnostic")
for key in GATEWAY_BINARY:
    ENTITY_SCHEMA[cv.Optional(key)] = binary_sensor.binary_sensor_schema(entity_category="diagnostic")


POLL_SCHEMA = cv.Schema({
    cv.Required("destination"): cv.hex_uint8_t,
    cv.Required("command"): cv.one_of(0x2000, 0x2001, int=True),
    cv.Required("register"): cv.hex_uint16_t,
    cv.Optional("interval", default="never"): cv.Any("never", duration),
    cv.Optional("max_age", default="60s"): duration,
    cv.Optional("response_timeout", default="10s"): duration,
    cv.Optional("retries", default=0): cv.int_range(min=0, max=3),
    cv.Optional("prefer_broadcast", default=True): cv.boolean,
})
BASE_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(Research),
    cv.Required("ebus_id"): cv.use_id(ebus.EBUSHub),
    cv.Optional("allow_active_reads", default=False): cv.boolean,
    cv.Optional("allow_writes", default=False): cv.boolean,
    cv.Optional("min_request_interval", default="5s"): duration,
    cv.Optional("transport_timeout", default="10s"): duration,
    cv.Optional("queue_timeout", default="30s"): duration,
    cv.Optional("write_confirmation_timeout", default="30s"): duration,
    cv.Optional("group_reads", default=False): cv.boolean,
    cv.Optional("entities", default={}): cv.Schema(ENTITY_SCHEMA),
    cv.Optional("polls", default=[]): cv.All(cv.ensure_list(POLL_SCHEMA), cv.Length(max=22)),
}).extend(cv.COMPONENT_SCHEMA)


def validate_polls(config):
    seen = set()
    for poll in config["polls"]:
        key = poll["destination"], poll["command"], poll["register"]
        if key in seen:
            raise cv.Invalid("duplicate polling tuple")
        seen.add(key)
        if (key[0], key[1]) not in ((0x7c, 0x2000), (0xfe, 0x2001)):
            raise cv.Invalid("poll destination/command is outside the Aquanext read policy")
    return config


CONFIG_SCHEMA = cv.All(BASE_SCHEMA, validate_polls)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_allow_active_reads(config["allow_active_reads"]))
    cg.add(var.set_allow_writes(config["allow_writes"]))
    cg.add(var.set_min_request_interval(config["min_request_interval"].total_milliseconds))
    cg.add(var.set_transport_timeout(config["transport_timeout"].total_milliseconds))
    cg.add(var.set_queue_timeout(config["queue_timeout"].total_milliseconds))
    cg.add(var.set_group_reads(config["group_reads"]))
    cg.add(var.set_write_confirmation_timeout(config["write_confirmation_timeout"].total_milliseconds))
    for poll in config["polls"]:
        interval = 0 if poll["interval"] == "never" else poll["interval"].total_milliseconds
        cg.add(var.add_poll(poll["destination"], poll["command"], poll["register"], interval,
                            poll["max_age"].total_milliseconds, poll["response_timeout"].total_milliseconds,
                            poll["retries"], poll["prefer_broadcast"]))
    cg.add(var.set_hub(await cg.get_variable(config["ebus_id"])))

    for index,key in enumerate(TEMPERATURES):
        if key in config["entities"]:
            entry=config["entities"][key]
            entity=await sensor.new_sensor(entry)
            cg.add(var.set_temperature(index,entity,entry["max_age"].total_milliseconds))
    for index,key in enumerate(TEXTS):
        if key in config["entities"]:
            entry=config["entities"][key]
            entity=await text_sensor.new_text_sensor(entry)
            cg.add(var.set_business_text(index,entity,entry["max_age"].total_milliseconds))
    if "holidays_active" in config["entities"]:
        entry=config["entities"]["holidays_active"]
        entity=await binary_sensor.new_binary_sensor(entry)
        cg.add(var.set_holidays(entity,entry["max_age"].total_milliseconds))
    for index,key in enumerate(GATEWAY_SENSORS):
        if key in config["entities"]:
            entity=await sensor.new_sensor(config["entities"][key])
            cg.add(var.set_gateway_sensor(index,entity))
    for index,key in enumerate(GATEWAY_BINARY):
        if key in config["entities"]:
            entity=await binary_sensor.new_binary_sensor(config["entities"][key])
            cg.add(var.set_gateway_binary(index,entity))
