idf_component_register( SRC_DIRS "."
                                 "APP/LVGL_APP"
                        INCLUDE_DIRS "."
                                 "APP/LVGL_APP"
                        REQUIRES
                            BSP
                            fatfs
                            bsp_atk_dnesp32s3m
                            espressif__esp_lcd_touch
                            espressif__esp_lcd_touch_cst816s
                            espressif__esp_lvgl_port
                            lvgl__lvgl
                            gui_output
                            AUDIO)
