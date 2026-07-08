# SG Commuter Dashboard

A commuter information dashboard for the [Seeed Studio reTerminal E1001](https://www.seeedstudio.com/reTerminal-E1001-p-5904.html) — a monochrome ePaper display device.

> **Status:** Project scaffold only. No dashboard features are implemented yet.

## Hardware Target

- Seeed Studio reTerminal E1001
- Monochrome ePaper display (slow refresh, high contrast, no color/grayscale)

## Requirements

- Python 3.12
- [uv](https://docs.astral.sh/uv/) for dependency and environment management

## Getting Started

```bash
# Install the Python version this project pins (if not already installed)
uv python install 3.12

# Create the virtual environment and install dependencies
uv sync

# Run the app
uv run app.py
```

## Project Structure

```
.
├── api/          # Clients for external data sources (e.g. bus/train arrival APIs, weather)
├── renderer/     # Converts data into pixels for the monochrome ePaper display
├── assets/       # Static resources: fonts, icons, bitmaps
├── config/       # YAML/JSON configuration files
├── cache/        # On-disk cache of API responses / rendered frames (gitignored contents)
├── logs/         # Runtime logs (gitignored contents)
├── tests/        # Unit and integration tests
├── app.py        # Application entry point
├── pyproject.toml
└── config.yaml   # Sample runtime configuration
```

## License

MIT — see [LICENSE](LICENSE).
