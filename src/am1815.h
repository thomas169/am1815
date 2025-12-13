#ifndef AM1815_H
#define AM1815_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/* asci c switch */
#define IS_ANSI_C

/* time header switch */
#undef USE_TIME_H

/* support timestr */
#define HAS_TIMESTR
/******************************************************************************/


/* deal with IS_ANSI_C or not, if undef'd we use stdint.h else use typedefs on
 * uint8_t and int8_t equivs which we call byte and sbyte respecitivly. There are 
 * no others effects from its use, and no feature changes so best to keep set */
#ifdef IS_ANSI_C
typedef unsigned char byte;
typedef signed char sbyte;
#define INLINE
#else
#include <stdint.h>
typedef uint8_t byte;
typedef int8_t sbyte;
#define INLINE inline
#endif

/* deal with USE_TIME_H or not, if defined we use time.h if not use typedefs on
 * typedef struct tm we needed from it. It also effects our ability to custom 
 * format the datestring via strftime where we use our own implamentation if we 
 * are not using time.h. */
#ifdef USE_TIME_H
#include <time.h>
typedef struct tm am1815_tm;
#else
typedef struct _am1815_tm {
    int tm_sec;
    int tm_min;
    int tm_hour;
    int tm_mday;
    int tm_mon;
    int tm_year;
    int tm_wday;
    int tm_yday;
    int tm_isdst;
} am1815_tm;
#endif

/* deal with HAS_TIMESTR or not, if not supported drops the am1805_get_timestr()
 * function to save 64b to memory per instance and save a few b of text too. Now
 * there is nothing to deal with in the header */


/* define bool, true or false is best non-wankey double include guard */
#ifndef true
#ifndef false
#ifndef __cplusplus
typedef unsigned char bool;
#define true    1
#define false   0
#endif
#endif
#endif

#ifndef BIT
#define BIT(x)  (1 << (x))
#endif

#define RO      0
#define RW      1

/* I2C address */
#define AM1805_ADDR             0x69
#define TIMESTR_SIZE            32
#define TIMESTR_FMT_SIZE        32

#define FIELD_REG_SHIFT   8
#define FIELD_LSB_SHIFT   5
#define FIELD_SIZE_SHIFT  2
#define FIELD_ACC_SHIFT   0  

#define FIELD(reg, lsb, sz, wrt) \
                ( ((reg) << (FIELD_REG_SHIFT)) \
                | ((lsb) << (FIELD_LSB_SHIFT)) \
                | (((sz)-1) << (FIELD_SIZE_SHIFT))  \
                | ((wrt) << (FIELD_ACC_SHIFT)) )


/* Registers */
typedef enum Am1815_Reg {
    AM1815_REG_HUNDRETH         = 0x00,
    AM1815_REG_SECOND           = 0x01,
    AM1815_REG_MINUTE           = 0x02,
    AM1815_REG_HOUR             = 0x03,
    AM1815_REG_DATE             = 0x04,
    AM1815_REG_MONTH            = 0x05,
    AM1815_REG_YEAR             = 0x06,
    AM1815_REG_DAY              = 0x07,
    AM1815_REG_HUNDRETH_ALARM   = 0x08,
    AM1815_REG_SECOND_ALARM     = 0x09,
    AM1815_REG_MINUTE_ALARM     = 0x0A,
    AM1815_REG_HOUR_ALARM       = 0x0B,
    AM1815_REG_DATE_ALARM       = 0x0C,
    AM1815_REG_MONTH_ALARM      = 0x0D,
    AM1815_REG_DAY_ALARM        = 0x0E,
    AM1815_REG_STATUS           = 0x0F,
    AM1815_REG_CONTROL1         = 0x10,
    AM1815_REG_CONTROL2         = 0x11,
    AM1815_REG_INT_MASK         = 0x12,
    AM1815_REG_SWQ              = 0x13,
    AM1815_REG_CAL_XT           = 0x14,
    AM1815_REG_CAL_RC_HI        = 0x15,
    AM1815_REG_CAL_RC_LOW       = 0x16,
    AM1815_REG_SLEEP_CONTROL    = 0x17,
    AM1815_REG_TIMER_CONTROL    = 0x18,
    AM1815_REG_TIMER            = 0x19,
    AM1815_REG_TIMER_INITIAL    = 0x1A,
    AM1815_REG_WD_TIMER         = 0x1B,
    AM1815_REG_OSC_CONTROL      = 0x1C,
    AM1815_REG_OSC_STATUS       = 0x1D,
    /* Read data sheet for codes */
    AM1815_REG_CONFIG_KEY       = 0x1F,
    /* Battery or supercap related */
    AM1815_REG_TRICKLE          = 0x20,
    AM1815_REG_BREF_CONTROL     = 0x21,
    /* Reserved regs here in the gap */
    AM1815_REG_AFC_CONTROL      = 0x26,
    AM1815_REG_BATMODE_IO       = 0x27,
    /* RTC ID */
    AM1815_REG_ID0              = 0x28,
    AM1815_REG_ID1              = 0x29,
    AM1815_REG_ID2              = 0x2A,
    AM1815_REG_ID3              = 0x2B,
    AM1815_REG_ID4              = 0x2C,
    AM1815_REG_ID5              = 0x2D,
    AM1815_REG_ID6              = 0x2E,
    /* msic bit heavy regs */
    AM1815_REG_ASTAT            = 0x2F,
    AM1815_REG_OCTRL            = 0x30,
    AM1815_REG_EXTENION_ADDR    = 0x3F,
    /* Misc useage ram 0x40 - 0xFF for I2C devices */
    AM1815_REG_RAM_STD          = 0x40,
    AM1815_REG_RAM_ALT          = 0x80,
} am1815_reg;

  
typedef enum Am1815_Field {
    /* 0x00 Hundredths */
    AM1815_FIELD_HUNDREDTHS_TENS    = FIELD(AM1815_REG_HUNDRETH, 4, 4, RW),
    AM1815_FIELD_HUNDREDTHS_ONES    = FIELD(AM1815_REG_HUNDRETH, 0, 4, RW),
    /* 0x01 Seconds */
    AM1815_FIELD_SECOND_GP0         = FIELD(AM1815_REG_SECOND, 7, 1, RW),
    AM1815_FIELD_SECONDS_TENS       = FIELD(AM1815_REG_SECOND, 4, 3, RW),
    AM1815_FIELD_SECONDS_ONES       = FIELD(AM1815_REG_SECOND, 0, 4, RW),
    /* 0x02 Minutes */
    AM1815_FIELD_MINUTE_GP1         = FIELD(AM1815_REG_MINUTE, 7, 1, RW),
    AM1815_FIELD_MINUTES_TENS       = FIELD(AM1815_REG_MINUTE, 4, 3, RW),
    AM1815_FIELD_MINUTES_ONES       = FIELD(AM1815_REG_MINUTE, 0, 4, RW),
    /* 0x03 Hours (24h) */
    AM1815_FIELD_HOUR_GP3           = FIELD(AM1815_REG_HOUR, 7, 1, RW),
    AM1815_FIELD_HOUR_GP2           = FIELD(AM1815_REG_HOUR, 6, 1, RW),
    AM1815_FIELD_HOURS_TENS         = FIELD(AM1815_REG_HOUR, 4, 2, RW),
    AM1815_FIELD_HOURS_ONES         = FIELD(AM1815_REG_HOUR, 0, 4, RW),
    /* 0x04 Date */
    AM1815_FIELD_DATE_GP5           = FIELD(AM1815_REG_DATE, 7, 1, RW),
    AM1815_FIELD_DATE_GP4           = FIELD(AM1815_REG_DATE, 6, 1, RW),
    AM1815_FIELD_DATE_TENS          = FIELD(AM1815_REG_DATE, 4, 2, RW),
    AM1815_FIELD_DATE_ONES          = FIELD(AM1815_REG_DATE, 0, 4, RW),
    /* 0x05 Month */
    AM1815_FIELD_MONTH_GP8          = FIELD(AM1815_REG_MONTH, 7, 1, RW),
    AM1815_FIELD_MONTH_GP7          = FIELD(AM1815_REG_MONTH, 6, 1, RW),
    AM1815_FIELD_MONTH_GP6          = FIELD(AM1815_REG_MONTH, 5, 1, RW),
    AM1815_FIELD_MONTH_TENS         = FIELD(AM1815_REG_MONTH, 4, 1, RW),
    AM1815_FIELD_MONTH_ONES         = FIELD(AM1815_REG_MONTH, 0, 4, RW),
    /* 0x06 Year */
    AM1815_FIELD_YEAR_TENS          = FIELD(AM1815_REG_YEAR, 4, 4, RW),
    AM1815_FIELD_YEAR_ONES          = FIELD(AM1815_REG_YEAR, 0, 4, RW),
    /* 0x07 Weekday */
    AM1815_FIELD_WEEKDAY_GP13       = FIELD(AM1815_REG_DAY, 7, 1, RW),
    AM1815_FIELD_WEEKDAY_GP12       = FIELD(AM1815_REG_DAY, 6, 1, RW),
    AM1815_FIELD_WEEKDAY_GP11       = FIELD(AM1815_REG_DAY, 5, 1, RW),
    AM1815_FIELD_WEEKDAY_GP10       = FIELD(AM1815_REG_DAY, 4, 1, RW),
    AM1815_FIELD_WEEKDAY_GP9        = FIELD(AM1815_REG_DAY, 3, 1, RW),
    AM1815_FIELD_WEEKDAY_ONES       = FIELD(AM1815_REG_DAY, 0, 3, RW),
    /* 0x08 Hundredths Alarm */
    AM1815_FIELD_ALARM_HUND_TENS    = FIELD(AM1815_REG_HUNDRETH_ALARM, 4, 4, RW),
    AM1815_FIELD_ALARM_HUND_ONES    = FIELD(AM1815_REG_HUNDRETH_ALARM, 0, 4, RW),
    /* 0x09 Seconds Alarm */
    AM1815_FIELD_ALARM_SEC_GP14     = FIELD(AM1815_REG_SECOND_ALARM, 7, 1, RW),
    AM1815_FIELD_ALARM_SEC_TENS     = FIELD(AM1815_REG_SECOND_ALARM, 4, 3, RW),
    AM1815_FIELD_ALARM_SEC_ONES     = FIELD(AM1815_REG_SECOND_ALARM, 0, 4, RW),
    /* 0x0A Minutes Alarm */
    AM1815_FIELD_ALARM_MIN_GP15     = FIELD(AM1815_REG_MINUTE_ALARM, 7, 1, RW),
    AM1815_FIELD_ALARM_MIN_TENS     = FIELD(AM1815_REG_MINUTE_ALARM, 4, 3, RW),
    AM1815_FIELD_ALARM_MIN_ONES     = FIELD(AM1815_REG_MINUTE_ALARM, 0, 4, RW),
    /* 0x0B Hours Alarm (24h mode only here) */
    AM1815_FIELD_ALARM_HOUR_GP17    = FIELD(AM1815_REG_HOUR_ALARM, 7, 1, RW),
    AM1815_FIELD_ALARM_HOUR_GP16    = FIELD(AM1815_REG_HOUR_ALARM, 6, 1, RW),
    AM1815_FIELD_ALARM_HOUR_TENS    = FIELD(AM1815_REG_HOUR_ALARM, 4, 2, RW),
    AM1815_FIELD_ALARM_HOUR_ONES    = FIELD(AM1815_REG_HOUR_ALARM, 0, 4, RW),
    /* 0x0C Date Alarm */
    AM1815_FIELD_ALARM_DATE_GP19    = FIELD(AM1815_REG_DATE_ALARM, 7, 1, RW),
    AM1815_FIELD_ALARM_DATE_GP18    = FIELD(AM1815_REG_DATE_ALARM, 6, 1, RW),
    AM1815_FIELD_ALARM_DATE_TENS    = FIELD(AM1815_REG_DATE_ALARM, 4, 2, RW),
    AM1815_FIELD_ALARM_DATE_ONES    = FIELD(AM1815_REG_DATE_ALARM, 0, 4, RW),
    /* 0x0D Months Alarm */
    AM1815_FIELD_ALARM_MONTH_GP22   = FIELD(AM1815_REG_MONTH_ALARM, 7, 1, RW),
    AM1815_FIELD_ALARM_MONTH_GP21   = FIELD(AM1815_REG_MONTH_ALARM, 6, 1, RW),
    AM1815_FIELD_ALARM_MONTH_GP20   = FIELD(AM1815_REG_MONTH_ALARM, 5, 1, RW),
    AM1815_FIELD_ALARM_MONTH_TENS   = FIELD(AM1815_REG_MONTH_ALARM, 4, 1, RW),
    AM1815_FIELD_ALARM_MONTH_ONES   = FIELD(AM1815_REG_MONTH_ALARM, 0, 4, RW),
    /* 0x0E Weekday Alarm */
    AM1815_FIELD_ALARM_WEEKDAY_GP27 = FIELD(AM1815_REG_DAY_ALARM, 7, 1, RW),
    AM1815_FIELD_ALARM_WEEKDAY_GP26 = FIELD(AM1815_REG_DAY_ALARM, 6, 1, RW),
    AM1815_FIELD_ALARM_WEEKDAY_GP25 = FIELD(AM1815_REG_DAY_ALARM, 5, 1, RW),
    AM1815_FIELD_ALARM_WEEKDAY_GP24 = FIELD(AM1815_REG_DAY_ALARM, 4, 1, RW),
    AM1815_FIELD_ALARM_WEEKDAY_GP23 = FIELD(AM1815_REG_DAY_ALARM, 3, 1, RW),
    AM1815_FIELD_ALARM_WEEKDAY_ONES = FIELD(AM1815_REG_DAY_ALARM, 0, 3, RW),
    /* 0x0F Stuats */
    AM1815_FIELD_STATUS_CB          = FIELD(AM1815_REG_STATUS, 7, 1, RW),
    AM1815_FIELD_STATUS_BAT         = FIELD(AM1815_REG_STATUS, 6, 1, RW),
    AM1815_FIELD_STATUS_WDT         = FIELD(AM1815_REG_STATUS, 5, 1, RW),
    AM1815_FIELD_STATUS_BL          = FIELD(AM1815_REG_STATUS, 4, 1, RW),
    AM1815_FIELD_STATUS_TIM         = FIELD(AM1815_REG_STATUS, 3, 1, RW),
    AM1815_FIELD_STATUS_ALM         = FIELD(AM1815_REG_STATUS, 2, 1, RW),
    AM1815_FIELD_STATUS_EX2         = FIELD(AM1815_REG_STATUS, 1, 1, RW),
    AM1815_FIELD_STATUS_EX1         = FIELD(AM1815_REG_STATUS, 0, 1, RW),

    AM1815_FIELD_CTRL1_STOP         = FIELD(AM1815_REG_CONTROL1, 7, 1, RW),
    AM1815_FIELD_CTRL1_12_24        = FIELD(AM1815_REG_CONTROL1, 6, 1, RW),
    AM1815_FIELD_CTRL1_OUTB         = FIELD(AM1815_REG_CONTROL1, 5, 1, RW),
    AM1815_FIELD_CTRL1_OUT          = FIELD(AM1815_REG_CONTROL1, 4, 1, RW),
    AM1815_FIELD_CTRL1_RSP          = FIELD(AM1815_REG_CONTROL1, 3, 1, RW),
    AM1815_FIELD_CTRL1_ARST         = FIELD(AM1815_REG_CONTROL1, 2, 1, RW),
    AM1815_FIELD_CTRL1_PWR2         = FIELD(AM1815_REG_CONTROL1, 1, 1, RW),
    AM1815_FIELD_CTRL1_WRTC         = FIELD(AM1815_REG_CONTROL1, 0, 1, RW),

    AM1815_FIELD_CTRL2_RS1E         = FIELD(AM1815_REG_CONTROL2, 5, 1, RW),
    AM1815_FIELD_CTRL2_OUT2S        = FIELD(AM1815_REG_CONTROL2, 2, 3, RW),
    AM1815_FIELD_CTRL2_OUT1S        = FIELD(AM1815_REG_CONTROL2, 0, 2, RW),

    AM1815_FIELD_INTMASK_CEB        = FIELD(AM1815_REG_INT_MASK, 7, 1, RW),
    AM1815_FIELD_INTMASK_IM         = FIELD(AM1815_REG_INT_MASK, 5, 2, RW),
    AM1815_FIELD_INTMASK_BLIE       = FIELD(AM1815_REG_INT_MASK, 4, 1, RW),
    AM1815_FIELD_INTMASK_TIE        = FIELD(AM1815_REG_INT_MASK, 3, 1, RW),
    AM1815_FIELD_INTMASK_AIE        = FIELD(AM1815_REG_INT_MASK, 2, 1, RW),
    AM1815_FIELD_INTMASK_EX2E       = FIELD(AM1815_REG_INT_MASK, 1, 1, RW),
    AM1815_FIELD_INTMASK_EX1E       = FIELD(AM1815_REG_INT_MASK, 0, 1, RW),

    AM1815_FIELD_SQW_SQWE           = FIELD(AM1815_REG_SWQ, 7, 1, RW),
    AM1815_FIELD_SQW_SQFS           = FIELD(AM1815_REG_SWQ, 0, 6, RW),

    AM1815_FIELD_CALXT_CMDX         = FIELD(AM1815_REG_CAL_XT, 7, 1, RW),
    AM1815_FIELD_CALXT_OFFSETX      = FIELD(AM1815_REG_CAL_XT, 0, 7, RW),

    AM1815_FIELD_CALRC_CMD          = FIELD(AM1815_REG_CAL_RC_HI, 6, 2, RW),
    AM1815_FIELD_CALRC_OFFSET_HI    = FIELD(AM1815_REG_CAL_RC_HI, 0, 6, RW),

    AM1815_FIELD_CALRC_OFFSET_LO    = FIELD(AM1815_REG_CAL_RC_LOW, 0, 8, RW),

    AM1815_FIELD_SLEEP_SLP          = FIELD(AM1815_REG_SLEEP_CONTROL, 7, 1, RW),
    AM1815_FIELD_SLEEP_SLRES        = FIELD(AM1815_REG_SLEEP_CONTROL, 6, 1, RW),
    AM1815_FIELD_SLEEP_EX2P         = FIELD(AM1815_REG_SLEEP_CONTROL, 5, 1, RW),
    AM1815_FIELD_SLEEP_EX1P         = FIELD(AM1815_REG_SLEEP_CONTROL, 4, 1, RW),
    AM1815_FIELD_SLEEP_SLST         = FIELD(AM1815_REG_SLEEP_CONTROL, 3, 1, RW),
    AM1815_FIELD_SLEEP_SLTO         = FIELD(AM1815_REG_SLEEP_CONTROL, 0, 3, RW),

    AM1815_FIELD_TIMER_TE           = FIELD(AM1815_REG_TIMER_CONTROL, 7, 1, RW),
    AM1815_FIELD_TIMER_TM           = FIELD(AM1815_REG_TIMER_CONTROL, 6, 1, RW),
    AM1815_FIELD_TIMER_TRPT         = FIELD(AM1815_REG_TIMER_CONTROL, 5, 1, RW),
    AM1815_FIELD_TIMER_RPT          = FIELD(AM1815_REG_TIMER_CONTROL, 2, 3, RW),
    AM1815_FIELD_TIMER_TFS          = FIELD(AM1815_REG_TIMER_CONTROL, 0, 2, RW),

    AM1815_FIELD_TIMER_COUNT        = FIELD(AM1815_REG_TIMER, 0, 8, RW),

    AM1815_FIELD_TIMER_INITIAL      = FIELD(AM1815_REG_TIMER_INITIAL, 0, 8, RW),

    AM1815_FIELD_WDT_WDS            = FIELD(AM1815_REG_WD_TIMER, 7, 1, RW),
    AM1815_FIELD_WDT_BMB            = FIELD(AM1815_REG_WD_TIMER, 2, 5, RW),
    AM1815_FIELD_WDT_WRB            = FIELD(AM1815_REG_WD_TIMER, 0, 2, RW),

    AM1815_FIELD_OSCCTRL_OSEL       = FIELD(AM1815_REG_OSC_CONTROL, 7, 1, RW),
    AM1815_FIELD_OSCCTRL_ACAL       = FIELD(AM1815_REG_OSC_CONTROL, 5, 2, RW),
    AM1815_FIELD_OSCCTRL_AOS        = FIELD(AM1815_REG_OSC_CONTROL, 4, 1, RW),
    AM1815_FIELD_OSCCTRL_FOS        = FIELD(AM1815_REG_OSC_CONTROL, 3, 1, RW),
    AM1815_FIELD_OSCCTRL_PWGT       = FIELD(AM1815_REG_OSC_CONTROL, 2, 1, RW),
    AM1815_FIELD_OSCCTRL_OFIE       = FIELD(AM1815_REG_OSC_CONTROL, 1, 1, RW),
    AM1815_FIELD_OSCCTRL_ACIE       = FIELD(AM1815_REG_OSC_CONTROL, 0, 1, RW),

    AM1815_FIELD_OSCSTAT_XTCAL      = FIELD(AM1815_REG_OSC_STATUS, 6, 2, RW),
    AM1815_FIELD_OSCSTAT_LKO2       = FIELD(AM1815_REG_OSC_STATUS, 5, 1, RW),
    AM1815_FIELD_OSCSTAT_OMODE      = FIELD(AM1815_REG_OSC_STATUS, 4, 1, RW),
    AM1815_FIELD_OSCSTAT_OF         = FIELD(AM1815_REG_OSC_STATUS, 1, 1, RW),
    AM1815_FIELD_OSCSTAT_ACF        = FIELD(AM1815_REG_OSC_STATUS, 0, 1, RW),
    
    AM1815_FIELD_CONFIG_KEY         = FIELD(AM1815_REG_CONFIG_KEY, 0, 8, RO),

    AM1815_FIELD_TRICKLE_TCS        = FIELD(AM1815_REG_TRICKLE, 4, 4, RW),
    AM1815_FIELD_TRICKLE_DIODE      = FIELD(AM1815_REG_TRICKLE, 2, 2, RW),
    AM1815_FIELD_TRICKLE_ROUT       = FIELD(AM1815_REG_TRICKLE, 0, 2, RW),

    AM1815_FIELD_BREF_BREF          = FIELD(AM1815_REG_BREF_CONTROL, 4, 4, RW),

    AM1815_FIELD_AFCTRL             = FIELD(AM1815_REG_AFC_CONTROL, 0, 8, RW),

    AM1815_FIELD_BATMODE_IOBM       = FIELD(AM1815_REG_BATMODE_IO, 7, 1, RW),

    AM1815_FIELD_ID0                = FIELD(AM1815_REG_ID0, 0, 8, RO),
    AM1815_FIELD_ID1                = FIELD(AM1815_REG_ID1, 0, 8, RO),
    AM1815_FIELD_ID2                = FIELD(AM1815_REG_ID2, 0, 8, RO),
    AM1815_FIELD_ID3                = FIELD(AM1815_REG_ID3, 0, 8, RO),
    AM1815_FIELD_ID4                = FIELD(AM1815_REG_ID4, 0, 8, RO),
    AM1815_FIELD_ID5                = FIELD(AM1815_REG_ID5, 0, 8, RO),
    AM1815_FIELD_ID6                = FIELD(AM1815_REG_ID6, 0, 8, RO),

    AM1815_FIELD_ASTAT_BBOD         = FIELD(AM1815_REG_ASTAT, 7, 1, RO),
    AM1815_FIELD_ASTAT_BMIN         = FIELD(AM1815_REG_ASTAT, 6, 1, RO),
    AM1815_FIELD_ASTAT_VINIT        = FIELD(AM1815_REG_ASTAT, 1, 1, RO),

    AM1815_FIELD_OCTRL_WDBM         = FIELD(AM1815_REG_OCTRL, 7, 1, RO),
    AM1815_FIELD_OCTRL_EXBM         = FIELD(AM1815_REG_OCTRL, 6, 1, RO),
    AM1815_FIELD_OCTRL_WDDS         = FIELD(AM1815_REG_OCTRL, 5, 1, RO),
    AM1815_FIELD_OCTRL_EXDS         = FIELD(AM1815_REG_OCTRL, 4, 1, RO),
    AM1815_FIELD_OCTRL_RSEN         = FIELD(AM1815_REG_OCTRL, 3, 1, RO),
    AM1815_FIELD_OCTRL_O4EN         = FIELD(AM1815_REG_OCTRL, 2, 1, RO),
    AM1815_FIELD_OCTRL_O3EN         = FIELD(AM1815_REG_OCTRL, 1, 1, RO),
    AM1815_FIELD_OCTRL_O1EN         = FIELD(AM1815_REG_OCTRL, 0, 1, RO),

    AM1815_FIELD_EXT_ADDR_04BM      = FIELD(AM1815_REG_EXTENION_ADDR, 7, 1, RO),
    AM1815_FIELD_EXT_ADDR_BPOL      = FIELD(AM1815_REG_EXTENION_ADDR, 6, 1, RO),
    AM1815_FIELD_EXT_ADDR_WDIN      = FIELD(AM1815_REG_EXTENION_ADDR, 5, 1, RO),
    AM1815_FIELD_EXT_ADDR_EXIN      = FIELD(AM1815_REG_EXTENION_ADDR, 4, 1, RO),
    AM1815_FIELD_EXT_ADDR_XDA       = FIELD(AM1815_REG_EXTENION_ADDR, 2, 1, RO),
    AM1815_FIELD_EXT_ADDR_XDAS      = FIELD(AM1815_REG_EXTENION_ADDR, 0, 2, RO)
} am1815_field;


/* Values for fields */
#define AM1815_VAL_CTRL2_OUT2S_nIRQ_OR_OUTB     0
#define AM1815_VAL_CTRL2_OUT2S_SWQ_OR_OUTB      1
#define AM1815_VAL_CTRL2_OUT2S_nAIRQ_OR_OUTB    3
#define AM1815_VAL_CTRL2_OUT2S_TIRQ_OR_OUTB     4
#define AM1815_VAL_CTRL2_OUT2S_nTIRQ_OR_OUTB    5
#define AM1815_VAL_CTRL2_OUT2S_SLEEP            6
#define AM1815_VAL_CTRL2_OUT2S_OUTB             7

#define AM1815_VAL_CTRL2_OUT1S_nIRQ_OR_OUT      0
#define AM1815_VAL_CTRL2_OUT1S_SWQ_OR_OUT       1
#define AM1815_VAL_CTRL2_OUT1S_SWQ_OR_nIRQ_OR_OUT   2
#define AM1815_VAL_CTRL2_OUT1S_nAIRQ_OR_OR_OUT  3

#define AM1815_VAL_INT_MASK_IM_LEVEL_HOLD       0
#define AM1815_VAL_INT_MASK_IM_01ms_PULSE       1
#define AM1815_VAL_INT_MASK_IM_16ms_PULSE       2
#define AM1815_VAL_INT_MASK_IM_250ms_PULSE      3

#define AM1815_VAL_SWQ_SQFS_1_CENTURY           0
#define AM1815_VAL_SWQ_SQFS_32k768HZ            1
#define AM1815_VAL_SWQ_SQFS_8k192HZ             2
#define AM1815_VAL_SWQ_SQFS_4k096HZ             3
#define AM1815_VAL_SWQ_SQFS_2k048HZ             4
#define AM1815_VAL_SWQ_SQFS_1k024HZ             5
#define AM1815_VAL_SWQ_SQFS_512HZ               6
#define AM1815_VAL_SWQ_SQFS_256HZ               7
#define AM1815_VAL_SWQ_SQFS_128HZ               8
#define AM1815_VAL_SWQ_SQFS_64HZ                9
#define AM1815_VAL_SWQ_SQFS_32HZ                10
#define AM1815_VAL_SWQ_SQFS_16HZ                11
#define AM1815_VAL_SWQ_SQFS_8HZ                 12
#define AM1815_VAL_SWQ_SQFS_4HZ                 13
#define AM1815_VAL_SWQ_SQFS_2HZ                 14
#define AM1815_VAL_SWQ_SQFS_1HZ                 15
#define AM1815_VAL_SWQ_SQFS_1_2HZ               16
#define AM1815_VAL_SWQ_SQFS_1_4HZ               17
#define AM1815_VAL_SWQ_SQFS_1_8HZ               18
#define AM1815_VAL_SWQ_SQFS_1_16HZ              19
#define AM1815_VAL_SWQ_SQFS_1_32HZ              20
#define AM1815_VAL_SWQ_SQFS_1_60HZ              21
#define AM1815_VAL_SWQ_SQFS_16K384HZ            22
#define AM1815_VAL_SWQ_SQFS_100HZ               23
#define AM1815_VAL_SWQ_SQFS_1_HOUR              24
#define AM1815_VAL_SWQ_SQFS_1_DAY               25
#define AM1815_VAL_SWQ_SQFS_TIRQ                26
#define AM1815_VAL_SWQ_SQFS_nTIRQ               27
#define AM1815_VAL_SWQ_SQFS_1_YEAR              28
#define AM1815_VAL_SWQ_SQFS_1HZ_TO_CNT          29

#define AM1815_VAL_TIMER_CONTROL_TFS_4K_OR_128HZ 0
#define AM1815_VAL_TIMER_CONTROL_TFS_64HZ       1
#define AM1815_VAL_TIMER_CONTROL_TFS_1HZ        2
#define AM1815_VAL_TIMER_CONTROL_TFS_1_60Hz     3



/* Masks */
#define HUNDRETH_MASK           0xFF
#define HUNDRETH_10_MASK        0xF0
#define HUNDRETH_100_MASK       0x0F

#define SECOND_MASK             0x7F
#define SECOND_10_MASK          0x70
#define SECOND_1_MASK           0x0F

#define MINUTE_MASK             0x7F
#define MINUTE_10_MASK          0x70
#define MINUTE_1_MASK           0x0F

#define HOUR_24_MASK            0x3F
#define HOUR_24_10_MASK         0x30
#define HOUR_24_1_MASK          0x0F

#define HOUR_12_MASK            0x1F
#define HOUR_12_10_MASK         0x10
#define HOUR_12_1_MASK          0x0F

#define AM_PM_MASK              0x20
#define DATE_MASK               0x3F
#define MONTH_MASK              0x1F
#define YEAR_MASK               0xFF
#define DAY_MASK                0x07

#define TIMER_MASK              0xFF      /* 8-bit countdown timer */
#define SQW_FREQ_MASK           0x03
#define TRIM_MASK               0xFF
#define WD_TIMER_MASK           0xFF 
#define SQW_FREQ_MASK           0x03      /* Frequency selection (2 LSBs) */

/* CONTROL1 bits */
#define ALARM_ENABLE_BIT        BIT(0)  /* Alarm interrupt enable */
#define TIMER_ENABLE_BIT        BIT(1)  /* Timer enable */

/* CONTROL2 bits */
#define OSC_ENABLE_BIT          BIT(7)  /* Oscillator enable */
#define SQW_ENABLE_BIT          BIT(6)  /* Square wave output enable */

/* STATUS bits */
#define ALARM_FLAG_BIT          BIT(0)  /* Alarm triggered */
#define TIMER_FLAG_BIT          BIT(1)  /* Timer triggered */

/* Timer register */
#define POWER_FAIL_BIT          BIT(7)  /* Example: power fail flag in STATUS_REGISTER */
#define BATTERY_LOW_BIT         BIT(6)  /* Example: battery low flag in STATUS_REGISTER */

#define ALARM_MASK_SEC          BIT(0)
#define ALARM_MASK_MIN          BIT(1)
#define ALARM_MASK_HOUR         BIT(2)
#define ALARM_MASK_DAY          BIT(3)

#define WD_ENABLE_BIT           BIT(3)  /* Watchdog enable bit in CONTROL1_REGISTER */
#define WD_FLAG_BIT             BIT(3)  

#define OSC_ENABLE_BIT          BIT(7)
#define SQW_ENABLE_BIT          BIT(6)


/* incomplete def for the fcn pointers */
struct am1815_t;

typedef enum Am1815_Addr {
    AM1815_ADDR_69X = AM1805_ADDR,
} am1815_addr;

typedef enum Am1815_Error {
    AM1815_ERROR_NO_ERROR = 0,
    AM1815_ERROR_IO_ERROR = 1,
    AM1815_ERROR_NO_CALLBACK = 2,
    AM1815_ERROR_WRITE_INVALID_VALUE = 3,
    AM1815_ERROR_WRITE_NOT_WRITEABLE = 4,
    AM1815_ERROR_MISC = 99,
} am1815_err;


typedef bool (*am1815_read_cb_t)(struct am1815_t *rtc, const am1815_reg reg, byte *val);
typedef bool (*am1815_write_cb_t)(struct am1815_t *rtc, const am1815_reg reg, byte val);
typedef void (*am1815_error_cb_t)(struct am1815_t *rtc);

typedef struct am1815_t {
    /* device handle from i2c_master_bus_add_device */
    void *dev;
    /* callbacks for I2C operations */
    am1815_read_cb_t i2c_read_cb;
    am1815_write_cb_t i2c_write_cb;
    am1815_error_cb_t error_cb;
    /* some internal state */
    am1815_err err;
    am1815_addr addr;
#ifdef HAS_TIMESTR
    char timestr[TIMESTR_SIZE];
#ifdef USE_TIME_H
    char timestr_fmt[TIMESTR_FMT_SIZE];
#endif
#endif
} am1815_t;

/* Init */
void am1805_init(am1815_t *rtc, void* dev, am1815_read_cb_t read_cb, 
    am1815_write_cb_t write_cb, am1815_error_cb_t error_cb);

/* Single register read/write */
byte am1805_read_reg(am1815_t *rtc, am1815_reg reg);
void am1805_write_reg(am1815_t *rtc, am1815_reg reg, byte data);
byte am1805_read_field(am1815_t *rtc, am1815_field field);
void am1805_write_field(am1815_t *rtc, am1815_field field, byte data);


/* Datetime */
void am1805_set_datetime(am1815_t *rtc, const am1815_tm *t);
void am1805_get_datetime(am1815_t *rtc, am1815_tm *t);

/* Enable/Disable alarm */
void am1805_alarm_enable(am1815_t *rtc, bool enable);

/* Check if alarm triggered */
bool am1805_alarm_triggered(am1815_t *rtc);

/* Reset alarm flag */
void am1805_alarm_clear(am1815_t *rtc);

/* Set countdown timer (seconds) */
void am1805_set_timer(am1815_t *rtc, byte seconds);

/* Start/Stop timer */
void am1815_timer_start(am1815_t *rtc);
void am1815_timer_stop(am1815_t *rtc);

/* Check timer flag / if timer elapsed */
bool am1815_timer_triggered(am1815_t *rtc);
void am1815_timer_clear(am1815_t *rtc);

/* Read RTC chip ID */
byte am1805_get_id(am1815_t *rtc);

/* Control oscillator / square wave output */
void am1805_oscillator_enable(am1815_t *rtc, bool enable);
void am1805_square_wave_enable(am1815_t *rtc, bool enable, byte freq);

/* Alarm datetime get/set */
void am1805_get_alarm_datetime(am1815_t *rtc, am1815_tm *t);
void am1805_set_alarm_datetime(am1815_t *rtc, const am1815_tm *t);

/* Power / battery status */
bool am1805_is_power_fail(am1815_t *rtc);
bool am1805_is_battery_low(am1815_t *rtc);

/* Watchdog timer */
void am1805_watchdog_set(am1815_t *rtc, byte seconds);
void am1805_watchdog_start(am1815_t *rtc);
void am1805_watchdog_stop(am1815_t *rtc);
void am1805_watchdog_clear(am1815_t *rtc);
bool am1805_watchdog_triggered(am1815_t *rtc);

/* Oscillator trimming */
void am1815_trim_oscillator(am1815_t *rtc, sbyte trim);
sbyte am1805_read_trim(am1815_t *rtc);

/* Alarm mask control */
void am1805_alarm_mask(am1815_t *rtc, bool sec, bool min, bool hour, bool day);

/* Hundredths of a second */
byte am1805_get_hundredths(am1815_t *rtc);
void am1805_set_hundredths(am1815_t *rtc, byte val);

#ifdef HAS_TIMESTR
char* am1805_get_timestr(am1815_t *rtc);
#endif

#ifdef __cplusplus
}
#endif

#endif
