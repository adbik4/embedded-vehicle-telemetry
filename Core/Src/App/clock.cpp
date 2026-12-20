#include "clock.hpp"

#include "system_state.hpp"
#include "stm32u3xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"

static constexpr uint64_t time_margin = 1e6;  // 1 seconds
static const uint8_t month_days[12] = {
    31, 28, 31, 30, 31, 30,
    31, 31, 30, 31, 30, 31
};

extern RTC_HandleTypeDef hrtc;

/* Converts the RTC date time format to UNIX timestamp as described in IEEE 1003.1-2024 (section 4.19) */
static uint32_t rtc_to_unix_timestamp(const RTC_DateTypeDef *date, const RTC_TimeTypeDef *time) {
    /* tm_day - days since the beginning of the year */
    uint32_t tm_yday = date->Date - 1;
    for (uint32_t m = 1; m < date->Month; m++) {
        tm_yday += month_days[m - 1];
    }

    /* tm_year - years since 1900 */
    uint32_t tm_year = date->Year + 100;

    /* Leap year adjustment */
    if ((tm_year + 1900) % 4 == 0 &&
        ((tm_year + 1900) % 100 != 0 ||
        (tm_year + 1900) % 400 == 0) &&
        date->Month > 2) {
        tm_yday++;
    }

    return time->Seconds + time->Minutes*60 + time->Hours*3600 + tm_yday*86400 +
        (tm_year-70)*31536000 + ((tm_year-69)/4)*86400 -
        ((tm_year-1)/100)*86400 + ((tm_year+299)/400)*86400;
}

static bool is_GNSS_DateTimeValid(const SystemState_t* state) {
    return ((xTaskGetTickCount() - state->timestamp_us) <= time_margin) &&                      /* recent enough? */
    ((state->gnss.Time.h != 0) || (state->gnss.Time.m != 0) || (state->gnss.Time.s != 0)) &&    /* non NULL? */
    (state->gnss.Date.y >= 2026);                                                               /* not from the past? */

}

/* Updates the RTC clock based on GNSS from the system state */
void RTC_Update_DateTime() {
    SystemState& system_state = SystemState::getInstance();
    system_state.acquire();
    SystemState_t state = system_state.getState();

    
    if (is_GNSS_DateTimeValid(&state)) {
        RTC_TimeTypeDef sTime = {0};
        RTC_DateTypeDef sDate = {0};
        sTime.Hours = state.gnss.Time.h;
        sTime.Minutes = state.gnss.Time.m;
        sTime.Seconds = state.gnss.Time.s;
        sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
        sTime.TimeFormat = RTC_FORMAT_BIN;
        sTime.StoreOperation = RTC_STOREOPERATION_RESET;
        sDate.Year = state.gnss.Date.y - 2000;
        sDate.Month = state.gnss.Date.m;
        sDate.Date = state.gnss.Date.d;
        
        if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK) {
            PRINT_DEBUG("[RTC_Update_DateTime] Failed to update RTC Time\r\n");
        }
        if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK) {
            PRINT_DEBUG("[RTC_Update_DateTime] Failed to update RTC Date\r\n");
        }
    }

    system_state.release();
}

/* Reads the RTC datetime and converts it to POSIX time format (seconds since 1970-01-01 00:00:00 UTC) */
uint32_t RTC_Get_Timestamp() {
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};
    if (HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK) {
        PRINT_DEBUG("[RTC_Get_Timestamp] Failed to read RTC Time\r\n");
    }
    if (HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK) {
        PRINT_DEBUG("[RTC_Get_Timestamp] Failed to read RTC Date\r\n");
    }

    return rtc_to_unix_timestamp(&sDate, &sTime);
}