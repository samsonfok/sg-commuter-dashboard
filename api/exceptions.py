"""Exception types for the LTA DataMall client, kept distinct so callers
(and logs) can tell a slow network apart from a broken/misconfigured API.
"""


class BusApiError(Exception):
    """Base class for all bus arrival API failures."""


class BusApiTimeoutError(BusApiError):
    """The request did not complete within the configured timeout."""


class BusApiUnavailableError(BusApiError):
    """The API could not be reached, rejected the request, or returned an
    unusable response (bad status code, malformed JSON, missing key)."""
