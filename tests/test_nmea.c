#include <stdio.h>
#include <stdbool.h>
#include "nmea.h"
#include <inttypes.h>


bool compare_nmea(const char *name, int32_t got, int32_t expect){
 if(got == expect){
    printf("PASS: %s\n",name);
    return 0;
 } else {
    printf("FAIL: %s (got: %d,expect: %d)\n",name, got, expect);
    return 1;
 }
}

bool i32_compare_nmea(const char *name, int32_t got, int32_t expect){
 if(got == expect){
    printf("PASS: %s\n",name);
    return 0;
 } else {
    printf("FAIL: %s (got: %d,expect: %d)\n",name, got, expect);
    return 1;
 }
}

int compare_status(const char* name,NMEA_Status_t got, NMEA_Status_t expect){
   if (got == expect){
      printf("PASS: %s\n",name);
      return 0;
   } else {
      printf("FAIL: %s (got %d, expect %d)\n",name,got,expect);
      return 1;
   }

}



int main(void) {
    int   failed = 0;
    const char* gga_line = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47";
    const char* rmc_line = "$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A";
    const char* ab_with_star = "$AB*";
    const char* ab_no_star = "$AB";
    const char* gga_line_bad_sum = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*00";
    const char* gga_line_no_dollar = "GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47";
    const char* gga_line_no_star = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,47";
    const char* gga_line_bad_sum_with_G = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*4G";
    const char* gsv_line = "$GPGSV,1*48";
    GpsData_t test_data = {0};
    

    failed += compare_nmea("NMEA_Checksum_gga",NMEA_Checksum(gga_line),0x47);
    failed += compare_nmea("NMEA_Checksum_rmc",NMEA_Checksum(rmc_line),0x6A);
    failed += compare_nmea("NMEA_Checksum_ab_with_star",NMEA_Checksum(ab_with_star),0x3);
    failed += compare_nmea("NMEA_Checksum_ab_no_star",NMEA_Checksum(ab_no_star),0x3);

    failed +=compare_status("NMEA_ParseLine_gga",NMEA_ParseLine(gga_line,&test_data),NMEA_OK);
    failed +=compare_status("NMEA_ParseLine_rmc",NMEA_ParseLine(rmc_line,&test_data),NMEA_OK);
    failed +=compare_status("NMEA_ParseLine_gga_bad_sum",NMEA_ParseLine(gga_line_bad_sum,&test_data),NMEA_ERR_CHECKSUM);
    failed +=compare_status("NMEA_ParseLine_gga_no_$",NMEA_ParseLine(gga_line_no_dollar,&test_data),NMEA_ERR_FORMAT);
    failed +=compare_status("NMEA_ParseLine_gga_no_star",NMEA_ParseLine(gga_line_no_star,&test_data),NMEA_ERR_FORMAT);
    failed +=compare_status("NMEA_ParseLine_gga_line_bad_sum_with_G",NMEA_ParseLine(gga_line_bad_sum_with_G,&test_data),NMEA_ERR_FORMAT);
    failed +=compare_status("NMEA_ParseLine_gsv_line",NMEA_ParseLine(gsv_line,&test_data),NMEA_ERR_UNSUPPORTED);

    GpsData_t time_data  = {0};
    NMEA_ParseLine(gga_line, &time_data);
    failed += compare_nmea("NMEA_gga_hour",time_data.time.hour,12);
    failed += compare_nmea("NMEA_gga_min",time_data.time.min,35);
    failed += compare_nmea("NMEA_gga_sec",time_data.time.sec,19);

    failed += i32_compare_nmea("NMEA_gga_lat",time_data.lat_e7,481173000);
    
    GpsData_t south_data = {0};
    const char* gga_line_with_S = "$GPGGA,123519,4807.038,S,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*5A";
    NMEA_ParseLine(gga_line_with_S, &south_data);
    failed += i32_compare_nmea("NMEA_gga_lat_with_S",south_data.lat_e7,-481173000);
    failed += compare_status("NMEA_gga_lat_with_S_check_status", NMEA_ParseLine(gga_line_with_S, &south_data), NMEA_OK);
    const char* gga_line_with_X = "$GPGGA,123519,4807.038,X,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*51";
    failed += compare_status("NMEA_gga_lat_with_X_check_status", NMEA_ParseLine(gga_line_with_X, &south_data), NMEA_ERR_FORMAT);

    GpsData_t rmc_south_data = {0};
    const char* rmc_line_with_S = "$GPRMC,123519,A,4807.038,S,01131.000,E,022.4,084.4,230394,003.1,W*77";
    NMEA_ParseLine(rmc_line_with_S, &rmc_south_data);
    failed += i32_compare_nmea("NMEA_rmc_lat_with_S",rmc_south_data.lat_e7,-481173000);
    failed += compare_status("NMEA_rmc_lat_with_S_check_status", NMEA_ParseLine(rmc_line_with_S, &rmc_south_data), NMEA_OK);

    GpsData_t rmc_data  = {0};
    NMEA_ParseLine(rmc_line, &rmc_data);
    failed += i32_compare_nmea("NMEA_rmc_lat",rmc_data.lat_e7,481173000);


    GpsData_t gga_long_data  = {0};
    const char* gga_line_long = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47";
    const char* gga_line_long_wrong_numb = "$GPGGA,123519,4807.038,N,19131.000,E,1,08,0.9,545.4,M,46.9,M,,*4E";
    NMEA_ParseLine(gga_line_long, &gga_long_data);
    failed += i32_compare_nmea("NMEA_gga_long",gga_long_data.lon_e7,115166666);
    failed += compare_status("NMEA_gga_long_status", NMEA_ParseLine(gga_line_long, &gga_long_data), NMEA_OK);
    failed += compare_status("NMEA_gga_long_wrong_numb",NMEA_ParseLine(gga_line_long_wrong_numb, &gga_long_data), NMEA_ERR_FORMAT);

    GpsData_t rmc_long_data  = {0};
    const char* rmc_line_long = "$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A";
    const char* rmc_line_long_wrong_numb = "$GPRMC,123519,A,4807.038,N,19031.000,E,022.4,084.4,230394,003.1,W*62";
    const char* rmc_line_long_letter_W = "$GPRMC,123519,A,4807.038,N,01131.000,W,022.4,084.4,230394,003.1,W*78";

    NMEA_ParseLine(rmc_line_long, &rmc_long_data);
    failed += compare_status("NMEA_rmc_long_status", NMEA_ParseLine(rmc_line_long, &rmc_long_data), NMEA_OK);
    failed += compare_status("NMEA_rmc_long_wrong_numb",NMEA_ParseLine(rmc_line_long_wrong_numb, &rmc_long_data), NMEA_ERR_FORMAT);
    failed += compare_status("NMEA_rmc_long_letter_W",NMEA_ParseLine(rmc_line_long_letter_W, &rmc_long_data), NMEA_OK);
    failed += i32_compare_nmea("NMEA_rmc_long_check_long_sum",rmc_long_data.lon_e7,-115166666);

    GpsData_t gga_satelits_data  = {0};
    const char* gga_satelits = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47";
    const char* gga_satelits_too_much_fix = "$GPGGA,123519,4807.038,N,01131.000,E,5,08,0.9,545.4,M,46.9,M,,*43";
    const char* gga_satelits_too_much_satelits = "$GPGGA,123519,4807.038,N,01131.000,E,1,100,0.9,545.4,M,46.9,M,,*7E";
    NMEA_ParseLine(gga_satelits,&gga_satelits_data);

    failed += compare_nmea("NMEA_gga_satelits_fix",gga_satelits_data.fix, 1);
    failed += compare_nmea("NMEA_gga_satelits_count",gga_satelits_data.satellites_count, 8);
    failed += compare_status("NMEA_gga_satelits_too_much_fix",NMEA_ParseLine(gga_satelits_too_much_fix,&gga_satelits_data), NMEA_ERR_FORMAT); 
    failed += compare_status("NMEA_gga_satelits_too_much_satelits",NMEA_ParseLine(gga_satelits_too_much_satelits,&gga_satelits_data), NMEA_ERR_FORMAT);

    GpsData_t gga_altitude_data  = {0};
    const char* gga_altitude = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47";
    const char* gga_altitude_2 = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.6,M,46.9,M,,*45";
    const char* gga_altitude_3 = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,-12.3,M,46.9,M,,*5A";
    const char* gga_altitude_4 = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,-12.6,M,46.9,M,,*5F";
    const char* gga_altitude_5 = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,5A5.6,M,46.9,M,,*30";

    NMEA_ParseLine(gga_altitude,&gga_altitude_data);
    failed += compare_nmea("NMEA_gga_altitude_545.4",gga_altitude_data.altitude_m, 545);
    NMEA_ParseLine(gga_altitude_2,&gga_altitude_data);
    failed += compare_nmea("NMEA_gga_altitude_545.6",gga_altitude_data.altitude_m, 546);
    NMEA_ParseLine(gga_altitude_3,&gga_altitude_data);
    failed += compare_nmea("NMEA_gga_altitude_-12.3",gga_altitude_data.altitude_m, -12);
    NMEA_ParseLine(gga_altitude_4,&gga_altitude_data);
    failed += compare_nmea("NMEA_gga_altitude_-12.6",gga_altitude_data.altitude_m, -13);
    failed += compare_status("NMEA_gga_altitude_5A5",NMEA_ParseLine(gga_altitude_5, &gga_altitude_data), NMEA_ERR_FORMAT);

    GpsData_t gga_altitude_neg_data = {0};
    const char* gga_altitude_neg_small = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,-0.6,M,46.9,M,,*6C";
    NMEA_ParseLine(gga_altitude_neg_small, &gga_altitude_neg_data);
    failed += compare_nmea("NMEA_gga_altitude_-0.6", gga_altitude_neg_data.altitude_m, -1);

    const char* gga_altitude_empty = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,,M,46.9,M,,*69";
    failed += compare_status("NMEA_gga_altitude_empty",NMEA_ParseLine(gga_altitude_empty, &gga_altitude_neg_data), NMEA_ERR_FORMAT);
   
   //   printf("time=%02u:%02u:%02u | lat_e7=%" PRId32 " | lon_e7=%" PRId32
   //     " | alt=%" PRId32 "m | fix=%d | sats=%u | speed=%.2f kn | course=%.1f deg\r\n",
   //     gga_satelits_data.time.hour,
   //     gga_satelits_data.time.min,
   //     gga_satelits_data.time.sec,
   //     gga_satelits_data.lat_e7,
   //     gga_satelits_data.lon_e7,
   //     gga_satelits_data.altitude_m,
   //     gga_satelits_data.fix ? 1 : 0,
   //     gga_satelits_data.satellites_count,
   //     gga_satelits_data.speed,
   //     gga_satelits_data.course);
   // printf("%02X\n", NMEA_Checksum(gga_altitude_2));
   // printf("%02X\n", NMEA_Checksum(gga_altitude_3));
   // printf("%02X\n", NMEA_Checksum(gga_altitude_5));
    return failed;
}