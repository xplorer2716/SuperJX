# SPDX-License-Identifier: AGPL-3.0-or-later
# Libraries that a Windows file needs: none may be the C++ runtime of Microsoft (RQ-BLD-013, DEC-BLD-011).
# Usage: cmake -DDUMPBIN=<dumpbin> -DFILE=<file> -P WindowsImportsTest.cmake
cmake_minimum_required(VERSION 3.25)

execute_process(COMMAND "${DUMPBIN}" -nologo -dependents "${FILE}" OUTPUT_VARIABLE imports COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "${imports}")
string(TOUPPER "${imports}" imports)
if(NOT imports MATCHES "KERNEL32\\.DLL")
    message(FATAL_ERROR "The list of the libraries was not read")
endif()
if(imports MATCHES "(MSVCP|VCRUNTIME|UCRTBASE|API-MS-WIN-CRT)[^ \r\n]*")
    message(FATAL_ERROR "${CMAKE_MATCH_0} must be installed for this file to start")
endif()
