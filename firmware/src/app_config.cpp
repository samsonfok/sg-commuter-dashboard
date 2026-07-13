#include "app_config.h"

namespace {

// 103 directions verified against live BusArrival DestinationCodes
// (2026-07-13): 68031 serves 103 toward Yishun Int (59009), 68039 toward
// Serangoon Int (66009) - consistent with 85/86 directions at each stop.
const ServiceConfig kJalanKayuServices[] = {
    {"85", "Yishun", false},
    {"86", "Sengkang", false},
    {"103", "Yishun", false},
};

const ServiceConfig kAbundantGraceServices[] = {
    {"85", "Punggol", false},
    {"86", "Ang Mo Kio", false},
    {"103", "Serangoon", false},
};

// 671 and 679 are AM-peak City Direct services toward the CBD; per LTA
// BusRoutes, 679 calls at Thanggam Stn Exit B and 671 at Fernvale
// Primary School (not the other way around).
const ServiceConfig kThanggamServices[] = {
    {"679", "Suntec", true},
};

const ServiceConfig kFernvalePrimaryServices[] = {
    {"671", "Promenade", true},
};

}  // namespace

const StopConfig STOP_CONFIGS[] = {
    {"68031", "Jalan Kayu Shophouse", kJalanKayuServices, 3},
    {"68039", "After Abundant Grace Church", kAbundantGraceServices, 3},
    {"67741", "Thanggam Stn Exit B", kThanggamServices, 1},
    {"67499", "Fernvale Primary School", kFernvalePrimaryServices, 1},
};
const uint8_t STOP_CONFIGS_COUNT = 4;
