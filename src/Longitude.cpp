#include "../Configuration.hpp"
#include "Utility.hpp"
#include "Longitude.hpp"

//////////////////////////////////////////////////////////////////////////////////////
//
// Longitude — Arduino-dependent overlay methods
// Pure arithmetic is in core::Longitude (src/core/types/Longitude.hpp/.cpp)
//
// -180..180 range, 0 is at the prime meridian (through Greenwich),
// negative going west, positive going east

Longitude::Longitude(const Longitude &other) : core::Longitude(other)
{
}

Longitude::Longitude(int h, int m, int s) : core::Longitude(h, m, s)
{
}

Longitude::Longitude(float inDegrees) : core::Longitude(inDegrees)
{
}

Longitude Longitude::ParseFromMeade(String const &s)
{
    Longitude result(0.0);
    LOG(DEBUG_MEADE, "[LONGITUDE]: Parse(%s)", s.c_str());

    // Use the DayTime code to parse it.
    ::DayTime dt = ::DayTime::ParseFromMeade(s);

    if ((s[0] == '-') || (s[0] == '+'))
    {
        // According to spec 2010.10, if a sign is present it is straight up longitude with east as negative.
        result.totalSeconds = -dt.getTotalSeconds();
    }
    else
    {
        // Meade 2010.10 defines the unsigned form as degrees WEST of Greenwich,
        // 0 to 360. This used to subtract from 180, placing the zero at the
        // antimeridian instead, which is not what any client means by it.
        result.totalSeconds = -dt.getTotalSeconds();
        if (result.totalSeconds <= -180L * 3600L)
        {
            result.totalSeconds += 360L * 3600L;
        }
    }
    result.checkHours();

    LOG(DEBUG_MEADE, "[LONGITUDE]: Parse(%s) -> %s = %ls", s.c_str(), result.ToString(), result.getTotalSeconds());
    return result;
}

char achBufLong[32];

const char *Longitude::ToString() const
{
    long secs = totalSeconds;
    if (secs < 0)
    {
        secs += 360L * 3600L;
    }

    String totalDegs = String(1.0f * labs(totalSeconds) / 3600.0f, 2);
    String degs      = String(1.0f * secs / 3600.0f, 2);
    strcpy(achBufLong, degs.c_str());
    strcat(achBufLong, " (");
    strcat(achBufLong, totalDegs.c_str());
    strcat(achBufLong, (totalSeconds < 0) ? "W)" : "E)");
    return achBufLong;
}

const char *Longitude::formatString(char *targetBuffer, const char *format, long *) const
{
    long secs = labs(totalSeconds);

    long degs = secs / 3600;
    secs      = secs - degs * 3600;
    long mins = secs / 60;
    secs      = secs - mins * 60;
    if (totalSeconds < 0)
    {
        degs = -degs;
    }

    return formatStringImpl(targetBuffer, format, '\0', degs, mins, secs);
}

const char *Longitude::formatStringForMeade(char *targetBuffer) const
{
    LOG(DEBUG_MEADE, "[LONGITUDE] Format %l for Meade", totalSeconds);
    long secs = labs(totalSeconds);

    long degs = secs / 3600;
    secs      = secs - degs * 3600;
    long mins = secs / 60;
    secs      = secs - mins * 60;
    LOG(DEBUG_MEADE, "[LONGITUDE] Degs is %l, Mins is %l", degs, mins);

    // Since internal storage is actual longitude, Meade is negated
    if (totalSeconds > 0)
    {
        // Since we already inverted it when it was negative (by using ABS a few
        // lines above here), we only invert it if it is positive.
        degs = -degs;
    }

    LOG(DEBUG_MEADE, "[LONGITUDE] Inverted Degs, now %l, Mins is %l", degs, mins);

    return formatStringImpl(targetBuffer, "{+}{d}*{m}", '\0', degs, mins, secs);
}
