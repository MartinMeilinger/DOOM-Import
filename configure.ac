AC_INIT([DOOM Import], [0.9-dev], [martin.meilinger@st.oth-regensburg.de], [doom_import-0.9-dev])

AC_CONFIG_SRCDIR([src/main.cpp])
#AC_CONFIG_HEADERS([config.h])
AC_CONFIG_AUX_DIR([auxx])

AM_INIT_AUTOMAKE([-Wall -Werror foreign])

AC_PROG_CXX
AC_LANG([C++])
AX_CXX_COMPILE_STDCXX([17])

AC_CHECK_HEADER_STDBOOL
AC_TYPE_UINT8_T
AC_TYPE_UINT32_T

AC_CHECK_HEADER([glm/glm.hpp],   [], [AC_MSG_ERROR([You need to install glm. On Debian-style distros this is libglm-dev.])])

AC_PROG_LN_S

AC_CONFIG_FILES([
    Makefile
    src/Makefile
    wad_files/Makefile
])
AC_OUTPUT
