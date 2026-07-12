#include "app_config.h"

namespace {

const ServiceConfig kJalanKayuServices[] = {
    {"85", "Yishun", false},
    {"86", "Sengkang", false},
    {"103", "Serangoon", false},
};

const ServiceConfig kAbundantGraceServices[] = {
    {"85", "Punggol", false},
    {"86", "Ang Mo Kio", false},
    {"103", "Yishun", false},
};

const ServiceConfig kThanggamServices[] = {
    {"671", "Fernvale", true},
};

const ServiceConfig kFernvalePrimaryServices[] = {
    {"679", "Thanggam", true},
};

}  // namespace

const StopConfig STOP_CONFIGS[] = {
    {"68031", "Jalan Kayu Shophouse", kJalanKayuServices, 3},
    {"68039", "After Abundant Grace Church", kAbundantGraceServices, 3},
    {"67741", "Thanggam Stn Exit B", kThanggamServices, 1},
    {"67499", "Fernvale Primary School", kFernvalePrimaryServices, 1},
};
const uint8_t STOP_CONFIGS_COUNT = 4;
