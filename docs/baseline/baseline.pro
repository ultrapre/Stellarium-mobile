TEMPLATE = app
TARGET = core_baseline
CONFIG += console c++11
CONFIG -= app_bundle
QT += core gui
QT -= widgets
LIBS += -lz

INCLUDEPATH += ../../src ../../src/core ../../src/core/planetsephems ../../src/core/external/glues_stel/source ../../src/core/external/glues_stel/source/libtess
DEPENDPATH += ../../src/core
LIBS += -lz

# Keep the baseline in the same compilation mode as the mobile app.
DEFINES += PACKAGE_VERSION_NOSTR=0.13.0
DEFINES += MOBILE_GUI_VERSION_NOSTR=1.30.4

SOURCES += \
    baseline_main.cpp \
    projection_stubs.cpp \
    ../../src/core/VecMath.cpp \
    ../../src/core/StelUtils.cpp \
    ../../src/core/RefractionExtinction.cpp \
    ../../src/core/StelProjector.cpp \
    ../../src/core/StelProjectorClasses.cpp \
    ../../src/core/StelSphereGeometry.cpp \
    ../../src/core/StelVertexArray.cpp \
    ../../src/core/OctahedronPolygon.cpp \
    ../../src/core/StelJsonParser.cpp \
    ../../src/core/external/glues_stel/source/glues_error.c \
    ../../src/core/external/glues_stel/source/libtess/dict.c \
    ../../src/core/external/glues_stel/source/libtess/geom.c \
    ../../src/core/external/glues_stel/source/libtess/memalloc.c \
    ../../src/core/external/glues_stel/source/libtess/mesh.c \
    ../../src/core/external/glues_stel/source/libtess/normal.c \
    ../../src/core/external/glues_stel/source/libtess/priorityq.c \
    ../../src/core/external/glues_stel/source/libtess/render.c \
    ../../src/core/external/glues_stel/source/libtess/sweep.c \
    ../../src/core/external/glues_stel/source/libtess/tess.c \
    ../../src/core/external/glues_stel/source/libtess/tessmono.c \
    ../../src/core/planetsephems/vsop87.c \
    ../../src/core/planetsephems/elp82b.c \
    ../../src/core/planetsephems/pluto.c \
    ../../src/core/planetsephems/calc_interpolated_elements.c \
    ../../src/core/planetsephems/elliptic_to_rectangular.c \
    ../../src/core/planetsephems/gust86.c \
    ../../src/core/planetsephems/l12.c \
    ../../src/core/planetsephems/marssat.c \
    ../../src/core/planetsephems/tass17.c \
    ../../src/core/planetsephems/stellplanet.c \
    ../../src/core/planetsephems/precession.c \
    ../../src/core/planetsephems/sidereal_time.c

HEADERS += \
    ../../src/core/StelUtils.hpp \
    ../../src/core/VecMath.hpp \
    ../../src/core/StelProjector.hpp \
    ../../src/core/StelProjectorClasses.hpp \
    ../../src/core/RefractionExtinction.hpp \
    ../../src/core/planetsephems/stellplanet.h \
    ../../src/core/planetsephems/precession.h \
    ../../src/core/planetsephems/sidereal_time.h
