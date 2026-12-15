cmake_minimum_required(VERSION 3.20)
project(Witty LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32)
    add_compile_options(/W4 /WX /utf-8)
    add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
else()
    add_compile_options(-Wall -Wextra -Werror)
endif()

add_library(witty_core STATIC
    src/render/cell_resolver.cpp
    src/render/color_resolver.cpp
    src/render/cursor_visibility.cpp
    src/render/pixel_canvas.cpp
    src/render/software_decoration_painter.cpp
    src/render/crawl_scene.cpp
    src/render/software_pane_painter.cpp
    src/render/software_scene_painter.cpp
    src/render/software_retro_effect.cpp
    src/render/software_rain_effect.cpp
    src/render/software_crawl_effect.cpp
    src/render/software_frame_painter.cpp
    src/config/config_watcher.cpp
    src/pty/command_line_split.cpp
    src/welcome/cpu_percent.cpp
    src/app/link_opener.cpp
    src/app/remote_keys.cpp
    src/window/key_binding.cpp
    src/window/command_translator.cpp
    src/window/key_translator.cpp
    src/update/sha256.cpp
    src/welcome/welcome_policy.cpp
    src/app/session_store.cpp
    src/app/last_folder_store.cpp
    src/config/config_loader.cpp
    src/config/config_saver.cpp
    src/text/text_encoding.cpp
    src/log/log.cpp
    src/config/config_parser.cpp
    src/config/config_line.cpp
    src/config/setting_schema.cpp
    src/config/setting_validation.cpp
    src/config/config_text_edit.cpp
    src/config/settings_view.cpp
    src/config/custom_themes.cpp
    src/config/theme_catalog.cpp
    src/config/live_settings.cpp
    src/layout/split_layout.cpp
    src/layout/split_layout_edit.cpp
    src/layout/split_layout_shape.cpp
    src/layout/split_layout_arrange.cpp
    src/find/line_chars.cpp
    src/find/text_search.cpp
    src/find/url_finder.cpp
    src/find/word_bounds.cpp
    src/vt/graphics/base64.cpp
    src/vt/graphics/inflate.cpp
    src/vt/graphics/inflate_raw.cpp
    src/vt/graphics/inflate_bit_reader.cpp
    src/vt/graphics/inflate_huffman.cpp
    src/vt/graphics/graphics_command.cpp
    src/vt/graphics/graphics_state.cpp
    src/vt/graphics/graphics_decoder.cpp
    src/vt/graphics/graphics_placement.cpp
    src/vt/graphics/graphics_handler.cpp
    src/vt/graphics/graphics_reply.cpp
    src/vt/graphics/graphics_delete.cpp
    src/vt/graphics/visible_placements.cpp
    src/vt/palette.cpp
    src/theme/hex_color.cpp
    src/theme/builtin_themes.cpp
    src/theme/classic_themes.cpp
    src/theme/showcase_themes.cpp
    src/theme/tab_bar_colors.cpp
    src/config/theme_settings.cpp
    src/vt/scrollback.cpp
    src/vt/selection.cpp
    src/vt/utf8_encoder.cpp
    src/vt/selection_text.cpp
    src/vt/screen.cpp
    src/vt/screen_edit.cpp
    src/vt/screen_alternate.cpp
    src/vt/screen_modes.cpp
    src/vt/screen_tabs.cpp
    src/vt/screen_host.cpp
    src/vt/screen_prompts.cpp
    src/vt/screen_text.cpp
    src/vt/screen_resize.cpp
    src/vt/reflow.cpp
    src/vt/char_width.cpp
    src/vt/cell_text.cpp
    src/vt/hyperlinks.cpp
    src/vt/text_sanitizer.cpp
    src/vt/osc_handler.cpp
    src/vt/osc_text_sizing.cpp
    src/vt/screen_reset.cpp
    src/vt/tab_stops.cpp
    src/vt/csi_reports.cpp
    src/vt/utf8_decoder.cpp
    src/vt/sgr.cpp
    src/vt/csi_dispatch.cpp
    src/vt/csi_keyboard.cpp
    src/vt/keyboard_flags.cpp
    src/vt/parser.cpp
    src/vt/parser_escape.cpp
    src/pty/pty_reader.cpp
    src/text/percent_codec.cpp
    src/clipboard/clipboard_text.cpp
    src/window/kitty_key_encoder.cpp
    src/window/alt_meta.cpp
    src/window/control_keys.cpp
    src/window/character_assembler.cpp
    src/clock/monotonic_clock.cpp
    src/render/crawl_geometry.cpp
    src/render/retro_motion.cpp
    src/render/rain_geometry.cpp
    src/app/paste_text.cpp
    src/app/terminal_view.cpp
    src/app/interaction.cpp
    src/app/session.cpp
    src/app/graphics_path_policy.cpp
    src/app/workspace_session.cpp
    src/app/search_state.cpp
    src/app/click_counter.cpp
    src/app/idle_tracker.cpp
    src/app/tick_rate.cpp
    src/app/mouse_report.cpp
    src/app/remote_executor.cpp
    src/app/remote_replies.cpp
    src/app/pane_text.cpp
    src/remote/remote_request.cpp
    src/remote/remote_arguments.cpp
    src/remote/text_escapes.cpp
    src/remote/json_text.cpp
    src/remote/request_mailbox.cpp
    src/app/workspace.cpp
    src/app/workspace_state.cpp
    src/app/workspace_layout.cpp
    src/app/workspace_tabs.cpp
    src/app/workspace_by_id.cpp
    src/app/scene_builder.cpp
    src/app/paint_gate.cpp
    src/app/cursor_blink.cpp
    src/app/workspace_area.cpp
    src/app/paste_confirmation.cpp
    src/app/command_line.cpp
    src/app/application.cpp
    src/app/application_input.cpp
    src/app/application_mouse.cpp
    src/app/application_context_menu.cpp
    src/ctl/icat_encoder.cpp
    src/ctl/remote_command.cpp
    src/session/session_file_writer.cpp
    src/session/session_file_reader.cpp
    src/session/osc7_path.cpp
    src/app/application_welcome.cpp
    src/app/application_last_folder.cpp
    src/welcome/terminal_text.cpp
    src/welcome/pixel_art.cpp
    src/welcome/stat_bars.cpp
    src/welcome/welcome_text.cpp
    src/welcome/welcome_usage.cpp
    src/update/https_url.cpp
    src/update/version_compare.cpp
    src/update/update_manifest.cpp
    src/update/redirect_policy.cpp
    src/update/http_follow.cpp
    src/update/zip_reader.cpp
    src/update/update_steps.cpp
    src/update/update_worker.cpp
    src/app/application_update.cpp
    src/log/crash_handler.cpp
    src/settings_ui/settings_model.cpp
    src/settings_ui/settings_panel.cpp
    src/settings_ui/settings_panel_paint.cpp
    src/settings_ui/panel_layout.cpp
    src/settings_ui/panel_canvas.cpp
    src/settings_ui/panel_text.cpp
    src/settings_ui/panel_theme_card.cpp
)
if(WIN32)
    target_sources(witty_core PRIVATE
        src/log/crash_handler_windows.cpp
        src/settings_ui/settings_list.cpp
        src/settings_ui/settings_editor.cpp
        src/settings_ui/settings_layout.cpp
        src/settings_ui/settings_window.cpp
        src/settings_ui/theme_gallery.cpp
        src/settings_ui/theme_card.cpp
        src/paths/app_data_folder_windows.cpp
        src/paths/user_folders_windows.cpp
        src/pty/conpty.cpp
        src/pty/pty_factory_windows.cpp
        src/pty/shell_locator.cpp
        src/clipboard/clipboard.cpp
        src/window/kitty_key_map.cpp
        src/window/window_class.cpp
        src/window/win32_window.cpp
        src/window/win32_window_input.cpp
        src/window/win32_window_mouse.cpp
        src/window/win32_window_dialogs.cpp
        src/window/window_factory_windows.cpp
        src/window/process_display_windows.cpp
        src/render/dwrite_font.cpp
        src/render/graphics_device.cpp
        src/render/png_decoder.cpp
        src/render/image_bitmap_cache.cpp
        src/render/image_painter.cpp
        src/render/tab_bar_painter.cpp
        src/render/cursor_painter.cpp
        src/render/decoration_painter.cpp
        src/render/frame_painter.cpp
        src/render/crawl_painter.cpp
        src/render/render_layer.cpp
        src/render/retro_painter.cpp
        src/render/rain_painter.cpp
        src/render/d3d_renderer.cpp
        src/render/renderer_factory_windows.cpp
        src/app/graphics_file_reader.cpp
        src/app/start_directory.cpp
        src/app/link_opener_windows.cpp
        src/app/new_window.cpp
        src/remote/pipe_server.cpp
        src/remote/remote_server_factory_windows.cpp
        src/remote/remote_client_windows.cpp
        src/remote/pipe_security.cpp
        src/window/context_menu.cpp
        src/app/welcome_command.cpp
        src/ctl/console_output.cpp
        src/ctl/logo_resource.cpp
        src/ctl/welcome_screen.cpp
        src/welcome/gpu_load.cpp
        src/welcome/system_stats.cpp
        src/update/http_client.cpp
        src/update/executable_swap.cpp
        src/ctl/usage_locator.cpp
        src/ctl/live_usage.cpp
    )
else()
    target_sources(witty_core PRIVATE
        src/paths/app_data_folder_posix.cpp
        src/paths/user_folders_posix.cpp
        src/pty/posix_pty.cpp
        src/pty/pty_factory_posix.cpp
        src/pty/shell_locator_posix.cpp
        src/remote/socket_paths.cpp
        src/remote/unix_socket_server.cpp
        src/remote/remote_server_factory_posix.cpp
        src/remote/remote_client_posix.cpp
        src/clipboard/clipboard_posix.cpp
        src/app/start_directory_posix.cpp
        src/app/graphics_file_reader_posix.cpp
        src/app/link_opener_posix.cpp
        src/update/http_client_posix.cpp
        src/update/executable_swap_posix.cpp
        src/app/new_window_posix.cpp
        src/settings_ui/config_opener_posix.cpp
        src/settings_ui/sdl_settings_window.cpp
        src/log/crash_handler_posix.cpp
        src/app/welcome_command_posix.cpp
        src/welcome/system_stats_posix.cpp
        src/ctl/logo_resource_posix.cpp
        src/ctl/welcome_screen_posix.cpp
        src/ctl/live_usage_posix.cpp
        src/welcome/gpu_load_posix.cpp
        src/window/sdl_key_map.cpp
        src/window/sdl_window.cpp
        src/window/sdl_popup_menu.cpp
        src/window/sdl_window_input.cpp
        src/window/sdl_window_dialogs.cpp
        src/render/font_locator_posix.cpp
        src/render/freetype_font.cpp
        src/render/software_renderer.cpp
        src/render/software_image_painter.cpp
        src/render/image_pixels.cpp
        src/render/gl_api.cpp
        src/render/gl_shader.cpp
        src/render/gl_shaders.cpp
        src/render/gl_atlas.cpp
        src/render/gl_batch.cpp
        src/render/gl_images.cpp
        src/render/gl_target.cpp
        src/render/gl_passes.cpp
        src/render/gl_rain.cpp
        src/render/gl_scene_painter.cpp
        src/render/gl_renderer.cpp
        src/render/png_decoder_posix.cpp
        src/render/sdl_presenter.cpp
        src/render/renderer_factory_posix.cpp
    )
endif()
# Lines of C++ in src/, counted when CMake configures; shown on the welcome screen.
file(GLOB_RECURSE WITTY_SOURCE_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp" "${CMAKE_SOURCE_DIR}/src/*.h")
set(WITTY_CODE_LINES 0)
foreach(source_file IN LISTS WITTY_SOURCE_FILES)
    file(READ "${source_file}" source_text)
    string(REGEX REPLACE "[^\n]" "" only_line_ends "${source_text}")
    string(LENGTH "${only_line_ends}" source_lines)
    math(EXPR WITTY_CODE_LINES "${WITTY_CODE_LINES} + ${source_lines}")
endforeach()
set_source_files_properties(src/ctl/welcome_screen.cpp src/ctl/welcome_screen_posix.cpp PROPERTIES COMPILE_DEFINITIONS WITTY_CODE_LINES=${WITTY_CODE_LINES})
target_include_directories(witty_core PUBLIC src)
if(WIN32)
    target_link_libraries(witty_core PUBLIC user32 gdi32 comctl32 comdlg32 d3d11 dxgi d2d1 dwrite windowscodecs ole32 pdh winhttp bcrypt shell32 dxguid uxtheme)
else()
    find_package(SDL2 REQUIRED)
    find_package(Freetype REQUIRED)
    find_package(CURL REQUIRED)
    find_package(PNG REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FONTCONFIG REQUIRED IMPORTED_TARGET fontconfig)
    target_link_libraries(witty_core PUBLIC SDL2::SDL2 PNG::PNG Freetype::Freetype PkgConfig::FONTCONFIG CURL::libcurl)
endif()

if(WIN32)
    add_executable(witty WIN32 src/main.cpp src/resources/witty.rc)
    target_link_libraries(witty PRIVATE witty_core shell32)

    add_executable(wittyctl src/ctl/wittyctl.cpp src/resources/wittyctl.rc)
    target_link_libraries(wittyctl PRIVATE witty_core)

    add_executable(witty_bench src/bench/witty_bench.cpp)
    target_link_libraries(witty_bench PRIVATE witty_core)
else()
    add_executable(wittyctl src/ctl/wittyctl_posix.cpp)
    target_link_libraries(wittyctl PRIVATE witty_core)

    add_executable(witty src/main_posix.cpp)
    target_link_libraries(witty PRIVATE witty_core)

    add_executable(witty_bench src/bench/witty_bench.cpp)
    target_link_libraries(witty_bench PRIVATE witty_core)
endif()

enable_testing()
set(WITTY_TESTS
    render/cell_resolver_test
    render/pixel_canvas_test
    render/software_scene_painter_test
    render/software_frame_painter_test
    render/color_resolver_test
    config/config_watcher_test
    pty/command_line_split_test
    pty/pty_reader_test
    welcome/cpu_percent_test
    app/link_opener_test
    window/key_binding_test
    window/command_translator_test
    window/key_translator_test
    paths/app_data_folder_test
    paths/user_folders_test
    welcome/welcome_policy_test
    app/session_store_test
    app/last_folder_store_test
    log/log_test
    config/config_parser_test
    config/setting_schema_test
    config/config_text_edit_test
    config/settings_view_test
    config/config_saver_test
    config/theme_settings_test
    theme/hex_color_test
    theme/builtin_themes_test
    theme/tab_bar_colors_test
    config/custom_themes_test
    config/live_settings_test
    layout/split_layout_test
    layout/split_layout_edit_test
    layout/split_layout_arrange_test
    find/find_test
    app/search_state_test
    app/graphics_path_policy_test
    ctl/icat_encoder_test
    session/session_file_test
    session/osc7_path_test
    vt/graphics/codec_test
    vt/graphics/graphics_handler_test
    vt/graphics/inflate_dynamic_test
    vt/graphics/graphics_state_test
    vt/graphics/graphics_region_test
    vt/graphics/graphics_decoder_test
    vt/graphics/graphics_placement_test
    vt/graphics/visible_placements_test
    vt/parser_graphics_test
    remote/remote_request_test
    remote/text_escapes_test
    app/remote_keys_test
    app/pane_text_test
    vt/palette_test
    vt/scrollback_test
    vt/selection_test
    vt/utf8_encoder_test
    vt/selection_text_test
    vt/screen_test
    vt/screen_edit_test
    vt/screen_alternate_test
    vt/screen_modes_test
    vt/tab_stops_test
    vt/screen_tabs_test
    vt/screen_reset_test
    vt/csi_reports_test
    vt/osc_handler_test
    vt/osc_text_sizing_test
    vt/hyperlinks_test
    vt/char_width_test
    vt/screen_wide_test
    vt/reflow_test
    vt/screen_resize_test
    vt/text_sanitizer_test
    vt/utf8_decoder_test
    vt/sgr_test
    vt/csi_dispatch_test
    vt/keyboard_flags_test
    vt/parser_test
    text/text_encoding_test
    text/percent_codec_test
    clipboard/clipboard_text_test
    window/kitty_key_encoder_test
    window/alt_meta_test
    window/control_keys_test
    window/character_assembler_test
    window/wheel_accumulator_test
    clock/monotonic_clock_test
    window/dpi_scale_test
    render/crawl_geometry_test
    render/retro_motion_test
    render/rain_geometry_test
    app/paste_text_test
    app/idle_tracker_test
    app/tick_rate_test
    app/terminal_view_test
    app/interaction_test
    app/mouse_report_test
    update/https_url_test
    update/version_compare_test
    update/update_manifest_test
    update/sha256_test
    update/zip_reader_test
    update/update_steps_test
    update/redirect_policy_test
    update/http_follow_test
    welcome/terminal_text_test
    welcome/pixel_art_test
    welcome/stat_bars_test
    welcome/welcome_text_test
    welcome/welcome_usage_test
    app/paint_gate_test
    app/cursor_blink_test
    app/workspace_area_test
    app/paste_confirmation_test
    app/command_line_test
    vt/fuzz_parser_test
    vt/graphics/fuzz_graphics_test
    log/crash_handler_test
)
if(WIN32)
    list(APPEND WITTY_TESTS
        welcome/system_stats_test
        render/png_decoder_test
        app/welcome_command_test
        app/start_directory_test
        app/session_test
        settings_ui/settings_window_test
        config/config_loader_test
        settings_ui/theme_card_test
        app/workspace_session_test
        app/workspace_layout_test
        remote/pipe_security_test
        render/image_bitmap_cache_test
        remote/pipe_server_test
        remote/remote_client_test
        app/remote_executor_test
        pty/conpty_test
        pty/shell_locator_test
        clipboard/clipboard_test
        window/context_menu_test
        window/window_test
        render/dwrite_font_test
        render/d3d_renderer_test
        update/executable_swap_test
        app/workspace_test
        app/scene_builder_test
    )
else()
    list(APPEND WITTY_TESTS
        pty/posix_pty_test
        log/crash_handler_posix_test
        update/executable_swap_posix_test
        pty/shell_locator_posix_test
        remote/socket_paths_test
        remote/unix_socket_server_test
        clipboard/clipboard_posix_test
        app/headless_shell_test
        app/graphics_file_reader_posix_test
        render/software_renderer_test
        render/gl_renderer_test
        settings_ui/settings_panel_test
        render/software_image_painter_test
        window/sdl_window_test
    )
endif()
foreach(test_path IN LISTS WITTY_TESTS)
    string(REPLACE "/" "_" test_name ${test_path})
    add_executable(${test_name} tests/${test_path}.cpp)
    target_link_libraries(${test_name} PRIVATE witty_core)
    target_include_directories(${test_name} PRIVATE tests)
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES TIMEOUT 30)
endforeach()
