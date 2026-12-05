#ifndef _L76X_H_
#define _L76X_H_

#include <stdbool.h>

#ifndef UNIT_TEST
    #include "L76X_DEV_Config.h"
#else
    #include <stdint.h>
    #define UBYTE   uint8_t
    #define UWORD   uint16_t
    #define UDOUBLE uint32_t
#endif
#define UART_BUF_SIZE 2048

//Startup mode
#define HOT_START       "$PMTK101"
#define WARM_START      "$PMTK102"
#define COLD_START      "$PMTK103"
#define FULL_COLD_START "$PMTK104"

//Standby mode -- Exit requires high level trigger
#define SET_PERPETUAL_STANDBY_MODE      "$PMTK161"

#define SET_PERIODIC_MODE               "$PMTK225"
#define SET_NORMAL_MODE                 "$PMTK225,0"
#define SET_PERIODIC_BACKUP_MODE        "$PMTK225,1,1000,2000"
#define SET_PERIODIC_STANDBY_MODE       "$PMTK225,2,1000,2000"
#define SET_PERPETUAL_BACKUP_MODE       "$PMTK225,4"
#define SET_ALWAYSLOCATE_STANDBY_MODE   "$PMTK225,8"
#define SET_ALWAYSLOCATE_BACKUP_MODE    "$PMTK225,9"

//Set the message interval,100ms~10000ms
#define SET_POS_FIX         "$PMTK220"
#define SET_POS_FIX_100MS   "$PMTK220,100"
#define SET_POS_FIX_200MS   "$PMTK220,200"
#define SET_POS_FIX_400MS   "$PMTK220,400"
#define SET_POS_FIX_800MS   "$PMTK220,800"
#define SET_POS_FIX_1S      "$PMTK220,1000"
#define SET_POS_FIX_2S      "$PMTK220,2000"
#define SET_POS_FIX_4S      "$PMTK220,4000"
#define SET_POS_FIX_8S      "$PMTK220,8000"
#define SET_POS_FIX_10S     "$PMTK220,10000"

//Switching time output
#define SET_SYNC_PPS_NMEA_OFF   "$PMTK255,0"
#define SET_SYNC_PPS_NMEA_ON    "$PMTK255,1"

//Baud rate
#define SET_NMEA_BAUDRATE           "$PMTK251"
#define SET_NMEA_BAUDRATE_115200    "$PMTK251,115200"
#define SET_NMEA_BAUDRATE_57600     "$PMTK251,57600"
#define SET_NMEA_BAUDRATE_38400     "$PMTK251,38400"
#define SET_NMEA_BAUDRATE_19200     "$PMTK251,19200"
#define SET_NMEA_BAUDRATE_14400     "$PMTK251,14400"
#define SET_NMEA_BAUDRATE_9600      "$PMTK251,9600"
#define SET_NMEA_BAUDRATE_4800      "$PMTK251,4800"

//To restore the system default setting
#define SET_REDUCTION               "$PMTK314,-1"

//Set NMEA sentence output frequencies 
#define SET_NMEA_OUTPUT "$PMTK314,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0"

typedef struct {
    UBYTE h;
    UBYTE m;
    UBYTE s;
    UBYTE ms;
}UTC_Time_t;

typedef struct {
    UBYTE d;
    UBYTE m;
    UWORD y;
}Date_t;

typedef struct {
    UTC_Time_t Time;    // TODO: remove when the RTC is working
    UBYTE Status;       // 1:Successful positioning 0：Positioning failed
	int32_t Lat;        // WGS-84 decimal latitude and longitude
    char Lat_area;
	int32_t Lon;
    char Lon_area;
    double Speed;   // SOG: Speed Over Ground
    Date_t Date;    // TODO: remove when the RTC is working
}GPSdata_t;

typedef struct {
    double Lat;
    double Lon;
}Coordinates;

typedef struct {
    int16_t Degrees;
    int16_t Minutes;
    double Seconds;
    char Area;
}DMS_t;

typedef struct {
    DMS_t Lat;
    DMS_t Lon;
}DMS_Coordinates;

typedef enum {
    FAIL = 0,
    OK
}GPS_Status;

#ifdef __cplusplus
extern "C" {
#endif

#ifdef UNIT_TEST
extern char uart_buf[UART_BUF_SIZE];

uint8_t NMEAChecksum(const char* start, const UWORD len);
bool validateChecksum(const char* payload);
bool parseAsHex(const char* str, const UWORD len, uint8_t* result);
bool parseAsInteger(const char* str, const UWORD len, uint64_t* result);
bool parseAsDouble(const char* str, const UWORD len, double* result);
double convert2Kmph(const double sog);
#endif

int findMessageId(const char* id);
void L76X_Send_Command(char *data);
Coordinates L76X_Baidu_Coordinates(const GPSdata_t* data);
Coordinates L76X_Google_Coordinates(const GPSdata_t* data);
DMS_Coordinates Decimal2DMS(const GPSdata_t* data);
void L76X_Extract_RMC(GPSdata_t* result);
void L76X_Exit_BackupMode(void);

#ifdef __cplusplus
}
#endif

#endif
