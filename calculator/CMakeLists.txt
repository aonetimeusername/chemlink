cmake_minimum_required(VERSION 3.15)
project(ChemLink C)
include(GenerateG3A)
find_package(Gint 2.9 REQUIRED)
add_executable(chemlink main.c font.c tasks.c phrases.c)
target_compile_options(chemlink PRIVATE -Wall -Wextra -Os)
target_link_libraries(chemlink Gint::Gint)
generate_g3a(TARGET chemlink OUTPUT "CHEMLINK.g3a" NAME "ChemLink"
  ICONS icon-uns.png icon-sel.png)
