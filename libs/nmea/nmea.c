#include "nmea.h"
#include <string.h>
// #include <stdio.h>
#include <math.h>

#define DEG_E7_TO_RAD  (3.14159265358979323846f / 1800000000.0f)
#define EARTH_RADIUS_M 6371000.0f

typedef enum{
        SENT_GGA ,
        SENT_RMC 
    } SentenceType_t; 

static int hex_value(char c){
        if(c >= '0' && c <= '9'){
            return c - '0';
        } else if(c >= 'A' && c <= 'F') {
            return c - 'A' + 10;
        } else if(c >= 'a' && c <= 'f'){
            return c - 'a' + 10;
        } else {
            return -1;
        }

}

static int two_digits(const char *p){
    if(!(p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9')){
        return -1;
    }

    int tens = p[0] - '0';
    int units = p[1] - '0';

    return tens * 10 + units;
}

static int three_digits(const char *p){
    if(!(p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9' && p[2] >= '0' && p[2] <= '9')){
        return -1;
    }

    int hundrets = p[0] - '0';
    int tens = p[1] - '0';
    int units = p[2] - '0';

    return hundrets * 100 + tens * 10 + units;
}

static const char* field_start(const char *line, int n){
   const char* p = line;
    for(int i = 0;i < n; i++){
        p = strchr(p, ',');
        if(p == NULL) return NULL;
        p += 1;
    }

    return p;
}

static NMEA_Status_t lat_degree_conversion(const char *p, GpsData_t* out){
    int degrees = two_digits(p); //48
    if(degrees == -1) return NMEA_ERR_FORMAT;
    if(!(degrees >= 0 && degrees <= 90)) return NMEA_ERR_FORMAT;

    int minutes =  two_digits(p + 2);
    if(minutes == -1) return NMEA_ERR_FORMAT;

    if(p[4] != '.') return NMEA_ERR_FORMAT;

    int frac = 0;           
    int count = 0;
    const char *q = p + 5;
    while(count < 5 && *q >= '0' && *q <= '9'){
        frac = frac * 10 + (*q - '0'); 
        count++;
        q++;
    }

    while (count < 5)
    {
        frac = frac * 10;
        count++;
    }

    int min_e5 = minutes * 100000 + frac;

    int lat_e7 = degrees * 10000000 + min_e5 * 100/60;

    out->lat_e7 = lat_e7;

    return NMEA_OK;
   
}

static NMEA_Status_t letter_lat(const char *p, GpsData_t* out){
   if (*p == 'N'){
     out->lat_e7 = out->lat_e7 * 1;
     return NMEA_OK;
   } else if (*p == 'S'){
     out->lat_e7 = out->lat_e7 * -1;
     return NMEA_OK;
   } else {
     return NMEA_ERR_FORMAT;
   }
   
}

static NMEA_Status_t parse_time(const char *line, GpsData_t* out){
    const char* time_digits = field_start(line, 1);
    if(time_digits == NULL) return NMEA_ERR_FORMAT;
    
    int hour = two_digits(time_digits);
    if(hour == -1) return NMEA_ERR_FORMAT;
    if(hour >= 24) return NMEA_ERR_FORMAT;


    int min = two_digits(time_digits + 2);
    if(min == -1) return NMEA_ERR_FORMAT;
    if(min >= 60) return NMEA_ERR_FORMAT;

    int sec = two_digits(time_digits + 4);
    if(sec == -1) return NMEA_ERR_FORMAT;
    if(sec >= 61) return NMEA_ERR_FORMAT;

    out->time.hour = hour;
    out->time.min = min;
    out->time.sec = sec;

    return NMEA_OK;
}

static NMEA_Status_t lon_degree_conversion(const char *p, GpsData_t* out){
    int degrees = three_digits(p); 
    if(degrees < 0 || degrees > 180) return NMEA_ERR_FORMAT;

    int minutes =  two_digits(p + 3);
    if(minutes == -1) return NMEA_ERR_FORMAT;

    if(p[5] != '.') return NMEA_ERR_FORMAT;
    
    int frac = 0;
    int count = 0;
    const char *q = p + 6;

    while(count < 5 && *q >= '0' && *q <= '9'){
        frac = frac * 10 + (*q - '0');
        count++;
        q++;
    }

    while(count < 5){
        frac = frac * 10;
        count++;
    }
 
    int min_e7 = (minutes * 100000 + frac) * 100 / 60;
    int long_e7 = degrees * 10000000 + min_e7;

    // printf("%d", long_e7);

    out->lon_e7 = long_e7;

    return NMEA_OK;
}

static NMEA_Status_t letter_long(const char *p, GpsData_t* out){
   if (*p == 'E'){
     out->lon_e7 = out->lon_e7 * 1;
     return NMEA_OK;
   } else if (*p == 'W'){
     out->lon_e7 = out->lon_e7 * -1;
     return NMEA_OK;
   } else {
     return NMEA_ERR_FORMAT;
   }
   
}

static NMEA_Status_t parse_satellites_fix(const char *p, GpsData_t* out){
   if (*p < '0' || *p > '2') return NMEA_ERR_FORMAT;
   
   uint8_t result = *p - '0';
    
   out->fix = result;

   return NMEA_OK;
    
}

static NMEA_Status_t satellites_count(const char *p, GpsData_t* out){

    if(p[2] != ',') return NMEA_ERR_FORMAT;

   int n = two_digits(p);
   if(n == -1) return NMEA_ERR_FORMAT;

   out->satellites_count = (uint8_t)n;


   return NMEA_OK;
    
}


static NMEA_Status_t parse_altitude(const char *p, GpsData_t* out){
    int sign = 1;
    if(*p == '-'){
         sign = -1;
         p++;
    } 

    int integer = 0;
    const char *q = p;
    int count = 0;

    while(*q >= '0' && *q <= '9' && count < 5){
        if(*q < '0' || *q > '9') return NMEA_ERR_FORMAT;
        integer = integer * 10 + (*q - '0');
        q++;
        count++;
    }

    

    if (count == 0) return NMEA_ERR_FORMAT;
    if (*q != '.') return NMEA_ERR_FORMAT;

    int tenths  = *(q + 1) - '0';
    if(tenths  < 0 || tenths  > 9) return NMEA_ERR_FORMAT;

    if (tenths >= 5) integer++;

    out->altitude_m = (int32_t)(sign * integer);
    
    return NMEA_OK;
}

static int32_t sec_calc(const GpsTime_t* time){
    int sec = time->sec;
    int min = time->min * 60;
    int hour = time->hour * 3600;

    return sec + min + hour;
}

static NMEA_Status_t speed_calculation(const GpsData_t* in, GpsData_t* out){

    int dt_s = sec_calc(&out->time) - sec_calc(&in->time);
    if(dt_s < 0){
        dt_s += 86400;
    }

    if(dt_s <= 0) return NMEA_OK;

    int64_t d_lat_e7 = (int64_t)out->lat_e7 - (int64_t)in->lat_e7;
    int64_t d_lon_e7 = (int64_t)out->lon_e7 - (int64_t)in->lon_e7;

    float d_lat_rad = (float)d_lat_e7 * DEG_E7_TO_RAD;
    float d_lon_rad = (float)d_lon_e7 * DEG_E7_TO_RAD;

    float old_lat_rad = (float)in->lat_e7 * DEG_E7_TO_RAD;
    float new_lat_rad = (float)out->lat_e7 * DEG_E7_TO_RAD;
    float lat_mid_rad = 0.5f * (old_lat_rad + new_lat_rad);

    float y_m = d_lat_rad * EARTH_RADIUS_M;
    float x_m = d_lon_rad * EARTH_RADIUS_M * cosf(lat_mid_rad);
    float ds_m = sqrtf((x_m * x_m) + (y_m * y_m));

    out->speed = (ds_m / (float)dt_s) / 0.514444f; 

    return NMEA_OK;
}

static NMEA_Status_t parse_gga(const char* line, GpsData_t* old, GpsData_t* new){

//    static PrevCoords_t prev_cords ={0};

    NMEA_Status_t time_status = parse_time(line, new);
    if(time_status != NMEA_OK) return time_status;

    const char* gga_satelites_fix = field_start(line, 6);
    if(gga_satelites_fix == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t gga_satelites_fix_status = parse_satellites_fix(gga_satelites_fix,new);
    if(gga_satelites_fix_status!= NMEA_OK) return gga_satelites_fix_status;

    const char* gga_satelites_count = field_start(line, 7);
    if(gga_satelites_count == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t gga_satelites_count_status = satellites_count(gga_satelites_count,new);
    if(gga_satelites_count_status != NMEA_OK) return gga_satelites_count_status;

    if(new->fix == 0){
        new->speed = 0;
        new->fix = false;
        return NMEA_OK;
    }

    const char* gga_latitude = field_start(line, 2);
    if(gga_latitude == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t latitude_status = lat_degree_conversion(gga_latitude, new);
    if(latitude_status != NMEA_OK) return latitude_status;

    const char* lat_identify_letter = field_start(line, 3);
    if(lat_identify_letter == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t letter_lat_status = letter_lat(lat_identify_letter,new);
    if(letter_lat_status != NMEA_OK) return letter_lat_status;

    const char* gga_long = field_start(line,4);
    if(gga_long == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t gga_long_status = lon_degree_conversion(gga_long,new);
    if(gga_long_status != NMEA_OK) return gga_long_status;

    const char* long_identify_letter = field_start(line, 5);
    if(long_identify_letter == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t letter_long_status = letter_long(long_identify_letter,new);
    if(letter_long_status != NMEA_OK) return letter_long_status;

    const char* gga_altitude = field_start(line, 9);
    if(gga_altitude == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t gga_altitude_status = parse_altitude(gga_altitude,new);
    if(gga_altitude_status != NMEA_OK) return gga_altitude_status;

    if (new->fix == true && old->fix == true){

    NMEA_Status_t gga_speed_status = speed_calculation(old,new);
    if(gga_speed_status != NMEA_OK) return gga_speed_status;


    }


    return NMEA_OK;
}

static NMEA_Status_t parse_rmc(const char* line, GpsData_t* old, GpsData_t* new){
    NMEA_Status_t time_status = parse_time(line, new);
    if(time_status != NMEA_OK) return time_status;

    const char* rmc_latitude = field_start(line, 3);
    if(rmc_latitude == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t latitude_status = lat_degree_conversion(rmc_latitude, new);
    if(latitude_status != NMEA_OK) return latitude_status;

    const char* identify_letter = field_start(line, 4);
    if(identify_letter == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t letter_lat_status = letter_lat(identify_letter,new);
    if(letter_lat_status != NMEA_OK) return letter_lat_status;

    const char* rmc_long = field_start(line,5);
    if(rmc_long == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t rmc_long_status = lon_degree_conversion(rmc_long,new);
    if(rmc_long_status != NMEA_OK) return rmc_long_status;

    const char* long_identify_letter = field_start(line, 6);
    if(long_identify_letter == NULL) return NMEA_ERR_FORMAT;

    NMEA_Status_t letter_long_status = letter_long(long_identify_letter,new);
    if(letter_long_status != NMEA_OK) return letter_long_status;




    return NMEA_OK;
}

NMEA_Status_t NMEA_ParseLine(const char* line, GpsData_t* data){
    if(line[0] != '$'){
        return NMEA_ERR_FORMAT;
    }

    const char* star = strchr(line, '*');
    if (star == NULL){
        return NMEA_ERR_FORMAT;
    }

    if(star[1] == '\0'){
        return NMEA_ERR_FORMAT;
    }

    if(star[2] == '\0'){
        return NMEA_ERR_FORMAT;
    }

    int hi = hex_value(star[1]);
    if(hi == -1) return NMEA_ERR_FORMAT;

    int lo = hex_value(star[2]);
    if(lo == -1) return NMEA_ERR_FORMAT;

    int sum = (hi << 4) + lo;

    int check_sum = NMEA_Checksum(line);

    if (sum != check_sum){
        return NMEA_ERR_CHECKSUM;
    }

    const char* comma = strchr(line, ',');
    if(comma == NULL) return NMEA_ERR_FORMAT;
    if(comma - line != 6) return NMEA_ERR_FORMAT;

    int gga_comparison = strncmp(comma - 3, "GGA", 3);
    int rmc_comparison = strncmp(comma - 3, "RMC", 3);
    if(rmc_comparison != 0 && gga_comparison != 0) return NMEA_ERR_UNSUPPORTED;


    GpsData_t tmp = *data;

    SentenceType_t type = ((gga_comparison == 0) ? SENT_GGA : SENT_RMC);
    
    NMEA_Status_t status;

    switch (type){
        case SENT_GGA:
            status = parse_gga(line, data, &tmp);
            break;
        case SENT_RMC:
            status = parse_rmc(line, data, &tmp);
            break;
    }

    if(status != NMEA_OK) return status;
   
    
   // Move to rhe end

    *data = tmp;
    return NMEA_OK;
}

uint8_t NMEA_Checksum(const char* line){
    uint8_t sum = 0;
    int i = 1;

    while(line[i] != '*' && line[i] != '\0'){
        sum = sum ^ line[i];
        i++;
    }
    return sum;
}