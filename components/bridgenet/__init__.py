import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import ebus
from esphome.const import CONF_ID

DEPENDENCIES = ["ebus"]
Research = cg.esphome_ns.namespace("bridgenet").class_("Research", cg.Component)
CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(Research),
    cv.Required("ebus_id"): cv.use_id(ebus.EBUSHub),
    cv.Optional("allow_active_reads", default=False): cv.boolean,
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_allow_active_reads(config["allow_active_reads"]))
    cg.add(var.set_hub(await cg.get_variable(config["ebus_id"])))
