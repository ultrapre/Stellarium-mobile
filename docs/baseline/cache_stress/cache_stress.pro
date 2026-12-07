TEMPLATE = app
TARGET = cache_stress
CONFIG += console c++11
CONFIG -= qt app_bundle

isEmpty(SRC): SRC = ../../../src/core/planetsephems

INCLUDEPATH += $$SRC ../../../src/core/planetsephems

SOURCES += \
    main.cpp \
    $$SRC/vsop87.c \
    $$SRC/marssat.c \
    $$SRC/calc_interpolated_elements.c \
    $$SRC/elliptic_to_rectangular.c
