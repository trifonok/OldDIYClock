#include "holidays.h"
#include "sys.h"
#include "rtc.h"
#include "display.h"

	/*
	 � = \xFD
	*/
	
bit holiday = 0; 

code char hd_01_01[] = "New Year!!!";
code char hd_01_07[] = "Christmas";
code char hd_02_14[] = "Valentine's Day";
code char hd_03_08[] = "International Women's Day";

code char hd_256_day[] = "Programmer's Day";
code char hd_08_beerday[] = "International Beer Day";

HOLIDAY code holidays[] = {
		hAN( 1, 1, hd_01_01 ),
		hAN( 1, 7, hd_01_07 ),
		hAN( 2, 14, hd_02_14 ),
		hAN( 3, 8, hd_03_08 ),
		hADN( 256, hd_256_day ),
		hAWN( 8, W1, FRY, hd_08_beerday ),
};

uint8_t wdays[5];

void checkWeekDays(void)
{
	uint8_t i, t;
	int8_t w = rtc.wday;

	for( i = 0; i < 5; i++ ) {
		wdays[i] = 0;
	}
	w = rtc.date;
	while( w > 7 ) {
		w -=7;
	}
	t = rtcDaysInMonth();
	for( i = 0; (( i < 5 ) && ( w <= t )); i++, w+=7 ) {
		wdays[i] = w;
	}

	return;
}

bit checkLastWeek(void)
{
	if( wdays[W5] == 0 ) {
		if( wdays[W4] == rtc.date )
			return 1;
	}
	else {
		if( wdays[W5] == rtc.date )
			return 1;
	}

	return 0;
}

bit checkWeekDay(uint8_t weekly)
{
		return wdays[weekly] == rtc.date;
}

void checkHolidays(void)
{
	uint8_t i;

	holiday = 0;
	render_buffer_size = 0;

	checkWeekDays();

	for(i=0; (i < ELEMENTS(holidays)) && (holiday == 0); i++) {
		switch(( holidays[i].month & 0xF0) >> 4) {
			case 0: {
				if((holidays[i].day == rtc.date) && ((holidays[i].month & 0x0F) == rtc.month)) {
					holiday = 1;
					renderHoliday(holidays[i].length, holidays[i].ptr);
					break;
				}
				break;
			}
			case 1:
			case 2:
			case 3:
			case 4:
			case 5: {
				if(((holidays[i].month & 0x0F) == rtc.month)&&(rtc.wday == holidays[i].day)&&checkWeekDay((( holidays[i].month & 0x70) >> 4)-1)) {
					holiday = 1;
					renderHoliday(holidays[i].length, holidays[i].ptr);
				}
				break;
			}
			case 6: {
				if(rtcYearDay()==((((uint16_t)holidays[i].month & 0x01) << 8) | holidays[i].day)) {
					holiday = 1;
					renderHoliday(holidays[i].length, holidays[i].ptr);
				}
				break;
			}
			case 7: {
				if(((holidays[i].month & 0x0F) == rtc.month)&&(rtc.wday == holidays[i].day)&&checkLastWeek()) {
					holiday = 1;
					renderHoliday(holidays[i].length, holidays[i].ptr);
				}
				break;
			}
			default: {
				holiday = 0;
				render_buffer_size = 0;
			}
		}
	}

	return;
}