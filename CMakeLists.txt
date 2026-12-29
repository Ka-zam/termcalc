cmake_minimum_required(VERSION 3.21)

# Select clang > 16 for aarch64 (must be before project())
execute_process(
    COMMAND uname -m
    OUTPUT_VARIABLE HOST_ARCH
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(HOST_ARCH MATCHES "aarch64|arm64")
    # Find clang versions > 16
    find_program(CLANG_20 clang-20)
    find_program(CLANG_19 clang-19)
    find_program(CLANG_18 clang-18)
    find_program(CLANG_17 clang-17)
    find_program(CLANG_GENERIC clang)

    # Prefer newer versions
    if(CLANG_20)
        set(CMAKE_C_COMPILER ${CLANG_20})
    elseif(CLANG_19)
        set(CMAKE_C_COMPILER ${CLANG_19})
    elseif(CLANG_18)
        set(CMAKE_C_COMPILER ${CLANG_18})
    elseif(CLANG_17)
        set(CMAKE_C_COMPILER ${CLANG_17})
    elseif(CLANG_GENERIC)
        # Check generic clang version
        execute_process(
            COMMAND ${CLANG_GENERIC} --version
            OUTPUT_VARIABLE CLANG_VERSION_OUTPUT
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        string(REGEX MATCH "[0-9]+" CLANG_MAJOR_VERSION "${CLANG_VERSION_OUTPUT}")
        if(CLANG_MAJOR_VERSION GREATER 16)
            set(CMAKE_C_COMPILER ${CLANG_GENERIC})
        endif()
    endif()

    if(CMAKE_C_COMPILER)
        message(STATUS "Selected ${CMAKE_C_COMPILER} for aarch64")
    else()
        message(WARNING "No clang > 16 found for aarch64, using default compiler")
    endif()
endif()

project(termcalc LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Find libreadline
# macOS ships libedit under the readline name, which lacks rl_bind_keyseq and
# the history-search functions. Look for GNU readline from Homebrew first.
set(READLINE_HINTS "")
if(APPLE)
    find_program(BREW_EXECUTABLE brew)
    if(BREW_EXECUTABLE)
        execute_process(
            COMMAND ${BREW_EXECUTABLE} --prefix readline
            OUTPUT_VARIABLE BREW_READLINE_PREFIX
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    endif()
    list(APPEND READLINE_HINTS
        ${BREW_READLINE_PREFIX}
        /opt/homebrew/opt/readline
        /usr/local/opt/readline
    )
endif()

find_library(READLINE_LIBRARY readline HINTS ${READLINE_HINTS} PATH_SUFFIXES lib REQUIRED)
find_path(READLINE_INCLUDE_DIR readline/readline.h HINTS ${READLINE_HINTS} PATH_SUFFIXES include REQUIRED)

if(NOT READLINE_LIBRARY)
    message(FATAL_ERROR "libreadline not found. Please install libreadline-dev")
endif()

if(APPLE AND READLINE_LIBRARY MATCHES "\\.sdk/|^/usr/lib/")
    message(FATAL_ERROR
        "Only the system libedit was found (${READLINE_LIBRARY}), which is not GNU readline. "
        "Install it with: brew install readline")
endif()

message(STATUS "Found readline: ${READLINE_LIBRARY}")

add_executable(c termcalc.c)
target_include_directories(c PRIVATE ${READLINE_INCLUDE_DIR})
target_link_libraries(c PRIVATE m ${READLINE_LIBRARY})

include(CTest)

if(BUILD_TESTING)
    function(add_termcalc_test name expression expected)
        add_test(NAME ${name} COMMAND c "${expression}")
        set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "${expected}")
    endfunction()

    add_termcalc_test(constants_speed_of_light "c0" "299792458")
    add_termcalc_test(constants_vacuum_impedance "Z0" "376\\.730313")
    add_termcalc_test(constants_boltzmann "kB" "1\\.380649e-23")
    add_termcalc_test(constants_photon_energy "h*10e9/eV" "4\\.135667696")
    add_termcalc_test(constants_quantum_resistance "RK" "25812\\.80745")

    add_termcalc_test(rm1_default "rm1(100,5)" "^112\\.5[\r\n]")
    add_termcalc_test(rm1_epley_by_id "rm1(100,5,1)" "^116\\.666666667")
    add_termcalc_test(rm1_epley_by_name "rm1(100,5,\"Epley\")" "^116\\.666666667")
    add_termcalc_test(rm1_brzycki "rm1(100,5,2)" "^112\\.5[\r\n]")
    add_termcalc_test(rm1_lombardi "rm1(100,5,3)" "^117\\.461894309")
    add_termcalc_test(rm1_oconnor "rm1(100,10,\"O'Connor\")" "^125[\r\n]")
    add_termcalc_test(rm1_lander "rm1(100,10,5)" "^134\\.070362808")
    add_termcalc_test(rm1_mayhew "rm1(100,5,6)" "^119\\.010680452")
    add_termcalc_test(rm1_wathen "rm1(100,5,'wathen')" "^116\\.582505291")
    add_termcalc_test(rm1_maximal_single "rm1(102.5,1,6)" "^102\\.5[\r\n]")

    add_test(NAME rm1_fractional_reps COMMAND c "rm1(100,2.5)")
    add_test(NAME rm1_invalid_weight COMMAND c "rm1(0,5)")
    add_test(NAME rm1_brzycki_limit COMMAND c "rm1(100,37)")
    add_test(NAME rm1_lander_limit COMMAND c "rm1(100,38,\"lander\")")
    add_test(NAME rm1_extra_argument COMMAND c "rm1(100,5,2,3)")
    add_test(NAME rm1_unknown_method COMMAND c "rm1(100,1,\"unknown\")")
    add_test(NAME rm1_fractional_method COMMAND c "rm1(100,5,1.5)")
    add_test(NAME rm1_method_out_of_range COMMAND c "rm1(100,5,8)")
    add_test(NAME rm1_removed_function COMMAND c "rm1_epley(100,5)")
    set_tests_properties(rm1_fractional_reps rm1_invalid_weight rm1_brzycki_limit
        rm1_lander_limit rm1_extra_argument rm1_unknown_method rm1_fractional_method
        rm1_method_out_of_range rm1_removed_function PROPERTIES WILL_FAIL TRUE)

    include(tests.cmake)
endif()

# Run the tests before each commit (see .githooks/pre-commit)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
    find_package(Git QUIET)
    if(GIT_FOUND)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} config core.hooksPath .githooks
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        )
    endif()
endif()

# Optimize for speed
target_compile_options(c PRIVATE
    -O3
    -march=native
    -flto
    -Wall
    -Wextra
    -Wpedantic
)

target_link_options(c PRIVATE -flto)
if(APPLE)
    # Apple's ld rejects -s as obsolete; strip the binary after linking instead
    add_custom_command(TARGET c POST_BUILD COMMAND strip $<TARGET_FILE:c>)
else()
    target_link_options(c PRIVATE -s)
endif()

# Install to ~/.local/bin
install(TARGETS c DESTINATION $ENV{HOME}/.local/bin)

# Add zsh alias for noglob support (allows unquoted parens and *)
install(CODE "
    set(ZSHRC \"\$ENV{HOME}/.zshrc\")
    set(ZSH_ALIAS \"\\n# termcalc: disable glob expansion\\nalias c='noglob c'\\n\")

    if(EXISTS \"\${ZSHRC}\")
        file(READ \"\${ZSHRC}\" ZSHRC_CONTENT)
        string(FIND \"\${ZSHRC_CONTENT}\" \"termcalc\" ZSH_FOUND)
        if(ZSH_FOUND EQUAL -1)
            file(APPEND \"\${ZSHRC}\" \"\${ZSH_ALIAS}\")
            message(STATUS \"Added termcalc alias to ~/.zshrc\")
        else()
            message(STATUS \"termcalc already in ~/.zshrc\")
        endif()
    endif()
")
