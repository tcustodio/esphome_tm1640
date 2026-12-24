import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import display as disp
from esphome.const import (
    CONF_CLK_PIN,
    CONF_DIO_PIN,
    CONF_ID,
    CONF_INTENSITY,
    CONF_LAMBDA,
)

CONF_SCROLL_INTERVAL = "scroll_interval"
CONF_ORIENTATION = "orientation"

tm1640_ns = cg.esphome_ns.namespace("tm1640")
TM1640Matrix = tm1640_ns.class_("TM1640Matrix", cg.PollingComponent)
TM1640MatrixRef = TM1640Matrix.operator("ref")

CONFIG_SCHEMA = disp.BASIC_DISPLAY_SCHEMA.extend(
    {
        cv.GenerateID(): cv.declare_id(TM1640Matrix),
        cv.Optional(CONF_INTENSITY, default=7): cv.All(
            cv.uint8_t, cv.Range(min=0, max=7)
        ),
        cv.Optional(CONF_SCROLL_INTERVAL, default="100ms"): cv.positive_time_period_milliseconds,
        cv.Optional(CONF_ORIENTATION, default=0): cv.one_of(0, 90, 180, 270, int=True),
        cv.Required(CONF_CLK_PIN): pins.gpio_output_pin_schema,
        cv.Required(CONF_DIO_PIN): pins.gpio_output_pin_schema,
    }
).extend(cv.polling_component_schema("100ms"))


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await disp.register_display(var, config)

    clk = await cg.gpio_pin_expression(config[CONF_CLK_PIN])
    cg.add(var.set_clk_pin(clk))
    dio = await cg.gpio_pin_expression(config[CONF_DIO_PIN])
    cg.add(var.set_dio_pin(dio))

    cg.add(var.set_intensity(config[CONF_INTENSITY]))
    cg.add(var.set_scroll_interval(config[CONF_SCROLL_INTERVAL]))
    cg.add(var.set_orientation(config[CONF_ORIENTATION]))

    if CONF_LAMBDA in config:
        lambda_ = await cg.process_lambda(
            config[CONF_LAMBDA], [(TM1640MatrixRef, "it")], return_type=cg.void
        )
        cg.add(var.set_writer(lambda_))
