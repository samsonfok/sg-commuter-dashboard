from renderer.canvas import Canvas
from renderer.layout import CANVAS_HEIGHT, CANVAS_WIDTH, build_layout
from renderer.widgets import buses, clock, mrt, weather

OUTPUT_PATH = "dashboard.png"


def render_dashboard() -> Canvas:
    layout = build_layout()
    canvas = Canvas(CANVAS_WIDTH, CANVAS_HEIGHT)

    canvas.line(layout.divider)

    buses.render(canvas, layout.bus_header, layout.bus_stops, layout.bus_columns)
    clock.render(canvas, layout.clock)
    mrt.render(canvas, layout.mrt)
    weather.render(canvas, layout.weather)

    return canvas


def main() -> None:
    print("SG Commuter Dashboard starting...")
    canvas = render_dashboard()
    canvas.save(OUTPUT_PATH)
    print(f"{OUTPUT_PATH} generated.")


if __name__ == "__main__":
    main()
