import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import ebus
from esphome.const import CONF_ID

DEPENDENCIES = ["ebus"]
Research = cg.esphome_ns.namespace("bridgenet").class_("Research", cg.Component)


def duration(value):
    value = cv.positive_time_period_milliseconds(value)
    cv.int_range(min=1, max=3600000)(value.total_milliseconds)
    return value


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
