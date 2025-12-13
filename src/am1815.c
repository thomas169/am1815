#include "am1815.h"

/* deal with use or not of time.h we need a strftime implamentation mostly as 
 * the header has alrady dealth with the struct tm issues */
#ifdef HAS_TIMESTR
#ifdef USE_TIME_H
#define STRFTIME strftime
#else
#define WRITE2(dst, val) \
    do { \
        (dst)[0] = '0' + ((val) / 10); \
        (dst)[1] = '0' + ((val) % 10); \
    } while(0)

/* be careful if you wanna change the DIY strftime implamentation */
static int STRFTIME(char *s, int max, const char *fmt, const am1815_tm *t) {
    int i;
    (void) max;
    (void) fmt;
    // write 4-digit year
    s[0] = '0' + ((t->tm_year + 1900) / 1000);
    s[1] = '0' + ((t->tm_year  / 100) % 10);
    s[2] = '0' + ((t->tm_year  / 10) % 10);
    s[3] = '0' + (t->tm_year  % 10);
    s[4] = '-';
    WRITE2(s+5, t->tm_mon + 1);  // month
    s[7] = '-';
    WRITE2(s+8, t->tm_mday);     // day
    s[10] = ' ';
    WRITE2(s+11, t->tm_hour);    // hour
    s[13] = ':';
    WRITE2(s+14, t->tm_min);     // minute
    s[16] = ':';
    WRITE2(s+17, t->tm_sec);     // second
    s[19] = '\0';
    return 19;
}
#endif
#define DEFAULT_TIME_FORMAT "%Y-%m-%d %H:%M:%S"  
#endif


#define CALL_ERROR_CB(dev) if ((dev)->error_cb) (dev)->error_cb(dev)

#define FIELD_REG(f)      (((f) >> FIELD_REG_SHIFT) & 0xFF)
#define FIELD_LSB(f)      (((f) >> FIELD_LSB_SHIFT) & 0x07)
#define FIELD_SIZE(f)     ((((f) >> FIELD_SIZE_SHIFT) & 0x07) + 1)
#define FIELD_ACC(f)      (((f) >> FIELD_ACC_SHIFT) & 0x03)

#define FIELD_MASK(f)     ((BIT(FIELD_SIZE(f)) - 1) << FIELD_LSB(f))
#define FIELD_VAL_MASK(f) (BIT(FIELD_SIZE(f)) - 1)

/* internal use only with statics */
typedef enum Time_Or_Alarm {
    IS_TIME = 0,
    IS_ALARM = 1
} time_or_alarm_t;

#define ALARM_OFFSET (AM1815_REG_HUNDRETH_ALARM - AM1815_REG_HUNDRETH)

/* Convert RTC BCD <-> decimal  */
static byte bcd_to_dec(byte val);
static byte dec_to_bcd(byte val);
static bool am1815_ok(am1815_t *rtc);

/* Avoid having lots of similar functions for time & alarm */
static void _am1805_get_datetime(am1815_t *rtc, am1815_tm *t, time_or_alarm_t toa);
static void _am1805_set_datetime(am1815_t *rtc, const am1815_tm *t, time_or_alarm_t toa);

/* just to avoid string.h for 1 fcn */
#ifdef HAS_TIMESTR
static char* am_strncpy(char *dst, const char *src, int size);

static char* am_strncpy(char *dst, const char *src, int size) 
{
    int i;
    if (size <= 0)
        return dst;
    for (i = 0; i < size - 1 && src[i] != '\0'; i++) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
    return dst;
}
#endif

/* Convert BCD to decimal */
static byte bcd_to_dec(byte val)
{
    return ((val >> 4) * 10) + (val & 0x0F);
}

/* Convert decimal to BCD */
static byte dec_to_bcd(byte val)
{
    return ((val / 10) << 4) | (val % 10);
}

static bool am1815_ok(am1815_t *rtc) {
    return rtc->err == AM1815_ERROR_NO_ERROR;
}

static void _am1805_get_datetime(am1815_t *rtc, am1815_tm *t, time_or_alarm_t toa)
{
    int offset = (toa == IS_TIME) ? 0 : ALARM_OFFSET;
    
    t->tm_sec = bcd_to_dec(am1805_read_reg(rtc, offset + AM1815_REG_SECOND) & SECOND_MASK);
    t->tm_min = bcd_to_dec(am1805_read_reg(rtc, offset + AM1815_REG_MINUTE) & MINUTE_MASK);
    t->tm_hour = bcd_to_dec(am1805_read_reg(rtc, offset + AM1815_REG_HOUR) & HOUR_24_MASK);
    t->tm_mday = am1805_read_reg(rtc, offset + AM1815_REG_DATE) & DAY_MASK;
    t->tm_mon = (am1805_read_reg(rtc, offset + AM1815_REG_MONTH) & MONTH_MASK) - 1;
    /* return current year, could be misleading tho when IS_ALARM */
    t->tm_year = (am1805_read_reg(rtc, AM1815_REG_YEAR) & YEAR_MASK) + 100;
    t->tm_wday = am1805_read_reg(rtc, offset + AM1815_REG_DAY) & DAY_MASK;
    t->tm_yday = 0; /* optional, can compute later with mktime() */
    t->tm_isdst = 0;/* assume no daylight saving */
}

static void _am1805_set_datetime(am1815_t *rtc, const am1815_tm *t, time_or_alarm_t toa)
{
    int offset = (toa == IS_TIME) ? 0 : ALARM_OFFSET;
    
    am1805_write_reg(rtc, offset + AM1815_REG_SECOND, (t->tm_sec) & SECOND_MASK);
    am1805_write_reg(rtc, offset + AM1815_REG_MINUTE, (t->tm_min) & MINUTE_MASK);
    am1805_write_reg(rtc, offset + AM1815_REG_HOUR, (t->tm_hour) & HOUR_24_MASK);
    am1805_write_reg(rtc, offset + AM1815_REG_DATE, (t->tm_mday) & DATE_MASK);
    am1805_write_reg(rtc, offset + AM1815_REG_MONTH, (t->tm_mon + 1) & MONTH_MASK);  /* 1-12 */
    am1805_write_reg(rtc, offset + AM1815_REG_DAY, (t->tm_wday) & DAY_MASK);  
    if (toa == IS_TIME) {
        am1805_write_reg(rtc, AM1815_REG_YEAR, (t->tm_year % 100) & YEAR_MASK); /* must be this year */
    }
}

/* main api functions are:
 *      am1805_init()           -> assings cllbacks & members
 *      am1805_read_field()     -> am1805_read_reg(), masks/shifts
 *      am1805_write_field()    -> am1805_read_reg(), masks/shifts, am1805_write_reg()
 *      am1805_read_reg()       -> uses read callback
 *      am1805_write_reg()      -> used write callback
 *      am1805_get_timestr()    -> get time as a nice string
 * Rest are just helpers. _am1805_Xet_datetime() is an internal helper that
 * deals with "struct tm i.e. am1815_tm" vals and the multiple regs needed.
 */

void am1805_init(am1815_t *rtc, void *dev, am1815_read_cb_t r_cb, am1815_write_cb_t w_cb, am1815_error_cb_t e_cb)
{
    rtc->dev = dev;
    rtc->i2c_read_cb = r_cb;
    rtc->i2c_write_cb = w_cb;
    rtc->error_cb = e_cb;
    rtc->err = AM1815_ERROR_NO_ERROR;
    rtc->addr = AM1815_ADDR_69X;
#ifdef HAS_TIMESTR
#ifdef USE_TIME_H
    am_strncpy(rtc->timestr_fmt, DEFAULT_TIME_FORMAT, TIMESTR_FMT_SIZE);
#endif
#endif
    /* you may now wish to clear the oscilator failure flag thats set on startup
     * via a AM1815_FIELD_OSCSTAT_OF field write of 0 but rtc may already be 
     * running when this fcn called so we dont do it here */
}

byte am1805_read_field(am1815_t *rtc, am1815_field field) 
{
    byte val = am1805_read_reg(rtc, FIELD_REG(field));
    return (am1805_read_reg(rtc, FIELD_REG(field)) >> FIELD_LSB(field)) & FIELD_VAL_MASK(field);
}

void am1805_write_field(am1815_t *rtc, am1815_field field, byte val) 
{
    byte raw;

    /* Reject writes to RO fields */
    if (FIELD_ACC(field) == RO) {
        rtc->err = AM1815_ERROR_WRITE_NOT_WRITEABLE;
        return;
    }

    /* Validate input range */
    if (val > FIELD_VAL_MASK(field)) {
        rtc->err = AM1815_ERROR_WRITE_INVALID_VALUE;
        return;
    }

    raw = am1805_read_reg(rtc, FIELD_REG(field));
    raw &= ~FIELD_MASK(field);
    raw |= (val << FIELD_LSB(field)) & FIELD_MASK(field);
    am1805_write_reg(rtc, FIELD_REG(field), raw);
}

byte am1805_read_reg(am1815_t *rtc, am1815_reg reg)
{
    byte val = 0;
    if (!rtc->i2c_read_cb) {
        rtc->err |= AM1815_ERROR_NO_CALLBACK;
        return 0;
    }
    if (rtc->i2c_read_cb(rtc, reg, &val)) {
        rtc->err |= AM1815_ERROR_IO_ERROR;
        CALL_ERROR_CB(rtc);
    }
    return val;
}

void am1805_write_reg(am1815_t *rtc, am1815_reg reg, byte data)
{
    if (!rtc->i2c_write_cb) {
        rtc->err = AM1815_ERROR_NO_CALLBACK;
        return;
    }
    if (rtc->i2c_write_cb(rtc, reg, data)) {
        rtc->err |= AM1815_ERROR_IO_ERROR;
        CALL_ERROR_CB(rtc);
    }
}

#ifdef HAS_TIMESTR
char* am1805_get_timestr(am1815_t *rtc) {
    am1815_tm t_now;
    am1805_get_datetime(rtc, &t_now);
#ifdef USE_TIME_H
    STRFTIME(rtc->timestr, TIMESTR_SIZE, rtc->timestr_fmt, &t_now);
#else
    STRFTIME(rtc->timestr, 0, 0, &t_now);
#endif
    return rtc->timestr;
}
#endif

/* DATETIME GET/SET */
INLINE void am1805_get_datetime(am1815_t *rtc, am1815_tm *t)
{
    _am1805_get_datetime(rtc, t, IS_TIME);
}

INLINE void am1805_get_alarm_datetime(am1815_t *rtc, am1815_tm *t)
{
    _am1805_get_datetime(rtc, t, IS_ALARM);  
}

INLINE void am1805_set_datetime(am1815_t *rtc, const am1815_tm *t)
{
    _am1805_set_datetime(rtc, t, IS_TIME);
}

INLINE void am1805_set_alarm_datetime(am1815_t *rtc, const am1815_tm *t)
{
    _am1805_set_datetime(rtc, t, IS_ALARM);
}

INLINE void am1805_alarm_enable(am1815_t *rtc, bool enable)
{
    am1805_write_field(rtc, AM1815_FIELD_INTMASK_AIE, enable);
}

INLINE bool am1805_alarm_triggered(am1815_t *rtc)
{
    return am1805_read_field(rtc, AM1815_FIELD_STATUS_ALM);
}

INLINE void am1805_alarm_clear(am1815_t *rtc)
{
    am1805_write_field(rtc, AM1815_FIELD_STATUS_ALM, 0);
}

/* TIMER */
INLINE void am1805_set_timer(am1815_t *rtc, byte seconds)
{
    am1805_write_field(rtc, AM1815_FIELD_TIMER_COUNT, seconds);
}

INLINE void am1815_timer_start(am1815_t *rtc)
{
    am1805_write_field(rtc, AM1815_FIELD_TIMER_TE, 1);
}

INLINE void am1815_timer_stop(am1815_t *rtc)
{
    am1805_write_field(rtc, AM1815_FIELD_TIMER_TE, 0);
}

INLINE bool am1815_timer_triggered(am1815_t *rtc)
{
    return am1805_read_field(rtc, AM1815_FIELD_STATUS_TIM);
}

INLINE void am1815_timer_clear(am1815_t *rtc)
{
    am1805_write_field(rtc, AM1815_FIELD_STATUS_TIM, 0);
}


/* CHIP ID */
INLINE byte am1805_get_id(am1815_t *rtc)
{
    return am1805_read_field(rtc, AM1815_FIELD_ID0);
}

/* OSCILLATOR / SQUARE WAVE */
INLINE void am1805_oscillator_enable(am1815_t *rtc, bool enable)
{
    am1805_write_field(rtc, AM1815_FIELD_OSCCTRL_OSEL, enable);
}

INLINE void am1805_square_wave_enable(am1815_t *rtc, bool enable, byte freq)
{
    freq = (freq > 7) ? 7 : freq;
    am1805_write_field(rtc, AM1815_FIELD_SQW_SQWE, enable);
    if (enable) {
        am1805_write_field(rtc, AM1815_FIELD_SQW_SQFS, freq);
    }
}

INLINE bool am1805_is_power_fail(am1815_t *rtc)
{
    return am1805_read_field(rtc, AM1815_FIELD_STATUS_BL);   
    /* Battery Low / power fail */
}

INLINE bool am1805_is_battery_low(am1815_t *rtc)
{
    return am1805_read_field(rtc, AM1815_FIELD_ASTAT_BMIN);  
}

INLINE void am1805_watchdog_set(am1815_t *rtc, byte seconds)
{
    am1805_write_reg(rtc, AM1815_REG_WD_TIMER, seconds);
}

INLINE void am1805_watchdog_start(am1815_t *rtc)
{
    am1805_write_field(rtc, AM1815_FIELD_WDT_WDS, 1);
}

INLINE void am1805_watchdog_stop(am1815_t *rtc)
{
    am1805_write_field(rtc, AM1815_FIELD_WDT_WDS, 0);
}

INLINE void am1805_watchdog_clear(am1815_t *rtc)
{
    am1805_write_field(rtc, AM1815_FIELD_STATUS_WDT, 0);
}

INLINE bool am1805_watchdog_triggered(am1815_t *rtc)
{
    return am1805_read_field(rtc, AM1815_FIELD_STATUS_WDT);
}

INLINE void am1815_trim_oscillator(am1815_t *rtc, sbyte trim)
{
    /* trim in two's complement, usually ±31 */
    am1805_write_reg(rtc, AM1815_REG_CAL_XT, trim & TRIM_MASK);
}

INLINE byte am1805_get_hundredths(am1815_t *rtc)
{
    byte raw, tens, ones;
    
    raw = am1805_read_reg(rtc, AM1815_REG_HUNDRETH); 
    tens = (raw >> FIELD_LSB(AM1815_FIELD_HUNDREDTHS_TENS))
            & FIELD_VAL_MASK(AM1815_FIELD_HUNDREDTHS_TENS);
    ones = (raw >> FIELD_LSB(AM1815_FIELD_HUNDREDTHS_ONES))
            & FIELD_VAL_MASK(AM1815_FIELD_HUNDREDTHS_ONES);

    return tens * 10 + ones;
}

INLINE void am1805_set_hundredths(am1815_t *rtc, byte val)
{
    byte raw;

    val = (val > 99) ? 99 : val;

    raw = ((val / 10) << FIELD_LSB(AM1815_FIELD_HUNDREDTHS_TENS)) |
          ((val % 10) << FIELD_LSB(AM1815_FIELD_HUNDREDTHS_ONES));

    am1805_write_reg(rtc, AM1815_REG_HUNDRETH, raw);
}

INLINE sbyte am1805_read_trim(am1815_t *rtc)
{
    return (sbyte)(am1805_read_reg(rtc, AM1815_REG_CAL_XT) & TRIM_MASK);
}

