cmake_minimum_required(VERSION 3.25)
project(tvhome360 C)

add_executable(tvhome360 main.c)
set_target_properties(tvhome360 PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
target_compile_options(tvhome360 PRIVATE -Wall -Wextra -Werror)

# Empacota o executável como um título XEX usando o SDK de código aberto xsdk.
xsdk_add_xex(tvhome360)
