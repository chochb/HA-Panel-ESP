"""HA Panel ESP display: builds its LVGL tiles at runtime from a layout the HA Panel integration sends."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import font
from esphome.const import CONF_ID, CONF_TRIGGER_ID

AUTO_LOAD = ["json"]
DEPENDENCIES = ["lvgl"]
CODEOWNERS = ["@chochb"]

CONF_ON_ACTION = "on_action"
CONF_FONT_TEXT = "font_text"
CONF_FONT_VALUE = "font_value"
CONF_FONT_TITLE = "font_title"

ns = cg.esphome_ns.namespace("hapanel")
HaPanelDisplay = ns.class_("HaPanelDisplay", cg.Component)
ActionTrigger = ns.class_(
    "ActionTrigger", automation.Trigger.template(cg.std_string, cg.std_string, cg.float_)
)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(HaPanelDisplay),
        cv.Required(CONF_FONT_TEXT): cv.use_id(font.Font),
        cv.Required(CONF_FONT_VALUE): cv.use_id(font.Font),
        cv.Required(CONF_FONT_TITLE): cv.use_id(font.Font),
        cv.Optional(CONF_ON_ACTION): automation.validate_automation(
            {cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(ActionTrigger)}
        ),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    fonts = [await cg.get_variable(config[k]) for k in (CONF_FONT_TEXT, CONF_FONT_VALUE, CONF_FONT_TITLE)]
    cg.add(var.set_fonts(*fonts))
    for conf in config.get(CONF_ON_ACTION, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(
            trigger,
            [(cg.std_string, "entity"), (cg.std_string, "action"), (cg.float_, "value")],
            conf,
        )
