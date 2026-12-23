/*
 * history_page.c - Clock
 */

#include <stdio.h>
#include "history_page.h"
#include "font5x7.h"
#include "fault.h"
#include "weather_settings_page.h"
#include "services/history_service.h"
#include "services/settings_service.h"
#include "views/weather_view.h"

#define TITLE_Y         2U
#define GRAPH_TOP       14
#define GRAPH_BOTTOM    46
#define GRAPH_RIGHT     123U    // the newest sample, one pixel per sample
#define AXIS_Y          49U
#define TICK_HOURS      6U
#define RANGE_Y         55U

#define SPAN_MIN        10      // 1.0: noise must not fill the whole graph
#define NO_VALUE        INT32_MIN

_Static_assert(HISTORY_SIZE <= GRAPH_RIGHT, "the graph must fit on the screen");

typedef struct {
    int32_t min;
    int32_t max;
} Range;

static void HistoryPage_Draw(Canvas *canvas);
static void HistoryPage_Select(void);
static uint32_t HistoryPage_Load(void);
static Range HistoryPage_FindRange(void);
static void HistoryPage_DrawGraph(Canvas *canvas, Range range);
static void HistoryPage_DrawAxis(Canvas *canvas);
static void HistoryPage_DrawRange(Canvas *canvas, Range range);

const Page historyPage = {
    .draw = HistoryPage_Draw,
    .primaryAction = HistoryPage_Select,
    .secondaryAction = WeatherSettingsPage_Open,
};

static bool showPressure = true;
static int32_t values[HISTORY_SIZE];    // tenths, 0 is the newest

static void HistoryPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    const char *title = showPressure ? "PRESSURE 24H" : "TEMPERATURE 24H";

    Canvas_DrawStringCentered(canvas, TITLE_Y, title, 1U);
    HistoryPage_DrawAxis(canvas);

    if (HistoryPage_Load() == 0U) {
        Canvas_DrawStringCentered(canvas, 28U, "NO DATA YET", 1U);
        return;
    }

    Range range = HistoryPage_FindRange();

    HistoryPage_DrawGraph(canvas, range);
    HistoryPage_DrawRange(canvas, range);
}

static void HistoryPage_Select(void)
{
    showPressure = !showPressure;
}

static uint32_t HistoryPage_Load(void)
{
    const Settings *settings = SettingsService_Get();
    uint32_t count = 0U;

    for (uint32_t age = 0U; age < HISTORY_SIZE; age++) {
        const Bmp280Data *sample = HistoryService_Get(age);

        if (sample == NULL) {
            values[age] = NO_VALUE;
            continue;
        }

        values[age] = showPressure ? WeatherView_Pressure(sample, settings)
                                   : WeatherView_Temperature(sample);
        count++;
    }

    return count;
}

static Range HistoryPage_FindRange(void)
{
    Range range = { .min = INT32_MAX, .max = INT32_MIN };

    for (uint32_t age = 0U; age < HISTORY_SIZE; age++) {
        if (values[age] == NO_VALUE) {
            continue;
        }

        if (values[age] < range.min) {
            range.min = values[age];
        }

        if (values[age] > range.max) {
            range.max = values[age];
        }
    }

    return range;
}

// Each column goes from its own value to the previous one, so the line has no holes
static void HistoryPage_DrawGraph(Canvas *canvas, Range range)
{
    int32_t span = range.max - range.min;
    int32_t bottom = range.min;

    if (span < SPAN_MIN) {
        bottom -= (SPAN_MIN - span) / 2;
        span = SPAN_MIN;
    }

    int32_t previousY = 0;
    bool hasPrevious = false;

    for (uint32_t age = 0U; age < HISTORY_SIZE; age++) {
        if (values[age] == NO_VALUE) {
            hasPrevious = false;
            continue;
        }

        int32_t y = GRAPH_BOTTOM - (values[age] - bottom) * (GRAPH_BOTTOM - GRAPH_TOP) / span;

        if (!hasPrevious) {
            previousY = y;
        }

        int32_t lineTop = y < previousY ? y : previousY;
        int32_t lineBottom = y < previousY ? previousY : y;

        for (int32_t lineY = lineTop; lineY <= lineBottom; lineY++) {
            Canvas_SetPixel(canvas, (uint8_t)(GRAPH_RIGHT - age), (uint8_t)lineY, true);
        }

        previousY = y;
        hasPrevious = true;
    }
}

static void HistoryPage_DrawAxis(Canvas *canvas)
{
    uint32_t tickStep = TICK_HOURS * HISTORY_SAMPLES_PER_HOUR;

    Canvas_DrawHLine(canvas, GRAPH_RIGHT - HISTORY_SIZE, AXIS_Y, HISTORY_SIZE + 1U);

    for (uint32_t age = 0U; age <= HISTORY_SIZE; age += tickStep) {
        Canvas_SetPixel(canvas, (uint8_t)(GRAPH_RIGHT - age), AXIS_Y + 1U, true);
        Canvas_SetPixel(canvas, (uint8_t)(GRAPH_RIGHT - age), AXIS_Y + 2U, true);
    }
}

static void HistoryPage_DrawRange(Canvas *canvas, Range range)
{
    char min[16];
    char max[16];
    char text[40];
    const char *unit = showPressure ? WeatherView_PressureUnit(SettingsService_Get())
                                    : FONT5X7_DEGREE "C";

    WeatherView_FormatTenths(min, sizeof(min), range.min);
    WeatherView_FormatTenths(max, sizeof(max), range.max);
    snprintf(text, sizeof(text), "%s..%s %s", min, max, unit);

    Canvas_DrawStringCentered(canvas, RANGE_Y, text, 1U);
}
