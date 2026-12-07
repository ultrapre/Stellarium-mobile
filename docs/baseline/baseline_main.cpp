// Numerical regression baseline for the Stellarium-mobile 0.13.x kernel.
//
// This program is deliberately self-contained: it compiles the real mobile
// sources (StelUtils, VecMath, StelProjector[Classes], RefractionExtinction
// and the planetsephems C files) and prints a deterministic JSON document.
// It is NOT part of the mobile application build.
//
// All inputs are fixed.  Re-running after a backport produces a diffable
// document; run_baseline.ps1 compares it against baseline.json.

#include <cmath>
#include <cstdio>

#include <QCoreApplication>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QTextStream>

#include "StelUtils.hpp"
#include "VecMath.hpp"
#include "RefractionExtinction.hpp"
#include "StelProjectorClasses.hpp"

extern "C" {
#include "planetsephems/stellplanet.h"
#include "planetsephems/precession.h"
#include "planetsephems/sidereal_time.h"
}

namespace
{
QTextStream out(stdout);

QString num(double v)
{
    if (std::isnan(v))
        return QStringLiteral("\"nan\"");
    if (std::isinf(v))
        return v > 0 ? QStringLiteral("\"inf\"") : QStringLiteral("\"-inf\"");
    // 15 significant digits keeps every double bit pattern visible in the
    // report while suppressing locale-dependent formatting.
    return QString::number(v, 'g', 17);
}

QString str(const QString& s)
{
    QString e = s;
    e.replace('\\', "\\\\").replace('"', "\\\"");
    return QStringLiteral("\"") + e + QStringLiteral("\"");
}

struct Body
{
    const char* name;
    void (*func)(double, double[3], double[3], void*);
};

const Body bodies[] = {
    { "Moon", get_lunar_parent_coordsv },
    { "Mercury", get_mercury_helio_coordsv },
    { "Venus", get_venus_helio_coordsv },
    { "Earth", get_earth_helio_coordsv },
    { "Mars", get_mars_helio_coordsv },
    { "Jupiter", get_jupiter_helio_coordsv },
    { "Saturn", get_saturn_helio_coordsv },
    { "Uranus", get_uranus_helio_coordsv },
    { "Neptune", get_neptune_helio_coordsv },
    { "Pluto", get_pluto_helio_coordsv }
};

void printVec(const char* key, const Vec3d& v)
{
    out << str(key) << ":[" << num(v[0]) << "," << num(v[1]) << "," << num(v[2]) << "]";
}

Vec3d vsop87ToJ2000(const Vec3d& v)
{
    // Same constants as StelCore::matJ2000ToVsop87.
    static const Mat4d m = Mat4d::xrotation(-23.4392803055555555556 * M_PI / 180.0)
                         * Mat4d::zrotation(0.0000275 * M_PI / 180.0);
    return m.transpose().multiplyWithoutTranslation(v);
}

void printRaDec(const char* key, const Vec3d& vsop87Geo)
{
    const Vec3d e = vsop87ToJ2000(vsop87Geo);
    double ra = 0.0, dec = 0.0;
    StelUtils::rectToSphe(&ra, &dec, e);
    out << str(key) << ":{\"vec\":[" << num(e[0]) << "," << num(e[1]) << "," << num(e[2])
        << "],\"ra_rad\":" << num(ra) << ",\"dec_rad\":" << num(dec)
        << ",\"dist_au\":" << num(e.length()) << "}";
}

void printExtinction(double altDeg)
{
    const float cosZ = float(std::sin(altDeg * M_PI / 180.0));
    Extinction def;
    Extinction zero;
    zero.setUndergroundExtinctionMode(Extinction::UndergroundExtinctionZero);
    Extinction max;
    max.setUndergroundExtinctionMode(Extinction::UndergroundExtinctionMax);
    Extinction mirror;
    mirror.setUndergroundExtinctionMode(Extinction::UndergroundExtinctionMirror);

    out << "{\"alt_deg\":" << num(altDeg)
        << ",\"default_apparent\":" << num(def.airmass(cosZ, true))
        << ",\"default_geometric\":" << num(def.airmass(cosZ, false))
        << ",\"zero\":" << num(zero.airmass(cosZ, true))
        << ",\"max\":" << num(max.airmass(cosZ, true))
        << ",\"mirror\":" << num(mirror.airmass(cosZ, true)) << "}";
}

class MercatorCapProbe : public StelProjectorMercator
{
public:
    MercatorCapProbe()
        : StelProjectorMercator(StelProjector::ModelViewTranformP(new Mat4dTransform(Mat4d::identity())))
    {
    }

    void setup(int w, int h, float fovDeg)
    {
        flipHorz = 1.f;
        flipVert = 1.f;
        maskType = MaskNone;
        zNear = 0.1f;
        oneOverZNearMinusZFar = 1.f / (zNear - 100.f);
        viewportXywh = Vec4i(0, 0, w, h);
        viewportCenter = Vec2f(0.5f * w, 0.5f * h);
        viewportFovDiameter = float(w < h ? w : h);
        gravityLabels = false;
        defautAngleForGravityText = 0.f;
        devicePixelsPerPixel = 1.f;
        pixelPerRad = 0.5f * viewportFovDiameter / fovToViewScalingFactor(fovDeg * (M_PI / 360.f));
        computeBoundingCap();
    }

    double apertureDeg() const
    {
        double d = boundingCap.d;
        if (d > 1.0) d = 1.0;
        if (d < -1.0) d = -1.0;
        return std::acos(d) * 180.0 / M_PI;
    }

    Vec3d normal() const { return boundingCap.n; }
};

void printProjectionCap()
{
    const int sizes[][2] = { {1920, 1080}, {1920, 1080}, {800, 600}, {256, 256} };
    const double fovs[] = { 60.0, 1.0, 0.1, 0.01 };
    out << "\"projection_cap\":[";
    for (int i = 0; i < 4; ++i)
    {
        if (i) out << ",";
        MercatorCapProbe probe;
        probe.setup(sizes[i][0], sizes[i][1], float(fovs[i]));
        const Vec3d n = probe.normal();
        out << "{\"w\":" << sizes[i][0] << ",\"h\":" << sizes[i][1]
            << ",\"fov_deg\":" << num(fovs[i])
            << ",\"cap_d\":" << num(probe.getBoundingCap().d)
            << ",\"cap_aperture_deg\":" << num(probe.apertureDeg())
            << ",\"cap_n\":[" << num(n[0]) << "," << num(n[1]) << "," << num(n[2]) << "]}";
    }
    out << "],\n";
}

void printProjection()
{
    StelProjector::ModelViewTranformP mv;
    StelProjectorMercator mercator(mv);

    out << "\"projection\":{\"mercator_forward\":[";
    const double fwdCases[][3] = {
        { 1.0, 0.0, 0.0 }, { 0.0, 0.0, 1.0 }, { 0.0, 0.0, -1.0 },
        { 1.0, 1.0, 1.0 }, { 0.3, -0.7, 0.2 }, { 0.0, 0.999, 0.0447 },
        { 0.0, 1.0, 0.0 }, { 0.0, -1.0, 0.0 }
    };
    for (int i = 0; i < int(sizeof(fwdCases) / sizeof(fwdCases[0])); ++i)
    {
        if (i) out << ",";
        Vec3d original(fwdCases[i][0], fwdCases[i][1], fwdCases[i][2]);
        original.normalize();
        Vec3f p(float(fwdCases[i][0]), float(fwdCases[i][1]), float(fwdCases[i][2]));
        const bool ok = mercator.forward(p);

        // Feed the projected values straight back into backward(); this checks
        // the projection math as well as the validity predicate.
        Vec3d b(p[0], p[1], p[2]);
        const bool backOk = mercator.backward(b);

        double angleDeg = std::nan("");
        const double blen = b.length();
        if (std::isfinite(blen) && blen > 1e-12)
        {
            Vec3d bn = b;
            bn.normalize();
            double dot = original.dot(bn);
            if (dot > 1.0) dot = 1.0;
            if (dot < -1.0) dot = -1.0;
            angleDeg = std::acos(dot) * 180.0 / M_PI;
        }

        out << "{\"in\":[" << num(fwdCases[i][0]) << "," << num(fwdCases[i][1]) << "," << num(fwdCases[i][2]) << "]"
            << ",\"ok\":" << (ok ? "true" : "false")
            << ",\"out\":[" << num(p[0]) << "," << num(p[1]) << "," << num(p[2]) << "]"
            << ",\"backward_ok\":" << (backOk ? "true" : "false")
            << ",\"roundtrip_deg\":" << num(angleDeg) << "}";
    }
    out << "],\"mercator_backward_validity\":[";

    const double validityCases[][2] = {
        { 0.0, 0.0 }, { 0.0, 1.5 }, { 0.0, M_PI / 2.0 }, { 0.0, 1.6 },
        { 0.0, 3.0 }, { 0.0, -3.0 }, { 0.0, 10.0 },
        { M_PI, 0.0 }, { -M_PI, 0.0 }, { 3.1415926, 0.0 }
    };
    for (int i = 0; i < int(sizeof(validityCases) / sizeof(validityCases[0])); ++i)
    {
        if (i) out << ",";
        Vec3d v(validityCases[i][0], validityCases[i][1], 0.0);
        const bool ok = mercator.backward(v);
        out << "{\"x\":" << num(validityCases[i][0])
            << ",\"y\":" << num(validityCases[i][1])
            << ",\"ok\":" << (ok ? "true" : "false")
            << ",\"out\":[" << num(v[0]) << "," << num(v[1]) << "," << num(v[2]) << "]}";
    }
    out << "]},\n";
}

void printSidereal(double jd)
{
    out << "{\"jd\":" << num(jd)
        << ",\"gmst_deg\":" << num(get_mean_sidereal_time(jd, jd))
        << ",\"gast_deg\":" << num(get_apparent_sidereal_time(jd, jd))
        << ",\"mean_obliquity_deg\":" << num(getPrecessionAngleVondrakEpsilon(jd) * 180.0 / M_PI)
        << "}";
}

void printRefraction(double azDeg, double altDeg, float pressure, float temperature)
{
    Refraction refr;
    refr.setPressure(pressure);
    refr.setTemperature(temperature);
    Vec3d v;
    StelUtils::spheToRect(azDeg * M_PI / 180.0, altDeg * M_PI / 180.0, v);
    const Vec3d original = v;
    refr.forward(v);
    double az2 = 0.0, alt2 = 0.0;
    StelUtils::rectToSphe(&az2, &alt2, v);
    out << "{\"az_in_deg\":" << num(azDeg) << ",\"alt_in_deg\":" << num(altDeg)
        << ",\"pressure_mbar\":" << num(pressure) << ",\"temp_c\":" << num(temperature)
        << ",\"forward_vec\":[" << num(v[0]) << "," << num(v[1]) << "," << num(v[2]) << "]"
        << ",\"forward_len\":" << num(v.length())
        << ",\"forward_alt_deg\":" << num(alt2 * 180.0 / M_PI)
        << ",\"forward_az_deg\":" << num(az2 * 180.0 / M_PI)
        << ",\"input_len\":" << num(original.length()) << "},";

    // backward(forward(x)) is not an exact inverse, but its residual is a
    // stable characteristic of the current implementation.
    Vec3d w = v;
    refr.backward(w);
    double az3 = 0.0, alt3 = 0.0;
    StelUtils::rectToSphe(&az3, &alt3, w);
    out << "{\"backward_vec\":[" << num(w[0]) << "," << num(w[1]) << "," << num(w[2]) << "]"
        << ",\"backward_len\":" << num(w.length())
        << ",\"backward_alt_deg\":" << num(alt3 * 180.0 / M_PI)
        << ",\"backward_az_deg\":" << num(az3 * 180.0 / M_PI) << "}";
}

// Annual sun rise/transit/set for a fixed site, computed by sampling the
// kernel ephemeris + gmst.  This is a derived metric, not a kernel routine.
void printRiseTransitSet(const char* label, double jd0, double latDeg, double lonDeg)
{
    const double step = 10.0 / (24.0 * 60.0); // 10 minutes
    double prevAlt = 0.0;
    double prevJd = jd0;
    bool havePrev = false;
    double rise = -1.0, set = -1.0, transitJd = -1.0, maxAlt = -1e9;

    for (double jd = jd0; jd <= jd0 + 1.0; jd += step)
    {
        double xyz[3];
        double dummyVel[3];
        get_earth_helio_coordsv(jd, xyz, dummyVel, Q_NULLPTR);
        Vec3d earth(xyz[0], xyz[1], xyz[2]);
        Vec3d sun = -earth;
        Vec3d e = vsop87ToJ2000(sun);
        double ra = 0.0, dec = 0.0;
        StelUtils::rectToSphe(&ra, &dec, e);
        const double lst = get_mean_sidereal_time(jd, jd) * M_PI / 180.0 + lonDeg * M_PI / 180.0;
        const double H = lst - ra;
        const double lat = latDeg * M_PI / 180.0;
        const double alt = std::asin(std::sin(dec) * std::sin(lat)
                                   + std::cos(dec) * std::cos(lat) * std::cos(H));
        if (alt > maxAlt) { maxAlt = alt; transitJd = jd; }
        if (havePrev && prevAlt < 0.0 && alt >= 0.0) rise = jd;
        if (havePrev && prevAlt >= 0.0 && alt < 0.0) set = jd;
        prevAlt = alt;
        prevJd = jd;
        havePrev = true;
    }
    Q_UNUSED(prevJd);
    out << "{\"label\":" << str(label) << ",\"jd0\":" << num(jd0)
        << ",\"lat_deg\":" << num(latDeg) << ",\"lon_deg\":" << num(lonDeg)
        << ",\"sun_rise_jd\":" << num(rise)
        << ",\"sun_transit_jd\":" << num(transitJd)
        << ",\"sun_set_jd\":" << num(set)
        << ",\"sun_max_alt_deg\":" << num(maxAlt * 180.0 / M_PI) << "}";
}

void printMoonPhase(double jd)
{
    double moonXyz[3];
    double earthXyz[3];
    double dummyVel[3];
    get_lunar_parent_coordsv(jd, moonXyz, dummyVel, Q_NULLPTR);
    get_earth_helio_coordsv(jd, earthXyz, dummyVel, Q_NULLPTR);
    const Vec3d moon(moonXyz[0], moonXyz[1], moonXyz[2]);
    const Vec3d sun(-earthXyz[0], -earthXyz[1], -earthXyz[2]);
    double moonLon = 0.0, moonLat = 0.0, sunLon = 0.0, sunLat = 0.0;
    StelUtils::rectToSphe(&moonLon, &moonLat, moon);
    StelUtils::rectToSphe(&sunLon, &sunLat, sun);
    double dLon = std::fmod(moonLon - sunLon, 2.0 * M_PI);
    if (dLon < 0.0) dLon += 2.0 * M_PI;
    // Illuminated fraction from the phase angle (0 = new, 1 = full).
    const double elong = dLon > M_PI ? 2.0 * M_PI - dLon : dLon;
    const double illum = 0.5 * (1.0 - std::cos(elong));
    out << "{\"jd\":" << num(jd)
        << ",\"moon_lon_rad\":" << num(moonLon)
        << ",\"moon_lat_rad\":" << num(moonLat)
        << ",\"sun_lon_rad\":" << num(sunLon)
        << ",\"elong_rad\":" << num(elong)
        << ",\"illuminated_fraction\":" << num(illum) << "}";
}
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    out << "{\n";
    out << "\"kernel\":{\"mobile_version_macro\":\"0.13.0\","
           "\"mobile_app_version\":\"1.30.4\","
           "\"pc_reference\":\"v26.3-108-gb076780a66\"},\n";

    // -------- Julian date conversions -------------------------------------
    out << "\"julian_dates\":[";
    struct DateCase { int y, m, d, h, mi, s; };
    const DateCase dates[] = {
        { 2000, 1, 1, 12, 0, 0 },
        { 2000, 1, 1, 0, 0, 0 },
        { 2026, 12, 7, 0, 0, 0 },
        { 2026, 12, 7, 23, 59, 59 },
        { 2026, 12, 8, 0, 0, 0 },
        { 1987, 4, 10, 19, 21, 0 },
        { 2014, 7, 19, 0, 0, 0 }
    };
    for (int i = 0; i < int(sizeof(dates) / sizeof(dates[0])); ++i)
    {
        if (i) out << ",";
        double jd = 0.0;
        const bool ok = StelUtils::getJDFromDate(&jd, dates[i].y, dates[i].m, dates[i].d,
                                                 dates[i].h, dates[i].mi, dates[i].s);
        out << "{\"input\":\"" << dates[i].y << "-" << dates[i].m << "-" << dates[i].d
            << "T" << dates[i].h << ":" << dates[i].mi << ":" << dates[i].s << "\""
            << ",\"ok\":" << (ok ? "true" : "false")
            << ",\"jd\":" << num(jd) << "}";
    }
    out << "],\n";

    // Values chosen around midnight to expose the day-rollover defect.
    const double jdCases[] = {
        2451545.0, 2451545.5, 2451544.9999999, 2451545.0000001,
        2440587.5, 2460000.4999999, 2460000.5, 2460000.5000001,
        2460001.9999999, 2415020.0, 2299160.5, 2299161.5,
        // Values that round up to the next midnight; these expose the
        // date/time rollover defect in StelUtils::getTimeFromJulianDay().
        std::nextafter(2451545.5, 0.0), std::nextafter(2460000.5, 0.0)
    };
    out << "\"julian_day_to_date\":[";
    for (int i = 0; i < int(sizeof(jdCases) / sizeof(jdCases[0])); ++i)
    {
        if (i) out << ",";
        int y = 0, m = 0, d = 0, h = 0, mi = 0, s = 0;
        StelUtils::getDateFromJulianDay(jdCases[i], &y, &m, &d);
        StelUtils::getTimeFromJulianDay(jdCases[i], &h, &mi, &s);
        out << "{\"jd\":" << num(jdCases[i])
            << ",\"date\":\"" << y << "-" << m << "-" << d << "\""
            << ",\"time\":\"" << h << ":" << mi << ":" << s << "\""
            << ",\"iso8601\":" << str(StelUtils::julianDayToISO8601String(jdCases[i])) << "}";
    }
    out << "],\n";

    // -------- DeltaT ------------------------------------------------------
    const double dtJds[] = { 2415020.5, 2433282.5, 2451545.0, 2459000.5, 2461000.5, 2465000.5 };
    out << "\"delta_t\":[";
    for (int i = 0; i < int(sizeof(dtJds) / sizeof(dtJds[0])); ++i)
    {
        if (i) out << ",";
        out << "{\"jd\":" << num(dtJds[i])
            << ",\"seconds\":" << num(StelUtils::getDeltaTByEspenakMeeus(dtJds[i])) << "}";
    }
    out << "],\n";

    // -------- Sidereal time / obliquity ----------------------------------
    out << "\"sidereal_time\":[";
    for (int i = 0; i < int(sizeof(jdCases) / sizeof(jdCases[0])); ++i)
    {
        if (i) out << ",";
        printSidereal(jdCases[i]);
    }
    out << "],\n";

    // -------- Ephemerides -------------------------------------------------
    const double ephemJds[] = { 2451545.0, 2459000.5, 2460000.25, 2461000.75, 2415020.5 };
    out << "\"ephemerides\":[";
    for (int j = 0; j < int(sizeof(ephemJds) / sizeof(ephemJds[0])); ++j)
    {
        if (j) out << ",";
        const double jd = ephemJds[j];
        double earthXyz[3];
        double dummyVel[3];
        get_earth_helio_coordsv(jd, earthXyz, dummyVel, Q_NULLPTR);
        const Vec3d earth(earthXyz[0], earthXyz[1], earthXyz[2]);

        out << "{\"jd\":" << num(jd) << ",\"bodies\":{";
        bool first = true;
        for (int i = 0; i < int(sizeof(bodies) / sizeof(bodies[0])); ++i)
        {
            if (!first) out << ",";
            first = false;
            double xyz[3];
            double xyzdot[3];
            bodies[i].func(jd, xyz, xyzdot, Q_NULLPTR);
            Vec3d helio(xyz[0], xyz[1], xyz[2]);
            Vec3d geo;
            if (QString(bodies[i].name) == "Moon")
                geo = helio; // ELP82B is geocentric relative to the Earth.
            else if (QString(bodies[i].name) == "Earth")
                geo = Vec3d(0.0, 0.0, 0.0);
            else
                geo = helio - earth;
            out << str(bodies[i].name) << ":{\"helio\":["
                << num(helio[0]) << "," << num(helio[1]) << "," << num(helio[2]) << "]";
            out << ",";
            if (QString(bodies[i].name) == "Earth")
                out << "\"geo_j2000\":null";
            else
                printRaDec("geo_j2000", geo);
            out << "}";
        }

        // Sun is the origin of the heliocentric VSOP87 frame.
        out << ",\"Sun\":{\"helio\":[0,0,0],";
        printRaDec("geo_j2000", Vec3d(-earth[0], -earth[1], -earth[2]));
        out << "}";
        out << "}}";
    }
    out << "],\n";

    // -------- Refraction --------------------------------------------------
    const double refrCases[][2] = {
        { 0.0, 90.0 }, { 0.0, 45.0 }, { 90.0, 10.0 }, { 180.0, 0.0 },
        { 270.0, -1.0 }, { 45.0, -3.0 }, { 123.0, -4.5 }, { 200.0, 30.0 }
    };
    out << "\"refraction\":[";
    bool firstRefr = true;
    const float pressures[] = { 1013.f, 850.f };
    const float temperatures[] = { 10.f, -10.f };
    for (int pi = 0; pi < 2; ++pi)
    {
        for (int ti = 0; ti < 2; ++ti)
        {
            for (int i = 0; i < int(sizeof(refrCases) / sizeof(refrCases[0])); ++i)
            {
                if (!firstRefr) out << ",";
                firstRefr = false;
                printRefraction(refrCases[i][0], refrCases[i][1],
                                pressures[pi], temperatures[ti]);
            }
        }
    }
    out << "],\n";

    // -------- Extinction --------------------------------------------------
    const double extAltCases[] = { 90.0, 45.0, 10.0, 0.0, -1.9, -2.1, -5.0, -10.0 };
    out << "\"extinction\":[";
    for (int i = 0; i < int(sizeof(extAltCases) / sizeof(extAltCases[0])); ++i)
    {
        if (i) out << ",";
        printExtinction(extAltCases[i]);
    }
    out << "],\n";

    // -------- Projections -------------------------------------------------
    printProjection();

    // -------- Projection bounding cap ------------------------------------
    printProjectionCap();

    // -------- Derived rise/transit/set and moon phase --------------------
    out << "\"derived\":{\"rise_transit_set\":[";
    printRiseTransitSet("Beijing 2026-06-21", 2461212.5, 39.9, 116.4);
    out << ",";
    printRiseTransitSet("Beijing 2026-12-21", 2461395.5, 39.9, 116.4);
    out << "],\"moon_phase\":[";
    const double phaseJds[] = { 2451545.0, 2459000.5, 2460000.25, 2461000.75 };
    for (int i = 0; i < int(sizeof(phaseJds) / sizeof(phaseJds[0])); ++i)
    {
        if (i) out << ",";
        printMoonPhase(phaseJds[i]);
    }
    out << "]}\n";

    out << "}\n";
    out.flush();
    return 0;
}
