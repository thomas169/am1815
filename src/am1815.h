#ifndef AM1815_H
#define AM1815_H

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>

typedef unsigned char byte;
typedef signed char sbyte;

/* define bool, true or false is best non-wankey double include guard */
#ifndef true
#ifndef __cplusplus
typedef unsigned char bool;
#define true    1
#define false   0
#endif
#endif

/* I2C address */
#define AM1805_ADDR             0x69

/* Registers */
enum Am1815_Reg {
    AM1815_REG_HUNDRETH =  0x00,
    AM1815_REG_SECOND = 0x01,
    AM1815_REG_MINUTE = 0x02,
    AM1815_REG_HOUR = 0x03,
    AM1815_REG_DATE = 0x04,
    AM1815_REG_MONTH = 0x05,
    AM1815_REG_YEAR = 0x06,
    AM1815_REG_DAY = 0x07,
    AM1815_REG_HUNDRETH_ALARM = 0x08,
    AM1815_REG_SECOND_ALARM = 0x09,
    AM1815_REG_MINUTE_ALARM = 0x0A,
    AM1815_REG_HOUR_ALARM = 0x0B,
    AM1815_REG_DATE_ALARM = 0x0C,
    AM1815_REG_MONTH_ALARM = 0x0D,
    AM1815_REG_DAY_ALARM = 0x0E,
    AM1815_REG_TIMER = 0x11,
    AM1815_REG_ALARM_MASK = 0x12,
    AM1815_REG_WD_TIMER = 0x13,
    AM1815_REG_TRIM = 0x14,
    AM1815_REG_CONTROL1 = 0x10,
    AM1815_REG_CONTROL2 = 0x11,
    AM1815_REG_STATUS = 0x0F,
    /* RTC ID */
    AM1815_REG_ID0 = 0x28,
};

/* Masks */
#define TENTH_MASK              0xF0
#define HUNDRETH_MASK           0x0F
#define SECOND_MASK             0x7F
#define MINUTE_MASK             0x7F
#define HOUR_24_MASK            0x3F
#define HOUR_12_MASK            0x1F
#define AM_PM_MASK              0x20
#define DATE_MASK               0x3F
#define MONTH_MASK              0x1F
#define YEAR_MASK               0xFF
#define DAY_MASK                0x07

/* Control / Status Registers */

/* CONTROL1 bits */
#define ALARM_ENABLE_BIT        (1 << 0)  /* Alarm interrupt enable */
#define TIMER_ENABLE_BIT        (1 << 1)  /* Timer enable */

/* CONTROL2 bits */
#define OSC_ENABLE_BIT          (1 << 7)  /* Oscillator enable */
#define SQW_ENABLE_BIT          (1 << 6)  /* Square wave output enable */
#define SQW_FREQ_MASK           0x03      /* Frequency selection (2 LSBs) */

/* STATUS bits */
#define ALARM_FLAG_BIT          (1 << 0)  /* Alarm triggered */
#define TIMER_FLAG_BIT          (1 << 1)  /* Timer triggered */

/* Timer register */
#define TIMER_MASK              0xFF      /* 8-bit countdown timer */

#define POWER_FAIL_BIT          (1 << 7)  /* Example: power fail flag in STATUS_REGISTER */
#define BATTERY_LOW_BIT         (1 << 6)  /* Example: battery low flag in STATUS_REGISTER */

#define ALARM_MASK_SEC          (1 << 0)
#define ALARM_MASK_MIN          (1 << 1)
#define ALARM_MASK_HOUR         (1 << 2)
#define ALARM_MASK_DAY          (1 << 3)

#define WD_ENABLE_BIT           (1 << 3)  /* Watchdog enable bit in CONTROL1_REGISTER */
#define WD_FLAG_BIT             (1 << 3)  /* Watchdog triggered flag in STATUS_REGISTER */


#define OSC_ENABLE_BIT          (1 << 7)
#define SQW_ENABLE_BIT          (1 << 6)
#define SQW_FREQ_MASK           0x03

#define TRIM_MASK               0xFF

#define WD_TIMER_MASK           0xFF 

struct am1805_t;

typedef byte (*i2c_read_cb_t)(struct am1805_t *rtc, enum Am1815_Reg reg, byte *val);
typedef byte (*i2c_write_cb_t)(struct am1805_t *rtc, enum Am1815_Reg reg, byte val);

enum Am1815_Error {
    AM1815_ERROR_NO_ERROR = 0,
    AM1815_ERROR_IO_ERROR = 1,
};

typedef struct am1805_t {
    /* device handle from i2c_master_bus_add_device */
    void *dev_handle;  
    /* callbacks for I2C operations */
    i2c_read_cb_t i2c_read_cb;
    i2c_write_cb_t i2c_write_cb;
    /* some internal state */
    enum Am1815_Error err;
    byte addr;
    char timestr[32];
    char timestr_fmt[32];
} am1805_t;

/* Init */
void am1805_init(am1805_t *rtc, void* dev, i2c_read_cb_t read_cb, i2c_write_cb_t write_cb);

/* Single register read/write */
byte am1805_read_reg(am1805_t *rtc, enum Am1815_Reg reg);
void am1805_write_reg(am1805_t *rtc, enum Am1815_Reg reg, byte data);
byte am1805_get_data(am1805_t *rtc, enum Am1815_Reg reg, byte mask);

/* Datetime */
void am1805_set_datetime(am1805_t *rtc, const struct tm *t);
void am1805_get_datetime(am1805_t *rtc, struct tm *t);

/* Enable/Disable alarm */
void am1805_alarm_enable(am1805_t *rtc, bool enable);

/* Check if alarm triggered */
bool am1805_alarm_triggered(am1805_t *rtc);

/* Reset alarm flag */
void am1805_alarm_clear(am1805_t *rtc);

/* Set countdown timer (seconds) */
void am1805_set_timer(am1805_t *rtc, byte seconds);

/* Start/Stop timer */
void am1805_timer_start(am1805_t *rtc);
void am1805_timer_stop(am1805_t *rtc);

/* Check timer flag / if timer elapsed */
bool am1805_timer_triggered(am1805_t *rtc);
void am1805_timer_clear(am1805_t *rtc);

/* Read RTC chip ID */
byte am1805_get_id(am1805_t *rtc);

/* Control oscillator / square wave output */
void am1805_oscillator_enable(am1805_t *rtc, bool enable);
void am1805_square_wave_enable(am1805_t *rtc, bool enable, byte freq);

/* Convert struct tm <-> time_t */
time_t am1805_tm_to_time_t(const struct tm *t);
void am1805_time_t_to_tm(time_t ts, struct tm *t);

/* Alarm datetime get/set */
void am1805_get_alarm_datetime(am1805_t *rtc, struct tm *t);
void am1805_set_alarm_datetime(am1805_t *rtc, const struct tm *t);

/* Power / battery status */
bool am1805_is_power_fail(am1805_t *rtc);
bool am1805_is_battery_low(am1805_t *rtc);

/* Watchdog timer */
void am1805_watchdog_set(am1805_t *rtc, byte seconds);
void am1805_watchdog_start(am1805_t *rtc);
void am1805_watchdog_stop(am1805_t *rtc);
void am1805_watchdog_clear(am1805_t *rtc);
bool am1805_watchdog_triggered(am1805_t *rtc);

/* Oscillator trimming */
void am1805_trim_oscillator(am1805_t *rtc, sbyte trim);
sbyte am1805_read_trim(am1805_t *rtc);

/* Alarm mask control */
void am1805_alarm_mask(am1805_t *rtc, bool sec, bool min, bool hour, bool day);

/* Hundredths of a second */
byte am1805_get_hundredths(am1805_t *rtc);
void am1805_set_hundredths(am1805_t *rtc, byte val);

char* am1805_get_timestr(am1805_t *rtc);

#ifdef __cplusplus
}
#endif

#endif