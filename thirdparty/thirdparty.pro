TEMPLATE = subdirs

include(../entropypianotuner_config.pri)

# note: double sub dirs are required to disable conflict with system
#       library headers (e.g. linux systems)

dirent {
    SUBDIRS += dirent
}

fftw3 {
    !contains(EPT_THIRDPARTY_CONFIG, system_fftw3) {
        SUBDIRS += fftw3
    }
}

libuv {
    !contains(EPT_THIRDPARTY_CONFIG, system_libuv) {
        SUBDIRS += libuv
    }
}

# qwt-lib removed: replaced with native Qt6 QPainter plot widget

winrtbridge {
    SUBDIRS += winrtbridge
}

SUBDIRS += tp3log/tp3log
