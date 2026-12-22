import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import bridgenet, sensor, text_sensor, binary_sensor, datetime, switch, select, time
from esphome.const import CONF_ID

DEPENDENCIES = ["bridgenet", "time"]
AUTO_LOAD = ["sensor", "text_sensor", "binary_sensor", "datetime", "switch", "select"]
AquanextProfile = cg.esphome_ns.namespace("bridgenet").class_("AquanextProfile", cg.Component)

HolidayEnd = cg.esphome_ns.namespace("bridgenet").class_("HolidayEnd", datetime.DateTimeEntity)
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
ENTITY_SCHEMA[cv.Optional("weekly_schedule")] = text_sensor.text_sensor_schema()
ENTITY_SCHEMA[cv.Optional("error_history")] = text_sensor.text_sensor_schema(entity_category="diagnostic")
ENTITY_SCHEMA[cv.Optional("main_board_firmware_version")] = text_sensor.text_sensor_schema(entity_category="diagnostic")
ENTITY_SCHEMA[cv.Optional("holidays_active")] = binary_sensor.binary_sensor_schema()
ENTITY_SCHEMA[cv.Optional("clock_out_of_sync")] = binary_sensor.binary_sensor_schema(
    device_class="problem", entity_category="diagnostic")

ENTITY_SCHEMA[cv.Optional("antibacterial_temperature")] = sensor.sensor_schema(unit_of_measurement="°C", accuracy_decimals=1, device_class="temperature")
for key in ("installer_p6_im_tmin", "installer_p12_pv_tset"):
    ENTITY_SCHEMA[cv.Optional(key)] = sensor.sensor_schema(
        unit_of_measurement="°C", accuracy_decimals=1, device_class="temperature",
        entity_category="diagnostic")
ENTITY_SCHEMA[cv.Optional("installer_p32_antibacterial_interval")] = sensor.sensor_schema(
    unit_of_measurement="d", accuracy_decimals=0, device_class="duration", entity_category="diagnostic")
ENTITY_SCHEMA[cv.Optional("tank_volume")] = sensor.sensor_schema(unit_of_measurement="L", accuracy_decimals=0)
ENTITY_SCHEMA[cv.Optional("holiday_end_control")] = datetime.datetime_schema(HolidayEnd)

ENERGY = ["total_energy", "energy_counter_1", "energy_counter_2"]
for key in ENERGY:
    ENTITY_SCHEMA[cv.Optional(key)] = sensor.sensor_schema(
        unit_of_measurement="kWh", accuracy_decimals=3, device_class="energy",
        state_class="total")

CONTROL_SWITCHES = ["power", "preheat", "antibacterial", "silent", "boost"]
CONTROL_SELECTS = ["heating_mode", "schedule_mode"]
CONTROL_SCHEMA = {cv.Optional(key): cv.use_id(switch.Switch) for key in CONTROL_SWITCHES}
CONTROL_SCHEMA.update({cv.Optional(key): cv.use_id(select.Select) for key in CONTROL_SELECTS})

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(AquanextProfile),
    cv.Required("bridgenet_id"): cv.use_id(bridgenet.Research),
    cv.Required("time_id"): cv.use_id(time.RealTimeClock),
    cv.Optional("controls", default={}): cv.Schema(CONTROL_SCHEMA),
    cv.Optional("extra_read_registers", default=[]): cv.All(
        cv.ensure_list(cv.hex_uint16_t), cv.Length(max=96)),
    cv.Optional("entities", default={}): cv.Schema(ENTITY_SCHEMA),
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_core(await cg.get_variable(config["bridgenet_id"])))
    cg.add(var.set_clock_source(await cg.get_variable(config["time_id"])))
    for keys, setter in ((CONTROL_SWITCHES, var.set_control_switch),
                         (CONTROL_SELECTS, var.set_control_select)):
        for index, key in enumerate(keys):
            if key in config["controls"]:
                cg.add(setter(index, await cg.get_variable(config["controls"][key])))
    for reg in config["extra_read_registers"]:
        cg.add(var.add_read_register(reg))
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
    if "weekly_schedule" in config["entities"]:
        entity=await text_sensor.new_text_sensor(config["entities"]["weekly_schedule"])
        cg.add(var.set_weekly_schedule(entity))
    if "error_history" in config["entities"]:
        entity=await text_sensor.new_text_sensor(config["entities"]["error_history"])
        cg.add(var.set_error_history(entity))
    if "main_board_firmware_version" in config["entities"]:
        entity=await text_sensor.new_text_sensor(config["entities"]["main_board_firmware_version"])
        cg.add(var.set_main_board_version(entity))
    if "holidays_active" in config["entities"]:
        entry=config["entities"]["holidays_active"]
        entity=await binary_sensor.new_binary_sensor(entry)
        cg.add(var.set_holidays(entity))
    if "clock_out_of_sync" in config["entities"]:
        entity=await binary_sensor.new_binary_sensor(config["entities"]["clock_out_of_sync"])
        cg.add(var.set_clock_out_of_sync(entity))

    for index,key in enumerate(ENERGY):
        if key in config["entities"]:
            entity=await sensor.new_sensor(config["entities"][key])
            cg.add(var.set_energy(index,entity))
    for index,key in enumerate(("antibacterial_temperature", "tank_volume", "installer_p6_im_tmin", "installer_p12_pv_tset", "installer_p32_antibacterial_interval")):
        if key in config["entities"]:
            entity=await sensor.new_sensor(config["entities"][key])
            cg.add(var.set_installer(index,entity))
    if "holiday_end_control" in config["entities"]:
        cg.add_define("USE_DATETIME_DATETIME")
        entity=await datetime.new_datetime(config["entities"]["holiday_end_control"],var)
        cg.add(var.set_holiday_end(entity))
