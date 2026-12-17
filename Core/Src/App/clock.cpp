#include "clock.hpp"

#include "system_state.hpp"
#include "stm32u3xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"

static constexpr uint64_t time_margin = 1e6;  // 1 second
extern RTC_HandleTypeDef hrtc;

/* Updates the RTC clock based on GNSS from the system state */
void RTC_Update_DateTime() {
    SystemState& system_state = SystemState::getInstance();
    system_state.acquire();
    SystemState_t state = system_state.getState();

    /* Is it recent enough? */
    if ((state.timestamp_us - xTaskGetTickCount()) <= time_margin) {
        RTC_TimeTypeDef sTime = {0};
        RTC_DateTypeDef sDate = {0};
        sTime.Hours = state.gnss.Time.h;
        sTime.Minutes = state.gnss.Time.m;
        sTime.Hours = state.gnss.Time.s;
        sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
        sTime.TimeFormat = RTC_FORMAT_BIN;
        sTime.StoreOperation = RTC_STOREOPERATION_RESET;
        sDate.Year = state.gnss.Date.y;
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

/* Reads the RTC datetime and converts it to POSIX time format (seconds since 1970-01-01 00:00:00 UTC)
**  As described in  IEEE 1003.1-2024 (section 4.19) */
uint32_t RTC_Get_Timestamp() {
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};
    if (HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK) {
        PRINT_DEBUG("[RTC_Get_Timestamp] Failed to read RTC Time\r\n");
    }
    if (HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK) {
        PRINT_DEBUG("[RTC_Get_Timestamp] Failed to read RTC Date\r\n");
    }

    return sTime.Seconds + sTime.Minutes*60 + sTime.Hours*3600 + sDate.Date*86400 +
        (sDate.Year-70)*31536000 + ((sDate.Year-69)/4)*86400 -
        ((sDate.Year-1)/100)*86400 + ((sDate.Year+299)/400)*86400;
}