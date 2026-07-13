#include "dashboard_data.h"

namespace {

const BusService kJalanKayuServices[] = {
    {"85", "Yishun", "3", "12"},
    {"86", "Sengkang", "Arr", "9"},
    {"103", "Yishun", "6", "18"},
};

const BusService kAbundantGraceServices[] = {
    {"85", "Punggol", "5", "16"},
    {"86", "Ang Mo Kio", "8", "20"},
    {"103", "Serangoon", "4", "15"},
};

}  // namespace

const BusStop MOCK_STOPS[] = {
    {"Jalan Kayu Shophouse", "68031", false, {}, kJalanKayuServices, 3},
    {"After Abundant Grace Church", "68039", false, {}, kAbundantGraceServices, 3},
    {"Thanggam Stn Exit B", "67741", true, {"679", "(AM Peak Only)"}, nullptr, 0},
    {"Fernvale Primary School", "67499", true, {"671", "(AM Peak Only)"}, nullptr, 0},
};
const uint8_t MOCK_STOPS_COUNT = 4;

const MrtLine MOCK_LINES[] = {
    {"SK-LRT", true}, {"PG-LRT", true}, {"NEL", true}, {"NSL", true},
    {"CCL", true},    {"TEL", true},    {"DTL", true}, {"EWL", true},
};
const uint8_t MOCK_LINES_COUNT = 8;

const Weather MOCK_WEATHER = {"Sunny", "30", "34"};
