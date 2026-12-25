// ============================================================================
// Files/Javascript/Javascript_Date.cpp
// ECMAScript 5.1 Date built-in object (Section 15.9): time/calendar helper
// calculations, ISO date parsing/formatting, constructor, and prototype setup.
// ============================================================================

#include <math.h>
#include <stdio.h>
#include <time.h>
#include "Files/Javascript/Javascript.h"
#include "Files/Code/Code_Main.h"

extern bool        myisinf(double v);
extern "C" yywchar utf8_extract_char(const char** str);

// ============================================================================
// Date globals and time constants (Javascript_Date.cpp:39-48, 242)
// ============================================================================

YYObjectBase* JS_Standard_Builtin_Date_Prototype = NULL;

static const double msPerDay         = 86400000.0;
static const double HoursPerDay      = 24.0;
static const double MinutesPerHour   = 60.0;
static const double SecondsPerMinute = 60.0;
static const double msPerSecond      = 1000.0;
static const double msPerMinute      = 60000.0;
static const double msPerHour        = 3600000.0;

double g_Nan;

double g_MonthTime[12] = {
    0.0,
    2678400000.0,
    5097600000.0,
    7776000000.0,
    10368000000.0,
    13046400000.0,
    15638400000.0,
    18316800000.0,
    20995200000.0,
    23587200000.0,
    26179200000.0,
    28857600000.0
};

// ============================================================================
// ECMAScript 15.9.1 Date/time abstract helper functions
// ============================================================================

double DateGetNow()
{
    return (double)time(NULL) * 1000.0;
}

double Day(double _t)
{
    return floor(_t / msPerDay);
}

double TimeWithinDay(double _t)
{
    return fmod(_t, msPerDay);
}

double DaysInYear(double _y)
{
    if (fmod(_y, 4.0) != 0.0)
        return 365.0;
    if (fmod(_y, 100.0) != 0.0)
        return 366.0;
    if (fmod(_y, 400.0) != 0.0)
        return 365.0;
    return 366.0;
}

double DayFromYear(double _y)
{
    return 365.0 * (_y - 1970.0)
         + floor((_y - 1969.0) / 4.0)
         - floor((_y - 1901.0) / 100.0)
         + floor((_y - 1601.0) / 400.0);
}

double TimeFromYear(double _y)
{
    return msPerDay * DayFromYear(_y);
}

double YearFromTime(double _t)
{
    double y = 1970.0;
    double ret = 1970.0;
    while (TimeFromYear(y) > _t)
    {
        ret = y;
        y += 1.0;
    }
    return ret;
}

double InLeapYear(double _t)
{
    return (DaysInYear(YearFromTime(_t)) == 366.0) ? 1.0 : 0.0;
}

double DayWithinYear(double _t)
{
    return Day(_t) - DayFromYear(YearFromTime(_t));
}

double MonthFromTime(double _t)
{
    double d = DayWithinYear(_t);
    double leap = InLeapYear(_t);

    if (d >= 0.0 && d < 31.0)
        return 0.0;
    if (d >= 31.0 && d < 59.0 + leap)
        return 1.0;
    if (d >= 59.0 && d < 90.0 + leap)
        return 2.0;
    if (d >= 90.0 && d < 120.0 + leap)
        return 3.0;
    if (d >= 120.0 && d < 151.0 + leap)
        return 4.0;
    if (d >= 151.0 && d < 181.0 + leap)
        return 5.0;
    if (d >= 181.0 && d < 212.0 + leap)
        return 6.0;
    if (d >= 212.0 && d < 243.0 + leap)
        return 7.0;
    if (d >= 243.0 && d < 273.0 + leap)
        return 8.0;
    if (d >= 273.0 && d < 304.0 + leap)
        return 9.0;
    if (d >= 304.0 && d < 334.0 + leap)
        return 10.0;
    if (d >= 334.0 && d < 365.0 + leap)
        return 11.0;
    return -1.0;
}

double DateFromTime(double _t)
{
    double d = DayWithinYear(_t);
    double leap = InLeapYear(_t);
    int m = (int)MonthFromTime(_t);

    switch (m)
    {
        case 0:  return d + 1.0;
        case 1:  return d - 30.0;
        case 2:  return d - 58.0 - leap;
        case 3:  return d - 89.0 - leap;
        case 4:  return d - 119.0 - leap;
        case 5:  return d - 150.0 - leap;
        case 6:  return d - 180.0 - leap;
        case 7:  return d - 211.0 - leap;
        case 8:  return d - 242.0 - leap;
        case 9:  return d - 272.0 - leap;
        case 10: return d - 303.0 - leap;
        default: return d - 333.0 - leap;
    }
}

double WeekDay(double _t)
{
    return fmod(Day(_t) + 4.0, 7.0);
}

double LocalTime(double _t)
{
    return _t;
}

double UTC(double _t)
{
    return _t;
}

double HourFromTime(double _t)
{
    return fmod(floor(_t / msPerHour), HoursPerDay);
}

double MinFromTime(double _t)
{
    return fmod(floor(_t / msPerMinute), MinutesPerHour);
}

double SecFromTime(double _t)
{
    return fmod(floor(_t / msPerSecond), SecondsPerMinute);
}

double msFromTime(double _t)
{
    return fmod(_t, msPerSecond);
}

double MakeTime(double _hour, double _minute, double _sec, double _ms)
{
    if (myisinf(_hour) || myisinf(_minute) || myisinf(_sec) || myisinf(_ms))
        return g_Nan;

    double h = floor(_hour);
    double m = floor(_minute);
    double s = floor(_sec);
    double milli = floor(_ms);
    return h * msPerHour + m * msPerMinute + s * msPerSecond + milli;
}

double CalcTimeFromYear(double _year)
{
    double y = floor(_year);
    double days = 0.0;
    if (y != 1970.0)
    {
        double step = (y < 1970.0) ? 1.0 : -1.0;
        y += step;
        while (y != 1970.0)
        {
            days += DayFromYear(y);
            y += step;
        }
        return days * msPerDay;
    }
    return days;
}

double MakeDay(double _year, double _month, double _date)
{
    if (myisinf(_year) || myisinf(_month) || myisinf(_date))
        return g_Nan;

    double y = floor(_year);
    double m = floor(_month);
    double dt = floor(_date);
    double ym = y + floor(m / 12.0);
    int mn = (int)m % 12;
    double t = CalcTimeFromYear(ym) + g_MonthTime[mn];
    return Day(t) + dt - 1.0;
}

double MakeDate(double _day, double _time)
{
    if (myisinf(_day) || myisinf(_time))
        return g_Nan;
    return _day * msPerDay + _time;
}

double TimeClip(double _time)
{
    if (myisinf(_time) || fabs(_time) > 8.64e15)
        return g_Nan;
    return floor(_time);
}

// ============================================================================
// Date object creation, parsing, constructor, and built-in methods
// ============================================================================

void JS_Date_create(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg, double _value)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;

    YYSetInstance(&Result);
    YYObjectBase* pObj = Result.pObj;
    pObj->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pObj, g_YYJSStandardBuiltInObjectPrototype);
    pObj->m_class = "Object";
    pObj->m_flags |= EOBF_EXTENSIBLE;
    pObj->m_getOwnProperty = JS_DefaultGetOwnProperty;
    pObj->m_deleteProperty = JS_DeleteProperty;
    pObj->m_defineOwnProperty = JS_DefineOwnProperty_Internal;

    pObj->m_prototype = JS_Standard_Builtin_Date_Prototype;
    DeterminePotentialRoot(pObj, JS_Standard_Builtin_Date_Prototype);
    pObj->m_class = "Date";
    pObj->m_flags |= EOBF_EXTENSIBLE;
    pObj->Add("[[PrimitiveValue]]", _value, 0);
}

void JS_Date_parse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;

    const char* pStr = YYGetString(arg, 0);
    const char* pCur = pStr;

    int year = 1970;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    int second = 0;
    int ms = 0;
    int tzSign = 1;
    int tzHour = 0;
    double tzMin = 0.0;

    yywchar c0 = utf8_extract_char(&pCur);
    yywchar c1 = utf8_extract_char(&pCur);
    yywchar c2 = utf8_extract_char(&pCur);
    yywchar c3 = utf8_extract_char(&pCur);

    if (c0 >= '0' && c0 <= '9' &&
        c1 >= '0' && c1 <= '9' &&
        c2 >= '0' && c2 <= '9' &&
        c3 >= '0' && c3 <= '9')
    {
        year = (c0 - '0') * 1000 + (c1 - '0') * 100 + (c2 - '0') * 10 + (c3 - '0');
        if (utf8_extract_char(&pCur) == '-')
        {
            yywchar m0 = utf8_extract_char(&pCur);
            yywchar m1 = utf8_extract_char(&pCur);
            if (m0 >= '0' && m0 <= '9' && m1 >= '0' && m1 <= '9')
            {
                month = (m0 - '0') * 10 + (m1 - '0');
                if (utf8_extract_char(&pCur) == '-')
                {
                    yywchar d0 = utf8_extract_char(&pCur);
                    yywchar d1 = utf8_extract_char(&pCur);
                    if (d0 >= '0' && d0 <= '9' && d1 >= '0' && d1 <= '9')
                    {
                        day = (d0 - '0') * 10 + (d1 - '0');
                        if (utf8_extract_char(&pCur) == 'T')
                        {
                            yywchar h0 = utf8_extract_char(&pCur);
                            yywchar h1 = utf8_extract_char(&pCur);
                            if (h0 >= '0' && h0 <= '9' && h1 >= '0' && h1 <= '9')
                            {
                                hour = (h0 - '0') * 10 + (h1 - '0');
                                if (utf8_extract_char(&pCur) == ':')
                                {
                                    yywchar mi0 = utf8_extract_char(&pCur);
                                    yywchar mi1 = utf8_extract_char(&pCur);
                                    if (mi0 >= '0' && mi0 <= '9' && mi1 >= '0' && mi1 <= '9')
                                    {
                                        minute = (mi0 - '0') * 10 + (mi1 - '0');
                                        if (utf8_extract_char(&pCur) == ':')
                                        {
                                            yywchar s0 = utf8_extract_char(&pCur);
                                            yywchar s1 = utf8_extract_char(&pCur);
                                            if (s0 >= '0' && s0 <= '9' && s1 >= '0' && s1 <= '9')
                                            {
                                                second = (s0 - '0') * 10 + (s1 - '0');
                                                if (utf8_extract_char(&pCur) == ':')
                                                {
                                                    yywchar ms0 = utf8_extract_char(&pCur);
                                                    yywchar ms1 = utf8_extract_char(&pCur);
                                                    yywchar ms2 = utf8_extract_char(&pCur);
                                                    if (ms0 >= '0' && ms0 <= '9' &&
                                                        ms1 >= '0' && ms1 <= '9' &&
                                                        ms2 >= '0' && ms2 <= '9')
                                                    {
                                                        ms = (ms0 - '0') * 100 + (ms1 - '0') * 10 + (ms2 - '0');
                                                        yywchar tz = utf8_extract_char(&pCur);
                                                        if (tz == '+' || tz == '-')
                                                        {
                                                            tzSign = (tz == '-') ? -1 : 1;
                                                            yywchar tzh0 = utf8_extract_char(&pCur);
                                                            yywchar tzh1 = utf8_extract_char(&pCur);
                                                            if (tzh0 >= '0' && tzh0 <= '9' && tzh1 >= '0' && tzh1 <= '9')
                                                            {
                                                                tzHour = (tzh0 - '0') * 10 + (tzh1 - '0');
                                                                if (utf8_extract_char(&pCur) == ':')
                                                                {
                                                                    yywchar tzm0 = utf8_extract_char(&pCur);
                                                                    yywchar tzm1 = utf8_extract_char(&pCur);
                                                                    if (tzm0 >= '0' && tzm0 <= '9' && tzm1 >= '0' && tzm1 <= '9')
                                                                    {
                                                                        tzMin = (double)((tzm0 - '0') * 10 + (tzm1 - '0'));
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    double dayVal = MakeDay((double)year, (double)(month - 1), (double)day);
    double timeVal = MakeTime((double)hour, (double)minute, (double)second, (double)ms);
    double dateVal = MakeDate(dayVal, timeVal);
    double tzVal = MakeTime((double)tzHour, tzMin, 0.0, 0.0);

    Result.kind = VALUE_REAL;
    Result.val = dateVal + (double)tzSign * tzVal;
}

void JS_Date_constructor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    double val = 0.0;

    if (argc == 1)
    {
        if (arg[0].kind == VALUE_STRING)
        {
            RValue parsed;
            JS_Date_parse(parsed, selfinst, otherinst, argc, arg);
            val = parsed.val;
        }
        else
        {
            val = YYGetReal(arg, 0);
        }
    }
    else if (argc == 0)
    {
        val = DateGetNow();
    }
    else
    {
        double y  = YYGetReal(arg, 0);
        double m  = YYGetReal(arg, 1);
        double dt = (argc >= 3) ? YYGetReal(arg, 2) : 1.0;
        double h  = (argc >= 4) ? YYGetReal(arg, 3) : 0.0;
        double mn = (argc >= 5) ? YYGetReal(arg, 4) : 0.0;
        double s  = (argc >= 6) ? YYGetReal(arg, 5) : 0.0;
        double ms = (argc >= 7) ? YYGetReal(arg, 6) : 0.0;

        if (!isnan(y) && y >= 0.0 && y <= 99.0)
        {
            y += 1900.0;
        }

        if (!g_fThrownExceptionUnwinding)
        {
            double dayVal = MakeDay(y, m, dt);
            double timeVal = MakeTime(h, mn, s, ms);
            val = TimeClip(UTC(MakeDate(dayVal, timeVal)));
        }
    }

    JS_Date_create(Result, selfinst, otherinst, argc, arg, val);
}

void JS_DateCall(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    RValue dateObj;
    JS_Date_constructor(dateObj, selfinst, otherinst, argc, arg);
    F_JS_ToString(Result, &dateObj);
    FREE_RValue(&dateObj);
}

void JS_Date_now(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;
    (void)argc;
    (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = DateGetNow();
}

void JS_Date_UTC(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst;
    (void)otherinst;

    double y  = (argc >= 1) ? YYGetReal(arg, 0) : 0.0;
    double m  = (argc >= 2) ? YYGetReal(arg, 1) : 0.0;
    double dt = (argc >= 3) ? YYGetReal(arg, 2) : 1.0;
    double h  = (argc >= 4) ? YYGetReal(arg, 3) : 0.0;
    double mn = (argc >= 5) ? YYGetReal(arg, 4) : 0.0;
    double s  = (argc >= 6) ? YYGetReal(arg, 5) : 0.0;
    double ms = (argc >= 7) ? YYGetReal(arg, 6) : 0.0;

    if (!isnan(y) && y >= 0.0 && y <= 99.0)
    {
        y += 1900.0;
    }

    Result.kind = VALUE_REAL;
    Result.val = TimeClip(MakeDate(MakeDay(y, m, dt), MakeTime(h, mn, s, ms)));
}

void JS_Date_toISOString(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst;
    (void)argc;
    (void)arg;

    RValue* pPrim = selfinst->FindValue("[[PrimitiveValue]]");
    if (pPrim != NULL)
    {
        double t = pPrim->val;
        char buf[1024];
        snprintf(
            buf,
            sizeof(buf),
            "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ",
            (int)YearFromTime(t),
            (int)MonthFromTime(t) + 1,
            (int)DateFromTime(t),
            (int)HourFromTime(t),
            (int)MinFromTime(t),
            (int)SecFromTime(t),
            (int)msFromTime(t)
        );
        YYSetString(&Result, buf);
    }
    else
    {
        JSThrowRangeError("NoMessage");
    }
}

void JS_DateObjectSetup()
{
    g_Nan = NAN;

    RValue protoVal;
    YYSetInstance(&protoVal);
    YYObjectBase* pProto = protoVal.pObj;
    pProto->m_prototype = g_YYJSStandardBuiltInObjectPrototype;
    DeterminePotentialRoot(pProto, g_YYJSStandardBuiltInObjectPrototype);
    pProto->m_class = "Date";
    pProto->m_flags |= EOBF_EXTENSIBLE;
    pProto->m_getOwnProperty = JS_DefaultGetOwnProperty;
    pProto->m_deleteProperty = JS_DeleteProperty;
    pProto->m_defineOwnProperty = JS_DefineOwnProperty_Internal;
    JS_Standard_Builtin_Date_Prototype = pProto;

    pProto->Add("toString",           (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toDateString",       (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toTimeString",       (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toLocaleString",     (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toLocaleDateString", (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toLocaleTimeString", (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("valueOf",            (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getTime",            (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getFullYear",        (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getUTCFullYear",     (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getMonth",           (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getUTCMonth",        (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getDate",            (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getUTCDate",         (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getDay",             (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getUTCDay",          (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getHours",           (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getUTCHours",        (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getMinutes",         (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getUTCMinutes",      (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getSeconds",         (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getUTCSeconds",      (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getMilliseconds",    (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getUTCMilliseconds", (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("getTimezoneOffset",  (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setTime",            (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setMilliseconds",    (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setUTCMilliseconds", (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setSeconds",         (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setUTCSeconds",      (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setMinutes",         (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setUTCMinutes",      (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setHours",           (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setUTCHours",        (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setDate",            (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setUTCDate",         (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setMonth",           (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setUTCMonth",        (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setFullYear",        (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("setUTCFullYear",     (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toUTCString",        (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toISOString",        (YYObjectBase*)JS_SetupFunction(JS_Date_toISOString,     0, false), JS_BUILTIN_PROPERTY_DEFAULT);
    pProto->Add("toJSON",             (YYObjectBase*)JS_SetupFunction(JS_Global_unimplemented, 0, false), JS_BUILTIN_PROPERTY_DEFAULT);

    CScriptRef* pDateCtor = JS_SetupFunction(JS_DateCall, 7, false);
    pDateCtor->m_construct = JS_Date_constructor;
    pDateCtor->Add("now",   (YYObjectBase*)JS_SetupFunction(JS_Date_now,   0, false), 0);
    pDateCtor->Add("UTC",   (YYObjectBase*)JS_SetupFunction(JS_Date_UTC,   7, false), 0);
    pDateCtor->Add("parse", (YYObjectBase*)JS_SetupFunction(JS_Date_parse, 0, false), 0);

    pProto->Add("constructor", (YYObjectBase*)pDateCtor, 0);

    RValue* pProtoSlot = pDateCtor->GetYYVar(0);
    pProtoSlot->pObj = JS_Standard_Builtin_Date_Prototype;
    DeterminePotentialRoot(pDateCtor, JS_Standard_Builtin_Date_Prototype);
    pProtoSlot->kind = VALUE_OBJECT;
    pProtoSlot->flags = JS_BUILTIN_PROPERTY_DEFAULT;

    g_pGlobal->Add("Date", (YYObjectBase*)pDateCtor, 0);
}
