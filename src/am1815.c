#include "am1815.h"

/* Convert RTC BCD -> decimal (if your RTC uses BCD) */
static byte bcd_to_dec(byte val);
static byte dec_to_bcd(byte val);
static void am1805_get_datetime_internal(am1805_t *rtc, struct tm *t, bool is_alarm);
static void am1805_set_datetime_internal(am1805_t *rtc, const struct tm *t, bool is_alarm);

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

static void am1805_get_datetime_internal(am1805_t *rtc, struct tm *t, bool is_alarm) {
    int offset;

    if (is_alarm)
        offset = AM1815_REG_HUNDRETH_ALARM - AM1815_REG_HUNDRETH;
    else 
        offset = 0;

    offset = 0;
    t->tm_sec = bcd_to_dec(am1805_get_data(rtc, offset + AM1815_REG_SECOND, SECOND_MASK));
    t->tm_min = bcd_to_dec(am1805_get_data(rtc, offset + AM1815_REG_MINUTE, MINUTE_MASK));
    t->tm_hour = bcd_to_dec(am1805_get_data(rtc, offset + AM1815_REG_HOUR, HOUR_24_MASK));
    t->tm_mday = am1805_get_data(rtc, offset + AM1815_REG_DATE, DAY_MASK);
    t->tm_mon = am1805_get_data(rtc, offset + AM1815_REG_MONTH, MONTH_MASK) - 1;
    t->tm_year = am1805_get_data(rtc, offset + AM1815_REG_YEAR, YEAR_MASK) + 100;
    t->tm_wday = am1805_get_data(rtc, offset + AM1815_REG_DAY, DAY_MASK);
    t->tm_yday = 0; /* optional, can compute later with mktime() */
    t->tm_isdst = 0;/* assume no daylight saving    */
}

static void am1805_set_datetime_internal(am1805_t *rtc, const struct tm *t, bool is_alarm)
{
    int offset;
    if (is_alarm)
        offset = AM1815_REG_HUNDRETH_ALARM - AM1815_REG_HUNDRETH;
    else 
        offset = 0;

    offset = 0;
    am1805_write_reg(rtc, offset + AM1815_REG_YEAR, (t->tm_year % 100) & YEAR_MASK); /* last 2 digits */
    am1805_write_reg(rtc, offset + AM1815_REG_MONTH, (t->tm_mon + 1) & MONTH_MASK);  /* 1-12 */
    am1805_write_reg(rtc, offset + AM1815_REG_DATE, (t->tm_mday) & DATE_MASK);
    am1805_write_reg(rtc, offset + AM1815_REG_HOUR, (t->tm_wday + 1) & DAY_MASK);   /* 1-7 ? */
    am1805_write_reg(rtc, offset + AM1815_REG_HOUR, (t->tm_hour) & HOUR_24_MASK);
    am1805_write_reg(rtc, offset + AM1815_REG_MINUTE, (t->tm_min) & MINUTE_MASK);
    am1805_write_reg(rtc, offset + AM1815_REG_SECOND, (t->tm_sec) & SECOND_MASK);
}


/* INIT */
void am1805_init(am1805_t *rtc, void *dev, i2c_read_cb_t r_cb, i2c_write_cb_t w_cb)
{
    int i;
    rtc->dev_handle = dev;
    rtc->i2c_read_cb = r_cb;
    rtc->i2c_write_cb = w_cb;
    rtc->err = AM1815_ERROR_NO_ERROR;
    rtc->addr = AM1805_ADDR;
    char* src = "%Y-%m-%d %H:%M:%S";
    for (i = 0; i < sizeof(rtc->timestr_fmt) - 1 && src[i] != '\0'; i++) {
        rtc->timestr_fmt[i] = src[i];
    }
    rtc->timestr_fmt[i] = '\0';  /* null-terminate */
}

/* READ/WRITE REGISTERS */
byte am1805_get_data(am1805_t *rtc, enum Am1815_Reg reg, byte mask) {
    return (am1805_read_reg(rtc, reg) & mask);
}

byte am1805_read_reg(am1805_t *rtc, enum Am1815_Reg reg)
{
    byte val;
    val = 0;
    if (rtc->i2c_read_cb)
        rtc->i2c_read_cb(rtc, reg, &val);
    return val;
}

void am1805_write_reg(am1805_t *rtc, enum Am1815_Reg reg, byte data)
{
    if (rtc->i2c_write_cb)
        rtc->i2c_write_cb(rtc, reg, data);
}

/* DATETIME GET/SET */
void am1805_get_datetime(am1805_t *rtc, struct tm *t)
{
    am1805_get_datetime_internal(rtc, t, 0);
}

void am1805_get_alarm_datetime(am1805_t *rtc, struct tm *t)
{
    am1805_get_datetime_internal(rtc, t, 1);  
}

void am1805_set_datetime(am1805_t *rtc, const struct tm *t)
{
    am1805_set_datetime_internal(rtc, t, 0);
}

void am1805_set_alarm_datetime(am1805_t *rtc, const struct tm *t)
{
    am1805_set_datetime_internal(rtc, t, 1);
}

void am1805_alarm_enable(am1805_t *rtc, bool enable)
{
    byte ctrl;
    ctrl = am1805_read_reg(rtc, AM1815_REG_CONTROL1);
    if(enable)
        ctrl |= ALARM_ENABLE_BIT;
    else
        ctrl &= ~ALARM_ENABLE_BIT;
    am1805_write_reg(rtc, AM1815_REG_CONTROL1, ctrl);
}

bool am1805_alarm_triggered(am1805_t *rtc)
{
    byte stat;
    stat = am1805_read_reg(rtc, AM1815_REG_STATUS);
    return (stat & ALARM_FLAG_BIT) != 0;
}

void am1805_alarm_clear(am1805_t *rtc)
{
    byte stat;
    stat = am1805_read_reg(rtc, AM1815_REG_STATUS);
    stat &= ~ALARM_FLAG_BIT;
    am1805_write_reg(rtc, AM1815_REG_STATUS, stat);
}

/* TIMER */
void am1805_set_timer(am1805_t *rtc, byte seconds)
{
    am1805_write_reg(rtc, AM1815_REG_TIMER, seconds & TIMER_MASK);
}

void am1805_timer_start(am1805_t *rtc)
{
    byte ctrl;
    ctrl = am1805_read_reg(rtc, AM1815_REG_CONTROL1);
    ctrl |= TIMER_ENABLE_BIT;
    am1805_write_reg(rtc, AM1815_REG_CONTROL1, ctrl);
}

void am1805_timer_stop(am1805_t *rtc)
{
    byte ctrl;
    ctrl = am1805_read_reg(rtc, AM1815_REG_CONTROL1);
    ctrl &= ~TIMER_ENABLE_BIT;
    am1805_write_reg(rtc, AM1815_REG_CONTROL1, ctrl);
}

bool am1805_timer_triggered(am1805_t *rtc)
{
    byte stat;
    stat = am1805_read_reg(rtc, AM1815_REG_STATUS);
    return (stat & TIMER_FLAG_BIT) != 0;
}

void am1805_timer_clear(am1805_t *rtc)
{
    byte stat;
    stat = am1805_read_reg(rtc, AM1815_REG_STATUS);
    stat &= ~TIMER_FLAG_BIT;
    am1805_write_reg(rtc, AM1815_REG_STATUS, stat);
}


/* CHIP ID */
byte am1805_get_id(am1805_t *rtc)
{
    return am1805_read_reg(rtc, AM1815_REG_ID0);
}

/* OSCILLATOR / SQUARE WAVE */
void am1805_oscillator_enable(am1805_t *rtc, bool enable)
{
    byte ctrl;
    ctrl = am1805_read_reg(rtc, AM1815_REG_CONTROL2);
    if(enable)
        ctrl |= OSC_ENABLE_BIT;
    else
        ctrl &= ~OSC_ENABLE_BIT;
    am1805_write_reg(rtc, AM1815_REG_CONTROL2, ctrl);
}

void am1805_square_wave_enable(am1805_t *rtc, bool enable, byte freq)
{
    byte ctrl;
    ctrl = am1805_read_reg(rtc, AM1815_REG_CONTROL2);
    if(enable)
    {
        ctrl |= SQW_ENABLE_BIT;
        ctrl &= ~SQW_FREQ_MASK;
        ctrl |= (freq & SQW_FREQ_MASK);
    }
    else
        ctrl &= ~SQW_ENABLE_BIT;

    am1805_write_reg(rtc, AM1815_REG_CONTROL2, ctrl);
}

/* struct tm <-> time_t */
time_t am1805_tm_to_time_t(const struct tm *t)
{
    return mktime((struct tm *)t);
}

void am1805_time_t_to_tm(time_t ts, struct tm *t)
{
    struct tm *tmp;
    tmp = localtime(&ts);
    if (tmp) {
        *t = *tmp;
    }
}

bool am1805_is_power_fail(am1805_t *rtc)
{
    byte stat;
    stat = am1805_read_reg(rtc, AM1815_REG_STATUS);
    return (stat & POWER_FAIL_BIT) != 0; /* define POWER_FAIL_BIT in your header */
}

bool am1805_is_battery_low(am1805_t *rtc)
{
    byte stat;
    stat = am1805_read_reg(rtc, AM1815_REG_STATUS);
    return (stat & BATTERY_LOW_BIT) != 0;  /* define BATTERY_LOW_BIT */
}

void am1805_watchdog_set(am1805_t *rtc, byte seconds)
{
    am1805_write_reg(rtc, AM1815_REG_WD_TIMER, seconds & WD_TIMER_MASK); /* define AM1815_REG_WD_TIMER */
}

void am1805_watchdog_start(am1805_t *rtc)
{
    byte ctrl;
    ctrl = am1805_read_reg(rtc, AM1815_REG_CONTROL1);
    ctrl |= WD_ENABLE_BIT;
    am1805_write_reg(rtc, AM1815_REG_CONTROL1, ctrl);
}

void am1805_watchdog_stop(am1805_t *rtc)
{
    byte ctrl;
    ctrl = am1805_read_reg(rtc, AM1815_REG_CONTROL1);
    ctrl &= ~WD_ENABLE_BIT;
    am1805_write_reg(rtc, AM1815_REG_CONTROL1, ctrl);
}

void am1805_watchdog_clear(am1805_t *rtc)
{
    byte stat;
    stat = am1805_read_reg(rtc, AM1815_REG_STATUS);
    stat &= ~WD_FLAG_BIT;
    am1805_write_reg(rtc, AM1815_REG_STATUS, stat);
}

bool am1805_watchdog_triggered(am1805_t *rtc)
{
    byte stat;
    stat = am1805_read_reg(rtc, AM1815_REG_STATUS);
    return (stat & WD_FLAG_BIT) != 0;
}

void am1805_trim_oscillator(am1805_t *rtc, sbyte trim)
{
    /* trim in two's complement, usually ±31 */
    am1805_write_reg(rtc, AM1815_REG_TRIM, trim & TRIM_MASK);
}

void am1805_alarm_mask(am1805_t *rtc, bool sec, bool min, bool hour, bool day)
{
    byte mask;
    mask = 0;
    if(sec)  mask |= ALARM_MASK_SEC;
    if(min)  mask |= ALARM_MASK_MIN;
    if(hour) mask |= ALARM_MASK_HOUR;
    if(day)  mask |= ALARM_MASK_DAY;
    
    am1805_write_reg(rtc, AM1815_REG_ALARM_MASK, mask);
}

byte am1805_get_hundredths(am1805_t *rtc)
{
    return am1805_read_reg(rtc, AM1815_REG_HUNDRETH) & HUNDRETH_MASK;
}

void am1805_set_hundredths(am1805_t *rtc, byte val)
{
    am1805_write_reg(rtc, AM1815_REG_HUNDRETH, val & HUNDRETH_MASK);
}

sbyte am1805_read_trim(am1805_t *rtc)
{
    return (sbyte)(am1805_read_reg(rtc, AM1815_REG_TRIM) & TRIM_MASK);
}

char* am1805_get_timestr(am1805_t *rtc) {
    struct tm t_now;
    am1805_get_datetime(rtc, &t_now);
    strftime(rtc->timestr, sizeof(rtc->timestr), rtc->timestr_fmt, &t_now);
    return rtc->timestr;
}
