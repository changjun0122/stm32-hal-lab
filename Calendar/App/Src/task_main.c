#include "task_main.h"
#include <stdbool.h>

#define CURSOR_FLASH_INTERVAL 500

char weeks[7][10] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

typedef enum{
	CalendarState_Normal,
	CalendarState_Setting
}CalendarState;

typedef enum {Year, Month, Day, Hour, Minute, Second} SettingState;

typedef struct {uint8_t x1; uint8_t y1; uint8_t x2; uint8_t y2;} CursorPosition;

CursorPosition cursorPositions[6] = {
		{24 + 0 * 8, 17, 24 + 4 * 8, 17},
		{24 + 5 * 8, 17, 24 + 7 * 8, 17},
		{24 + 8 * 8, 17, 24 + 10 * 8, 17},
		{16 + 0 * 12, 45, 16 + 2 * 12, 45},
		{16 + 3 * 12, 45, 16 + 5 * 12, 45},
		{16 + 6 * 12, 45, 16 + 8 * 12, 45},
};

static CalendarState calendarState = CalendarState_Normal;
static SettingState settingState = Year;
static struct tm settingTime;
static bool dirty = true; // 画面需要重绘标志，初值 true 保证开机画第一帧

void changeSetting(int delta)
{
	if (calendarState != CalendarState_Setting)
		return;

	switch (settingState)
	{
	case Year:
		settingTime.tm_year += delta;
		if (settingTime.tm_year < 70)  settingTime.tm_year = 70;
		if (settingTime.tm_year > 137) settingTime.tm_year = 137;
		break;
	case Month:
		settingTime.tm_mon = (settingTime.tm_mon + delta + 12) % 12;
		break;
	case Day:
		settingTime.tm_mday = 1 + (settingTime.tm_mday - 1 + delta + 31) % 31;
		break;
	case Hour:
		settingTime.tm_hour = (settingTime.tm_hour + delta + 24) % 24;
		break;
	case Minute:
		settingTime.tm_min = (settingTime.tm_min + delta + 60) % 60;
		break;
	case Second:
		settingTime.tm_sec = (settingTime.tm_sec + delta + 60) % 60;
		break;
	}
	dirty = true;
}

void onKnobForward()
{
	changeSetting(+1);
}

void onKnobBackward()
{
	changeSetting(-1);
}

void onKnobPressed()
{
	if(calendarState == CalendarState_Normal)
	{
		settingTime = *KK_RTC_GetTime();
		settingState = Year;
		calendarState = CalendarState_Setting;
	}
	else
	{
		if(settingState == Second)
		{
			KK_RTC_SetTime(&settingTime);
			calendarState = CalendarState_Normal;
		}
		else
		{
			settingState++;
		}
	}
	dirty = true;
}

void showTime(struct tm* time)
{
	char str[30];
	snprintf(str, sizeof(str), "%d-%02d-%02d", time->tm_year + 1900, time->tm_mon + 1, time->tm_mday);
	OLED_PrintASCIIString(24, 0, str, &afont16x8, OLED_COLOR_NORMAL);

	snprintf(str, sizeof(str), "%02d:%02d:%02d", time->tm_hour, time->tm_min, time->tm_sec);
	OLED_PrintASCIIString(16, 20, str, &afont24x12, OLED_COLOR_NORMAL);

	char* week = weeks[time->tm_wday];
	uint8_t x_week = (128 - (strlen(week) * 8)) / 2;
	OLED_PrintASCIIString(x_week, 48, week, &afont16x8, OLED_COLOR_NORMAL);
}

void showCursor()
{
	// 相位每 500ms 在 0/1 之间翻转：0=灭 1=亮
	if ((HAL_GetTick() / CURSOR_FLASH_INTERVAL) % 2 == 0)
		return;

	CursorPosition position = cursorPositions[settingState];
	OLED_DrawLine(position.x1, position.y1, position.x2, position.y2, OLED_COLOR_NORMAL);
}

//用于为主任务的相关资源进行初始化
void MainTaskInit()
{
	HAL_Delay(20);
	OLED_Init();
	KK_RTC_Init();
	Knob_Init();
	Knob_SetForwardCallback(onKnobForward);
	Knob_SetBackwardCallback(onKnobBackward);
	Knob_SetPressedCallback(onKnobPressed);
}

void MainTask()
{
	Knob_Loop();

	if (calendarState == CalendarState_Normal)
	{
		struct tm* now = KK_RTC_GetTime();
		static int lastSec = -1;
		if (now->tm_sec != lastSec)
		{
			lastSec = now->tm_sec;
			dirty = true;
		}
		if (!dirty)
			return;
		dirty = false;
		OLED_NewFrame();
		showTime(now);
	}
	else
	{
		static uint32_t lastPhase = 0;
		uint32_t phase = (HAL_GetTick() / CURSOR_FLASH_INTERVAL) % 2;
		if (phase != lastPhase)
		{
			lastPhase = phase;
			dirty = true;
		}
		if (!dirty)
			return;
		dirty = false;
		OLED_NewFrame();
		showTime(&settingTime);
		showCursor();
	}
	OLED_ShowFrame();
}
