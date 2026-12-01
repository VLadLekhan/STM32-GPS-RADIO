#include "nmea.h"
#include <string.h>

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

static const char* field_start(const char *line, int n){
   const char* p = line;
    for(int i = 0;i < n; i++){
        p = strchr(p, ',');
        if(p == NULL) return NULL;
        p += 1;
    }

    return p;
}

static int lat_degree_conversion(const char *p){
    int degrees = two_digits(p); //48
    if(degrees == -1) return -1;

    int minutes =  two_digits(p + 2);
    if(minutes == -1) return -1;

    if(p[4] != '.') return -1;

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

    return degrees * 10000000 + min_e5 * 100/60;
   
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

    int lat_index = (gga_comparison == 0) ? 2 : 3;

    // typedef enum{
    //     SENT_GGA ,
    //     SENT_RMC 
    // }type; 

    // GpsData_t tmp = {0};

    // switch (type){
    //     case SENT_GGA:
    //         status = parse_gga(line, &tmp);
    //         break;
    //     case SENT_RMC:
    //         status = parse_rmc(line, &tmp);
    //         break;
    // };
    const char* time_digits = field_start(line, 1);
    
    int hour = two_digits(time_digits);
    if(hour == -1) return NMEA_ERR_FORMAT;
    if(hour >= 24) return NMEA_ERR_FORMAT;

    int min = two_digits(time_digits + 2);
    if(min == -1) return NMEA_ERR_FORMAT;
    if(min >= 60) return NMEA_ERR_FORMAT;

    int sec = two_digits(time_digits + 4);
    if(sec == -1) return NMEA_ERR_FORMAT;
    if(sec >= 61) return NMEA_ERR_FORMAT;

   
  
    const char* latitude = field_start(line, lat_index);
    if(latitude == NULL) return NMEA_ERR_FORMAT;

    int latitude_number = lat_degree_conversion(latitude);
    if(latitude_number == -1) return NMEA_ERR_FORMAT;

    // Move to rhe end

    data->time.hour = (uint8_t)hour;            
    data->time.min = (uint8_t)min;
    data->time.sec = (uint8_t)sec;
    data->lat_e7 = (int32_t)latitude_number;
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


