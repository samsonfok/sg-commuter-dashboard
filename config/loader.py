"""Loads config/config.yaml. The LTA account key is resolved with the
environment taking precedence over the config file, so a real key never
has to be committed to the repo. Which source was used is logged - the
key value itself never is.
"""

import logging
import os
from pathlib import Path

import yaml

logger = logging.getLogger(__name__)

DEFAULT_CONFIG_PATH = Path(__file__).parent / "config.yaml"


def load_config(path: Path = DEFAULT_CONFIG_PATH) -> dict:
    with open(path) as f:
        config = yaml.safe_load(f)

    # Configured here (rather than by the caller) so that key-source
    # logging below is guaranteed to land in the configured log file.
    logging.basicConfig(filename=config["logging"]["file"], level=config["logging"]["level"])

    config["api"]["lta"]["account_key"] = _resolve_account_key(config["api"]["lta"]["account_key"])

    return config


def _resolve_account_key(config_key: str) -> str:
    env_key = os.environ.get("LTA_ACCOUNT_KEY")
    if env_key:
        logger.info("LTA account key loaded from environment variable LTA_ACCOUNT_KEY")
        return env_key

    if config_key:
        logger.info("LTA account key loaded from config.yaml")
        return config_key

    logger.warning("No LTA account key found in LTA_ACCOUNT_KEY or config.yaml")
    return ""
