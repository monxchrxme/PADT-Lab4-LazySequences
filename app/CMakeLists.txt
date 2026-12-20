add_executable(Lab4_app src/main.cpp ui/ui.cpp)
target_include_directories(Lab4_app PRIVATE ui)
target_link_libraries(Lab4_app PRIVATE PADT::FSM ImGui-SFML::ImGui-SFML)
