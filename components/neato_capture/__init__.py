import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID


DEPENDENCIES = ["network"]
CODEOWNERS = ["@philip2809"]

neato_capture_ns = cg.esphome_ns.namespace("neato_capture")
NeatoCaptureComponent = neato_capture_ns.class_("NeatoCaptureComponent", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(NeatoCaptureComponent),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add_define("USE_NEATO_CAPTURE")
