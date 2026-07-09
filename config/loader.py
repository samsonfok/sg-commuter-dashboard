"""Loads config/config.yaml, with an environment variable override for the
LTA account key so a real key never has to be committed to the repo.
"""

import os
from pathlib import Path

import yaml

DEFAULT_CONFIG_PATH = Path(__file__).parent / "config.yaml"


def load_config(path: Path = DEFAULT_CONFIG_PATH) -> dict:
    with open(path) as f:
        config = yaml.safe_load(f)

    env_key = os.environ.get("LTA_ACCOUNT_KEY")
    if env_key:
        config["api"]["lta"]["account_key"] = env_key

    return config
