"""Exception types for the LTA DataMall and NEA clients, kept distinct so
callers (and logs) can tell a slow network apart from a broken/
misconfigured API.
"""


class BusApiError(Exception):
    """Base class for all bus arrival API failures."""


class BusApiTimeoutError(BusApiError):
    """The request did not complete within the configured timeout."""


class BusApiUnavailableError(BusApiError):
    """The API could not be reached, rejected the request, or returned an
    unusable response (bad status code, malformed JSON, missing key)."""


class MrtApiError(Exception):
    """Base class for all train service alert API failures."""


class MrtApiTimeoutError(MrtApiError):
    """The request did not complete within the configured timeout."""


class MrtApiUnavailableError(MrtApiError):
    """The API could not be reached, rejected the request, or returned an
    unusable response (bad status code, malformed JSON, missing value)."""


class WeatherApiError(Exception):
    """Base class for all NEA weather API failures."""


class WeatherApiTimeoutError(WeatherApiError):
    """The request did not complete within the configured timeout."""


class WeatherApiUnavailableError(WeatherApiError):
    """The API could not be reached, rejected the request, or returned an
    unusable response (bad status code, malformed JSON, missing station/
    area in the data)."""
