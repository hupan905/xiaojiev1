SET(SOURCES screens/ui_login.c
    screens/ui_Function_Options.c
    screens/ui_Music_Playing.c
    screens/ui_AIusage.c
    screens/ui_onlineweather.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.c
    deepseek_api.c
    music_player.c
    weather_api.c
    fonts/ui_font_simfang.c)

add_library(ui ${SOURCES})
target_link_libraries(ui PRIVATE SDL2 sndfile)
